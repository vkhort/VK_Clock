#include "classes.h"
#include "display.h"
#include "VK_Clock.h"

extern Display display;
extern VKClock vkClock;

// ==================== WorkLittleFS ====================
WorkLittleFS::WorkLittleFS(const String& configFile)
    : configPath(configFile), tempPath(configFile + ".tmp"), _initialized(false) {}

bool WorkLittleFS::begin(bool formatOnFail) {
    _initialized = LittleFS.begin(formatOnFail, "/littlefs", 10, "littlefs");
    if (!_initialized) {
        _initialized = LittleFS.begin(formatOnFail);
    }

#if DEBUG_MODE
    Serial.println(_initialized ? "[LittleFS] Монтирование OK" : "[LittleFS] Ошибка монтирования!");
#endif

#if defined(DELETE_CURRENT_CONFIG) && (DELETE_CURRENT_CONFIG == 1)
    if (_initialized && exists()) {
        deleteConfig();
#if DEBUG_MODE
        Serial.println("[LittleFS] Файл конфигурации удалён по флагу DELETE_CURRENT_CONFIG");
#endif
    }
#endif

    return _initialized;
}

bool WorkLittleFS::formatFS() {
    bool res = LittleFS.format();
#if DEBUG_MODE
    Serial.println(res ? "[LittleFS] Форматирование OK" : "[LittleFS] Ошибка форматирования!");
#endif
    return res;
}

bool WorkLittleFS::exists() {
    if (!_initialized) return false;
    return LittleFS.exists(configPath);
}

bool WorkLittleFS::createConfigIfNotExists() {
    if (exists()) return true;
#if DEBUG_MODE
    Serial.println("[LittleFS] Файл конфигурации не найден. Создаём новый...");
#endif
    setDefaults(this->config);
    return saveConfig(this->config);
}

void WorkLittleFS::setDefaults(ConfigData& data) {
    data.networks[0] = { SSID0, PASS0 };
    data.networks[1] = { SSID1, PASS1 };
    data.networks[2] = { SSID2, PASS2 };
    data.apSsid = APP_NAME;
    data.apPass = APP_PASS;
    data.activeDial = DEFAULT_ACTIVE_DIAL;
    data.dialCenterX = DIAL_CENTER_X;
    data.dialCenterY = DIAL_CENTER_Y;
}

bool WorkLittleFS::saveConfig(const ConfigData& data) {
    if (!_initialized) return false;

    String content = "";
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        content += "ssid" + String(i) + "=" + data.networks[i].ssid + "\n";
        content += "pass" + String(i) + "=" + data.networks[i].pass + "\n";
    }
    content += "ap_ssid=" + data.apSsid + "\n";
    content += "ap_pass=" + data.apPass + "\n";

    content += "active_dial=" + data.activeDial + "\n";
    content += "dial_center_x=" + String(data.dialCenterX) + "\n";
    content += "dial_center_y=" + String(data.dialCenterY) + "\n";

    if (!writeRawText(tempPath, content)) return false;

    if (LittleFS.exists(configPath)) LittleFS.remove(configPath);
    bool ok = LittleFS.rename(tempPath, configPath);

#if DEBUG_MODE
    Serial.println(ok ? "[LittleFS] Конфигурация сохранена" : "[LittleFS] Ошибка сохранения конфигурации");
#endif
    return ok;
}

bool WorkLittleFS::saveConfig() {
    return saveConfig(this->config);
}

