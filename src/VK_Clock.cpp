#include "VK_Clock.h"

extern Display display;
extern WorkLittleFS myFS;
extern WiFiConnect wifiMgr;

// ============================================================
//  WorkRTC (Микросхема PCF85063 на шине I2C)
// ============================================================
WorkRTC::WorkRTC() : _initialized(false) {}

bool WorkRTC::begin() {
#if !HAS_EXT_RTC
    return false;
#endif

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.beginTransmission(PCF85063_ADDR);
    uint8_t err = Wire.endTransmission();
    _initialized = (err == 0);

#if DEBUG_MODE
    Serial.printf("[RTC] I2C(SDA=%d, SCL=%d) PCF85063(0x%02X) -> %s (err=%d)\n",
                  I2C_SDA_PIN, I2C_SCL_PIN, PCF85063_ADDR, _initialized ? "FOUND" : "NOT FOUND", err);
#endif

    if (_initialized) {
        // Гарантируем, что генератор PCF85063 запущен (STOP = 0 в Control_1)
        Wire.beginTransmission(PCF85063_ADDR);
        Wire.write(0x00);
        Wire.write(0x00);
        Wire.endTransmission();
    }
    return _initialized;
}

bool WorkRTC::readTimeToSystem() {
#if !HAS_EXT_RTC
    return false;
#endif

    if (!_initialized) {
#if DEBUG_MODE
        Serial.println("[RTC] Read skipped: chip not initialized");
#endif
        return false;
    }

    Wire.beginTransmission(PCF85063_ADDR);
    Wire.write(0x04);
    if (Wire.endTransmission() != 0) {
#if DEBUG_MODE
        Serial.println("[RTC] Read error: failed to set reg 0x04");
#endif
        return false;
    }

    Wire.requestFrom(PCF85063_ADDR, 7);
    if (Wire.available() < 7) {
#if DEBUG_MODE
        Serial.println("[RTC] Read error: less than 7 bytes");
#endif
        return false;
    }

    uint8_t rawSec  = Wire.read();
    uint8_t rawMin  = Wire.read();
    uint8_t rawHour = Wire.read();
    uint8_t rawDay  = Wire.read();
    uint8_t rawWday = Wire.read();
    uint8_t rawMon  = Wire.read();
    uint8_t rawYear = Wire.read();

    int sec  = _bcdToDec(rawSec & 0x7F);
    int min  = _bcdToDec(rawMin & 0x7F);
    int hour = _bcdToDec(rawHour & 0x3F);
    int day  = _bcdToDec(rawDay & 0x3F);
    int wday = _bcdToDec(rawWday & 0x07);
    int mon  = _bcdToDec(rawMon & 0x1F);
    int year = _bcdToDec(rawYear) + 2000;

#if DEBUG_MODE
    Serial.printf("[RTC] Raw regs: %02X %02X %02X | %02X %02X %02X %02X -> %02d:%02d:%02d %02d.%02d.%04d\n",
                  rawHour, rawMin, rawSec, rawDay, rawWday, rawMon, rawYear, hour, min, sec, day, mon, year);
#endif

    if (year < 2024 || year > 2099 || mon < 1 || mon > 12 || day < 1 || day > 31 || hour > 23 || min > 59) {
#if DEBUG_MODE
        Serial.println("[RTC] Date invalid -> fallback to 10:10");
#endif
        return false;
    }

    struct tm t = {0};
    t.tm_sec  = sec;
    t.tm_min  = min;
    t.tm_hour = hour;
    t.tm_mday = day;
    t.tm_wday = wday;
    t.tm_mon  = mon - 1;
    t.tm_year = year - 1900;

    setenv("TZ", "MSK-3", 1);
    tzset();
    time_t epoch = mktime(&t);

    struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
    settimeofday(&tv, nullptr);
    return true;
}

bool WorkRTC::writeSystemTime(const struct tm& t) {
#if !HAS_EXT_RTC
    return false;
#endif

    if (!_initialized) return false;

    Wire.beginTransmission(PCF85063_ADDR);
    Wire.write(0x00);
    Wire.write(0x00);
    Wire.endTransmission();

    Wire.beginTransmission(PCF85063_ADDR);
    Wire.write(0x04);
    Wire.write(_decToBcd(t.tm_sec) & 0x7F);
    Wire.write(_decToBcd(t.tm_min) & 0x7F);
    Wire.write(_decToBcd(t.tm_hour) & 0x3F);
    Wire.write(_decToBcd(t.tm_mday) & 0x3F);
    Wire.write((uint8_t)(t.tm_wday & 0x07));
    Wire.write(_decToBcd(t.tm_mon + 1) & 0x1F);
    Wire.write(_decToBcd((t.tm_year + 1900) % 100));

    uint8_t err = Wire.endTransmission();
#if DEBUG_MODE
    Serial.printf("[RTC] Write %02d:%02d:%02d %02d.%02d.%04d -> %s (err=%d)\n",
                  t.tm_hour, t.tm_min, t.tm_sec, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900,
                  (err == 0) ? "OK" : "FAIL", err);
#endif
    return (err == 0);
}

// ============================================================
//  VKClock (Управление временем и отрисовкой циферблата)
// ============================================================
VKClock::VKClock()
    : _timeSynced(false),
      _faceReady(false),
      _lastTickMs(0),
      _lastNtpAttemptMs(0) {
    memset(&_timeInfo, 0, sizeof(_timeInfo));
}

void VKClock::_renderNow() {
    if (!_faceReady) return;

    // Читаем системное время напрямую через time() + localtime_r() —
    // в отличие от getLocalTime(), она работает ВСЕГДА, даже до синхронизации NTP!
    time_t nowSec = time(nullptr);
    localtime_r(&nowSec, &_timeInfo);

    display.renderAnalogTime(
        _timeInfo.tm_hour,
        _timeInfo.tm_min,
        _timeInfo.tm_sec,
        _timeInfo.tm_mday,
        _timeInfo.tm_mon + 1,
        _timeInfo.tm_wday
    );
}

bool VKClock::syncNTPAndRTC(uint32_t timeoutMs) {
    _lastNtpAttemptMs = millis();

    if (!wifiMgr.isConnected()) {
        return false;
    }

    // Сбрасываем статус SNTP и запускаем реальный сетевой запрос
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    configTime(gmtOffset, daylightOffset, ntpServer, "ru.pool.ntp.org");
    setenv("TZ", "MSK-3", 1);
    tzset();

    uint32_t start = millis();
    while (millis() - start < timeoutMs) {
        if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
            struct tm ntpTm = {0};
            if (getLocalTime(&ntpTm, 100) && (ntpTm.tm_year + 1900 >= 2024)) {
                _timeInfo = ntpTm;
                _timeSynced = true;
                _rtc.writeSystemTime(_timeInfo);
                updateStatusLine();
                _renderNow();
                return true;
            }
        }
        delay(50);
    }

#if DEBUG_MODE
    Serial.println("[VKClock] NTP sync timeout (RTC untouched)");
#endif
    return false;
}

void VKClock::begin() {
    display.setTopTitleVisible(true);
    setenv("TZ", "MSK-3", 1);
    tzset();

    // 1. Пробуем прочитать время из внешней микросхемы PCF85063
    bool rtcValid = false;
    if (_rtc.begin()) {
        rtcValid = _rtc.readTimeToSystem();
    }

    // 2. Проверяем внутренние RTC-часы самого ESP32-S3 (они переживают Reset!)
    time_t currentSys = time(nullptr);
    if (!rtcValid && currentSys < 1700000000) {
        // Только если И внешняя PCF85063 пуста, И внутренний таймер ESP32 сброшен (холодный старт) — ставим 10:10
        struct tm defTm = {0};
        defTm.tm_year = 2026 - 1900;
        defTm.tm_mon  = 0;
        defTm.tm_mday = 1;
        defTm.tm_hour = 10;
        defTm.tm_min  = 10;
        defTm.tm_sec  = 0;
        time_t epoch = mktime(&defTm);
        struct timeval tv = { .tv_sec = epoch, .tv_usec = 0 };
        settimeofday(&tv, nullptr);
    }

    // 3. Устанавливаем центр циферблата и загружаем активный циферблат
#if IS_ROUND_DISPLAY
    display.setDialCenter(120, 120);
#else
    display.setDialCenter(myFS.config.dialCenterX, myFS.config.dialCenterY);
#endif
    _faceReady = display.loadWatchFace(myFS.config.activeDial);
    if (!_faceReady) {
        display.showStatus("Watchface load error!");
        return;
    }

    // 4. Мгновенно отрисовываем первый кадр часов
    display.setBottomStatus("WiFi connecting...");
    _renderNow();
    _lastTickMs = millis();
}