bool WorkLittleFS::loadConfig() {
    ConfigData& data = this->config;
    setDefaults(data);
    bool hasActiveDial = false;
    bool hasCenterX = false;
    bool hasCenterY = false;

    // Пункт 1: Проверяем наличие файла. Если нет — создаём со значениями по умолчанию
    if (!exists()) {
        createConfigIfNotExists();
        return true;
    }

    String content = readRawText(configPath);
    String newContent = "";
    bool changed = false;

    bool hasSsid[MAX_WIFI_NETWORKS] = { false, false, false };
    bool hasPass[MAX_WIFI_NETWORKS] = { false, false, false };
    bool hasApSsid = false;
    bool hasApPass = false;

    int index = 0;
    while (index < (int)content.length()) {
        int nextLine = content.indexOf('\n', index);
        if (nextLine == -1) nextLine = content.length();

        String line = content.substring(index, nextLine);
        index = nextLine + 1;

        String trimmed = line;
        trimmed.trim();

        if (trimmed.length() > 0 && !trimmed.startsWith("#")) {
            int eq = trimmed.indexOf('=');
            if (eq != -1) {
                String key = trimmed.substring(0, eq);
                String value = trimmed.substring(eq + 1);
                key.trim();
                value.trim();

                if (key == "ap_ssid") { data.apSsid = value; hasApSsid = true; }
                else if (key == "ap_pass") { data.apPass = value; hasApPass = true; }
                else if (key == "active_dial") { data.activeDial = value; hasActiveDial = true; }
                else if (key == "dial_center_x") { data.dialCenterX = value.toInt(); hasCenterX = true; }
                else if (key == "dial_center_y") { data.dialCenterY = value.toInt(); hasCenterY = true; }
                else {
                    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
                        if (key == ("ssid" + String(i))) { data.networks[i].ssid = value; hasSsid[i] = true; }
                        else if (key == ("pass" + String(i))) { data.networks[i].pass = value; hasPass[i] = true; }
                    }
                }
            }
        }

        newContent += line;
        if (nextLine < (int)content.length()) newContent += "\n";
    }

    auto appendIfMissing = [&](const String& key, bool present, const String& defValue) {
        if (!present) {
            if (newContent.length() > 0 && !newContent.endsWith("\n")) newContent += "\n";
            newContent += key + "=" + defValue + "\n";
            changed = true;
        }
    };

    // Пункт 2: Если какого-то параметра нет — дописываем со значением по умолчанию
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        appendIfMissing("ssid" + String(i), hasSsid[i], data.networks[i].ssid);
        appendIfMissing("pass" + String(i), hasPass[i], data.networks[i].pass);
    }
    appendIfMissing("ap_ssid", hasApSsid, data.apSsid);
    appendIfMissing("ap_pass", hasApPass, data.apPass);
    appendIfMissing("active_dial", hasActiveDial, data.activeDial);
    appendIfMissing("dial_center_x", hasCenterX, String(data.dialCenterX));
    appendIfMissing("dial_center_y", hasCenterY, String(data.dialCenterY));

    if (changed) {
        writeRawText(configPath, newContent);
#if DEBUG_MODE
        Serial.println("[LittleFS] Недостающие параметры дописаны в файл конфигурации.");
#endif
    }

#if DEBUG_MODE
    Serial.println("[LittleFS] Текущие сети в памяти:");
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        Serial.printf("  [%d] SSID: '%s'\n", i, data.networks[i].ssid.c_str());
    }
#endif
    return true;
}

bool WorkLittleFS::updateValue(const String& key, const String& value) {
    if (!exists()) createConfigIfNotExists();

    String content = readRawText(configPath);
    String newContent = "";
    int index = 0;
    bool keyFound = false;

    while (index < (int)content.length()) {
        int nextLine = content.indexOf('\n', index);
        if (nextLine == -1) nextLine = content.length();

        String line = content.substring(index, nextLine);
        index = nextLine + 1;

        String trimmedLine = line;
        trimmedLine.trim();

        if (trimmedLine.length() > 0 && !trimmedLine.startsWith("#")) {
            int eqIndex = trimmedLine.indexOf('=');
            if (eqIndex != -1) {
                String currentKey = trimmedLine.substring(0, eqIndex);
                currentKey.trim();

                if (currentKey == key) {
                    newContent += key + "=" + value + "\n";
                    keyFound = true;
                    continue;
                }
            }
        }
        if (line.length() > 0) {
            newContent += line;
            if (!line.endsWith("\n")) newContent += "\n";
        }
    }

    if (!keyFound) newContent += key + "=" + value + "\n";
    return writeRawText(configPath, newContent);
}

bool WorkLittleFS::deleteConfig() {
    if (!_initialized) return false;
    return LittleFS.remove(configPath);
}

void WorkLittleFS::printDirectory(const String& path, uint8_t numSpaces) {
    if (!_initialized) return;
    File root = LittleFS.open(path);
    if (!root || !root.isDirectory()) return;
    File file = root.openNextFile();
    while (file) {
        for (uint8_t i = 0; i < numSpaces; i++) Serial.print(" ");
        Serial.printf("-> %s (%d bytes)\n", file.name(), file.size());
        file = root.openNextFile();
    }
}