void VKClock::updateStatusLine() {
    if (wifiMgr.isConnected()) {
        String st = "IP: " + wifiMgr.getIPAddress();
        if (_timeSynced) st += " | NTP";
        display.setBottomStatus(st);
    } else {
        display.setBottomStatus("AP: " + wifiMgr.getAPIPAddress());
    }
    _renderNow();
}

void VKClock::onWiFiReady() {
    if (wifiMgr.isConnected()) {
        display.setBottomStatus("Sync NTP...");
        _renderNow();
        syncNTPAndRTC(5000);
    }
    display.setTopTitleVisible(false); // Убираем надпись VK_Clock сверху после старта/синхронизации
    updateStatusLine();
}

String VKClock::processEditorCommand(const String& cmd, const String& face, const String& body) {
    String folder = face;
    folder.trim();
    folder.toLowerCase();
    if (folder.length() == 0) folder = myFS.config.activeDial;

    if (cmd == "GET_CFG") {
        String out = "# board_width=" + String(LCD_WIDTH) + "\n";
        out += "# board_height=" + String(LCD_HEIGHT) + "\n";
        out += "# board_round=" + String(IS_ROUND_DISPLAY) + "\n";

        String path = "/" + folder + "/config";
        File f = LittleFS.open(path, "r");
        if (!f) return out + "# config not found";
        out += f.readString();
        f.close();
        return out;
    }

    if (cmd == "LIST") {
        String out = "";
        File root = LittleFS.open("/");
        File entry = root.openNextFile();
        while (entry) {
            if (entry.isDirectory()) {
                String name = String(entry.name());
                if (name.startsWith("/")) name = name.substring(1);
                if (name.length() > 0) out += name + "\n";
            }
            entry = root.openNextFile();
        }
        if (out.length() == 0) out = "rolex\n";
        return out;
    }

    if (cmd == "PREVIEW_CFG") {
        if (display.applyPreviewConfig(folder, body)) {
            _faceReady = true;
            _renderNow();
            return "OK";
        }
        return "ERR_PREVIEW";
    }

    if (cmd == "SAVE_CFG") {
        String dirPath = "/" + folder;
        if (!LittleFS.exists(dirPath)) LittleFS.mkdir(dirPath);
        File f = LittleFS.open(dirPath + "/config", "w");
        if (!f) return "ERR_OPEN";
        f.print(body);
        f.close();

        myFS.config.activeDial = folder;
        myFS.config.dialCenterX = display.getDialCenterX();
        myFS.config.dialCenterY = display.getDialCenterY();
        myFS.saveConfig();

        _faceReady = display.loadWatchFace(folder);
        _renderNow();
        return "OK";
    }

    return "ERR_UNKNOWN_CMD";
}

void VKClock::handleSerialEditor() {
    static String rxBuf = "";
    while (Serial.available()) {
        char c = (char)Serial.read();
        rxBuf += c;
        if (rxBuf.length() > 4096) rxBuf = "";

        int endIdx = rxBuf.indexOf("<<END>>");
        if (endIdx != -1) {
            String packet = rxBuf.substring(0, endIdx);
            rxBuf = rxBuf.substring(endIdx + 7);

            int hdrStart = packet.indexOf("<<CMD:");
            int hdrEnd = packet.indexOf(">>");
            if (hdrStart != -1 && hdrEnd != -1 && hdrEnd > hdrStart) {
                String hdr = packet.substring(hdrStart + 6, hdrEnd);
                String body = packet.substring(hdrEnd + 2);
                body.trim();

                int sep = hdr.indexOf(':');
                String cmd = (sep != -1) ? hdr.substring(0, sep) : hdr;
                String face = (sep != -1) ? hdr.substring(sep + 1) : "";

                String resp = processEditorCommand(cmd, face, body);
                Serial.println("<<RESP>>");
                Serial.println(resp);
                Serial.println("<<END>>");
            }
        }
    }
}

void VKClock::update() {
    handleSerialEditor();

    if (!_faceReady) return;

    unsigned long now = millis();

    if (wifiMgr.isConnected()) {
        unsigned long intervalMs = _timeSynced
            ? ((unsigned long)NTP_SUCCESS_INTERVAL * 1000UL)
            : ((unsigned long)NTP_RETRY_INTERVAL * 1000UL);

        if (now - _lastNtpAttemptMs >= intervalMs) {
            syncNTPAndRTC(2000);
        }
    }

    if (now - _lastTickMs >= DISPLAY_REFRESH_MS) {
        _lastTickMs = now;
        _renderNow();
    }
}