bool WorkLittleFS::writeRawText(const String& path, const String& content) {
    File file = LittleFS.open(path, "w");
    if (!file) return false;
    file.print(content);
    file.close();
    return true;
}

String WorkLittleFS::readRawText(const String& path) {
    File file = LittleFS.open(path, "r");
    if (!file) return "";
    String content = file.readString();
    file.close();
    return content;
}

bool WorkLittleFS::fileExists(const String& path) {
    return _initialized && LittleFS.exists(path);
}

bool WorkLittleFS::getPngSize(const String& path, uint32_t& width, uint32_t& height) {
    if (!_initialized) return false;
    File f = LittleFS.open(path, "r");
    if (!f) return false;

    uint8_t header[24];
    bool ok = (f.read(header, 24) == 24);
    f.close();

    if (!ok) return false;
    width  = (header[16] << 24) | (header[17] << 16) | (header[18] << 8) | header[19];
    height = (header[20] << 24) | (header[21] << 16) | (header[22] << 8) | header[23];
    return true;
}

bool WorkLittleFS::readFileToBuffer(const String& path, uint8_t** outBuf, size_t& outSize) {
    if (!_initialized) return false;
    File f = LittleFS.open(path, "r");
    if (!f) return false;

    outSize = f.size();
    if (outSize == 0) {
        f.close();
        return false;
    }

    // Выделяем память в PSRAM (или обычной RAM, если PSRAM не требуется)
    *outBuf = (uint8_t*)ps_malloc(outSize);
    if (!*outBuf) {
        *outBuf = (uint8_t*)malloc(outSize);
    }
    if (!*outBuf) {
        f.close();
        return false;
    }

    size_t readBytes = f.read(*outBuf, outSize);
    f.close();

    if (readBytes != outSize) {
        free(*outBuf);
        *outBuf = nullptr;
        return false;
    }
    return true;
}

// ==================== WiFiConnect ====================
WiFiConnect::WiFiConnect()
    : currentMode(Mode::DISCONNECTED),
      currentStatus(Status::IDLE),
      activeSSID(""),
      fsRef(nullptr),
      server(80) {}

bool WiFiConnect::setupWiFi(WorkLittleFS& fs) {
    fsRef = &fs;

    // 1. Проверяем, задана ли хотя бы одна сеть
    bool anyConfigured = false;
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        fsRef->config.networks[i].ssid.trim();
        if (!fsRef->config.networks[i].ssid.isEmpty()) {
            anyConfigured = true;
        }
    }

    if (!anyConfigured) {
#if DEBUG_MODE
        Serial.println("[WiFi] Сети не заданы в памяти, запуск AP...");
#endif
        startAP();
        return false;
    }

    // 2. Предварительное сканирование эфира
    WiFi.mode(WIFI_STA);
    vTaskDelay(100 / portTICK_PERIOD_MS);

#if DEBUG_MODE
    Serial.println("[WiFi] Сканирование доступных сетей...");
#endif

    int foundCount = WiFi.scanNetworks(false, false);

    int bestRssi[MAX_WIFI_NETWORKS];
    bool isVisible[MAX_WIFI_NETWORKS];
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        bestRssi[i] = -1000;
        isVisible[i] = false;
    }

    if (foundCount > 0) {
        for (int n = 0; n < foundCount; n++) {
            String scannedSsid = WiFi.SSID(n);
            int rssi = WiFi.RSSI(n);
            for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
                if (!fsRef->config.networks[i].ssid.isEmpty() && scannedSsid == fsRef->config.networks[i].ssid) {
                    isVisible[i] = true;
                    if (rssi > bestRssi[i]) {
                        bestRssi[i] = rssi;
                    }
                }
            }
        }
    }
    WiFi.scanDelete();

    // 3. Сортируем видимые сохранённые сети по убыванию уровня сигнала (RSSI)
    int order[MAX_WIFI_NETWORKS];
    int visibleCount = 0;
    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        if (isVisible[i]) {
            order[visibleCount++] = i;
        }
    }

    for (int a = 0; a < visibleCount - 1; a++) {
        for (int b = a + 1; b < visibleCount; b++) {
            if (bestRssi[order[b]] > bestRssi[order[a]]) {
                int tmp = order[a];
                order[a] = order[b];
                order[b] = tmp;
            }
        }
    }

    // 4. Подключаемся к найденным сетям (начиная с самого сильного сигнала)
    if (visibleCount > 0) {
        for (int k = 0; k < visibleCount; k++) {
            int idx = order[k];
            String& ssid = fsRef->config.networks[idx].ssid;
            String& pass = fsRef->config.networks[idx].pass;

#if DEBUG_MODE
            Serial.printf("[WiFi] Найдена сеть [%d/%d]: %s (RSSI: %d dBm). Подключение...\n",
                          idx + 1, MAX_WIFI_NETWORKS, ssid.c_str(), bestRssi[idx]);
#endif
            display.showStatus("WiFi: " + ssid);

            if (connectToNetwork(ssid, pass, WIFI_TIMEOUT_MS)) {
                activeSSID = ssid;
                currentMode = Mode::STA_MODE;
                currentStatus = Status::CONNECTED;
                WiFi.setSleep(false);

#if DEBUG_MODE
                Serial.printf("[WiFi] Подключено к %s! IP: %s\n",
                              activeSSID.c_str(), WiFi.localIP().toString().c_str());
#endif
                display.showStatus("IP: " + getIPAddress());
                setupWebServer();
                return true;
            }
        }
    } else {
        // Резервный проход на случай скрытого SSID
#if DEBUG_MODE
        Serial.println("[WiFi] Известные сети в эфире не видны, пробуем скрытые SSID...");
#endif
        for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
            String& ssid = fsRef->config.networks[i].ssid;
            String& pass = fsRef->config.networks[i].pass;
            if (ssid.isEmpty()) continue;

            display.showStatus("WiFi: " + ssid);
            if (connectToNetwork(ssid, pass, WIFI_TIMEOUT_MS)) {
                activeSSID = ssid;
                currentMode = Mode::STA_MODE;
                currentStatus = Status::CONNECTED;
                WiFi.setSleep(false);
                display.showStatus("IP: " + getIPAddress());
                setupWebServer();
                return true;
            }
        }
    }

    // 5. Если ни одна сеть не ответила — запускаем точку доступа AP
#if DEBUG_MODE
    Serial.println("[WiFi] Ни одна сеть не доступна. Запуск точки доступа AP...");
#endif
    startAP();
    return false;
}

bool WiFiConnect::connectToNetwork(const String& ssid, const String& pass, unsigned long timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) WiFi.disconnect(true);
    delay(NET_STABILIZATION_DELAY_MS);
    WiFi.mode(WIFI_STA);
    delay(NET_STABILIZATION_DELAY_MS);

    WiFi.begin(ssid.c_str(), pass.c_str());

    unsigned long startAttempt = millis();
    unsigned long lastDotMs = millis();

    while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt) < timeoutMs) {
        vkClock.update(); // Часы идут прямо во время подключения к Wi-Fi!
        if (millis() - lastDotMs >= WIFI_RETRY_DELAY_MS) {
            lastDotMs = millis();
            display.appendConnectDot();
        }
        delay(50);
#if DEBUG_MODE
        Serial.print(".");
#endif
    }
#if DEBUG_MODE
    Serial.println();
#endif

    return (WiFi.status() == WL_CONNECTED);
}

void WiFiConnect::startAP() {
    WiFi.disconnect(true);
    delay(NET_STABILIZATION_DELAY_MS);
    WiFi.mode(WIFI_AP);
    delay(NET_STABILIZATION_DELAY_MS);

    IPAddress local_IP(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);

    WiFi.softAPConfig(local_IP, gateway, subnet);
    WiFi.softAP(fsRef->config.apSsid.c_str(), fsRef->config.apPass.c_str());

    currentMode = Mode::AP_MODE;
    currentStatus = Status::AP_ACTIVE;

#if DEBUG_MODE
    Serial.println("==========================================");
    Serial.printf("[WiFi AP] Точка доступа запущена!\n");
    Serial.printf("  SSID: %s\n", fsRef->config.apSsid.c_str());
    Serial.printf("  PASS: %s\n", fsRef->config.apPass.c_str());
    Serial.printf("  IP  : %s\n", WiFi.softAPIP().toString().c_str());
    Serial.println("==========================================");
#endif

    display.showStatus("AP: " + fsRef->config.apSsid + " (192.168.4.1)");
    setupWebServer();

}

void WiFiConnect::setupWebServer() {
    server.on("/", HTTP_GET, std::bind(&WiFiConnect::handleRootPage, this));
    server.on("/save", HTTP_POST, std::bind(&WiFiConnect::handleSaveConfig, this));

    // Принудительная синхронизация RTC по NTP (вызывается с веб-страницы ПК)
    server.on("/api/sync_rtc", HTTP_POST, [this]() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        bool ok = vkClock.syncNTPAndRTC(5000);
        server.send(ok ? 200 : 500, "application/json", ok ? "{\"status\":\"ok\"}" : "{\"status\":\"error\"}");
    });

    // Единый API для веб-редактора DialEditor (LIST, GET_CFG, PREVIEW_CFG, SAVE_CFG)
    server.on("/api/dial", HTTP_ANY, [this]() {
        server.sendHeader("Access-Control-Allow-Origin", "*");
        server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
        if (server.method() == HTTP_OPTIONS) {
            server.send(204);
            return;
        }
        String cmd = server.arg("cmd");
        String face = server.arg("face");
        String body = server.arg("plain");
        String resp = vkClock.processEditorCommand(cmd, face, body);
        server.send(200, "text/plain; charset=utf-8", resp);
    });

    server.begin();
#if DEBUG_MODE
    Serial.println("[WEB] HTTP Сервер запущен на порту 80.");
#endif
}

void WiFiConnect::handleRootPage() {
    if (!fsRef) return;

    String page = String(FPSTR(HTML_STYLE));
    String body = String(FPSTR(HTML_BODY));

    String modeText = (currentMode == Mode::AP_MODE)
        ? ("AP Mode: " + getAPIPAddress())
        : ("Connected to " + activeSSID + " | IP: " + getIPAddress());

    // Формируем список всех папок-циферблатов в LittleFS
    String dialOptions = "";
    File root = LittleFS.open("/");
    File entry = root.openNextFile();
    while (entry) {
        if (entry.isDirectory()) {
            String name = String(entry.name());
            if (name.startsWith("/")) name = name.substring(1);
            if (name.length() > 0) {
                String sel = (name == fsRef->config.activeDial) ? " selected" : "";
                dialOptions += "<option value=\"" + name + "\"" + sel + ">" + name + "</option>";
            }
        }
        entry = root.openNextFile();
    }
    if (dialOptions.length() == 0) {
        dialOptions = "<option value=\"rolex\" selected>rolex</option>";
    }

    body.replace("%MODE_INFO%", modeText);
    body.replace("%DIAL_OPTIONS%", dialOptions);
    body.replace("%SSID0_VAL%", fsRef->config.networks[0].ssid);
    body.replace("%PASS0_VAL%", fsRef->config.networks[0].pass);
    body.replace("%SSID1_VAL%", fsRef->config.networks[1].ssid);
    body.replace("%PASS1_VAL%", fsRef->config.networks[1].pass);
    body.replace("%SSID2_VAL%", fsRef->config.networks[2].ssid);
    body.replace("%PASS2_VAL%", fsRef->config.networks[2].pass);

    page += body;
    page += String(FPSTR(HTML_SCRIPT));

    server.sendHeader("Connection", "close");
    server.send(200, "text/html", page);
}

void WiFiConnect::handleSaveConfig() {
    if (!fsRef) {
        server.send(500, "text/plain", "NO_FS");
        return;
    }

    if (server.hasArg("active_dial")) {
        String d = server.arg("active_dial");
        d.trim();
        if (d.length() > 0) fsRef->config.activeDial = d;
    }

    for (int i = 0; i < MAX_WIFI_NETWORKS; i++) {
        String sArg = "ssid" + String(i);
        String pArg = "pass" + String(i);
        if (server.hasArg(sArg)) fsRef->config.networks[i].ssid = server.arg(sArg);
        if (server.hasArg(pArg)) fsRef->config.networks[i].pass = server.arg(pArg);
    }

    fsRef->saveConfig();

    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "SAVED");

    delay(800);
    ESP.restart();
}

void WiFiConnect::handle() {
    server.handleClient();
}

String WiFiConnect::getIPAddress() {
    return isConnected() ? WiFi.localIP().toString() : "0.0.0.0";
}

String WiFiConnect::getAPIPAddress() {
    return WiFi.softAPIP().toString();
}
