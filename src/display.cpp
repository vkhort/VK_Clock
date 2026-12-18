#include "display.h"

extern WorkLittleFS myFS;

Display::Display()
    : _brightness(DEFAULT_BRIGHTNESS),
      _currentStatus(""),
      _connectBaseText(""),
      _dotCount(0),
      _centerX(DIAL_CENTER_X),
      _centerY(DIAL_CENTER_Y),
      _bottomStatus("") {}

void Display::begin(uint8_t brightness) {
    _brightness = brightness;
    _tft.init();
    _tft.setRotation(0); // Портретная ориентация 240x280
    _tft.setBrightness(_brightness);
    _tft.fillScreen(TFT_BLACK);

//    _drawHeader();
}

void Display::setBrightness(uint8_t brightness) {
    _brightness = brightness;
    _tft.setBrightness(_brightness);
}

void Display::setDialCenter(int cx, int cy) {
    _centerX = cx;
    _centerY = cy;
}

void Display::setBottomStatus(const String& text) {
    _bottomStatus = text;
}

void Display::_drawHeader() {
    _tft.setTextDatum(MC_DATUM);
    _tft.setTextColor(TFT_CYAN, TFT_BLACK);
    _tft.setFont(&fonts::FreeSansBold18pt7b);
    _tft.drawString(APP_NAME, LCD_WIDTH / 2, _HEADER_Y);
}

void Display::_clearStatusLine() {
    _tft.fillRect(0, _STATUS_Y - (_STATUS_H / 2), LCD_WIDTH, _STATUS_H, TFT_BLACK);
}

void Display::showStatus(const String& text) {
    _currentStatus = text;
    if (_faceLoaded) {
        setBottomStatus(text);
        return;
    }
    _clearStatusLine();

    _tft.setTextDatum(MC_DATUM);
    _tft.setTextColor(TFT_WHITE, TFT_BLACK);
    _tft.setFont(&fonts::Font2);
    _tft.drawString(_currentStatus, LCD_WIDTH / 2, _STATUS_Y);
}

void Display::startConnect(const String& ssid) {
    _dotCount = 0;
    _connectBaseText = "Connect " + ssid;
    showStatus(_connectBaseText);
}

void Display::appendConnectDot() {
    _dotCount++;
    if (_dotCount > 10) {
        _dotCount = 1;
    }

    String line = _connectBaseText + " ";
    for (uint8_t i = 0; i < _dotCount; i++) {
        line += ".";
    }
    showStatus(line);
}

bool Display::_loadHandSprite(LGFX_Sprite& sprite, const String& path, float pivotRatioY) {
    uint32_t w = 0, h = 0;
    if (!myFS.getPngSize(path, w, h) || w == 0 || h == 0) {
#if DEBUG_MODE
        Serial.printf("[Display] Failed to read PNG size: %s\n", path.c_str());
#endif
        return false;
    }

    sprite.setColorDepth(16);
    if (!sprite.createSprite(w, h)) {
#if DEBUG_MODE
        Serial.printf("[Display] Sprite alloc failed for %s (%dx%d)\n", path.c_str(), w, h);
#endif
        return false;
    }

    uint8_t* pngBuf = nullptr;
    size_t pngSize = 0;
    if (!myFS.readFileToBuffer(path, &pngBuf, pngSize)) {
#if DEBUG_MODE
        Serial.printf("[Display] Failed to read file buffer: %s\n", path.c_str());
#endif
        return false;
    }

    sprite.fillScreen(_TRANSPARENT_KEY);
    bool ok = sprite.drawPng(pngBuf, pngSize, 0, 0);
    free(pngBuf);

    sprite.setPivot(w / 2.0f, h * pivotRatioY);

#if DEBUG_MODE
    Serial.printf("[Display] Loaded hand '%s' (%dx%d): %s\n", path.c_str(), w, h, ok ? "OK" : "FAIL");
#endif
    return ok;
}

bool Display::_loadSegmentSprite(LGFX_Sprite& sprite, const String& path) {
    uint32_t w = 0, h = 0;
    if (!myFS.getPngSize(path, w, h) || w == 0 || h == 0) return false;

    sprite.setColorDepth(16);
    if (!sprite.createSprite(w, h)) return false;

    uint8_t* pngBuf = nullptr;
    size_t pngSize = 0;
    if (!myFS.readFileToBuffer(path, &pngBuf, pngSize)) return false;

    sprite.fillScreen(_TRANSPARENT_KEY);
    bool ok = sprite.drawPng(pngBuf, pngSize, 0, 0);
    free(pngBuf);

    sprite.setPivot(w / 2.0f, h / 2.0f);
    return ok;
}

bool Display::_redrawBackground() {
    String actualDial = _activeDialDir + "/dial.png";
    uint32_t dw = 0, dh = 0;
    if (!myFS.getPngSize(actualDial, dw, dh) || dw == 0 || dh == 0) {
#if DEBUG_MODE
        Serial.printf("[Display] Dial file not found: %s\n", actualDial.c_str());
#endif
        return false;
    }

    uint8_t* dialBuf = nullptr;
    size_t dialSize = 0;
    if (!myFS.readFileToBuffer(actualDial, &dialBuf, dialSize)) {
        return false;
    }

    // Коэффициент масштабирования относительно базовой ширины 240 px
    // (для 240x280 и 240x240 равен 1.0; для 412x412 равен 1.7167)
    float uiScale = (float)LCD_WIDTH / 240.0f;
#if IS_ROUND_DISPLAY
    uiScale *= _roundScale;
    int cx = LCD_WIDTH / 2;
    int cy = LCD_HEIGHT / 2;
#else
    int cx = (int)roundf(_centerX * uiScale);
    int cy = (int)roundf(_centerY * uiScale);
#endif

    _bgSprite.fillSprite(TFT_BLACK);

    if (fabsf(uiScale - 1.0f) < 0.01f) {
        int offsetX = cx - ((int)dw / 2);
        int offsetY = cy - ((int)dh / 2);
        bool dialOk = _bgSprite.drawPng(dialBuf, dialSize, offsetX, offsetY);
        free(dialBuf);
        return dialOk;
    } else {
        LGFX_Sprite tmpDial(&_tft);
        tmpDial.setColorDepth(16);
        tmpDial.setPsram(true);
        if (!tmpDial.createSprite(dw, dh)) {
            free(dialBuf);
            return false;
        }
        bool pngOk = tmpDial.drawPng(dialBuf, dialSize, 0, 0);
        free(dialBuf);
        if (!pngOk) {
            tmpDial.deleteSprite();
            return false;
        }

        tmpDial.setPivot(dw / 2.0f, dh / 2.0f);
        _bgSprite.setPivot(cx, cy);
        tmpDial.pushRotateZoom(&_bgSprite, 0.0f, uiScale, uiScale);
        tmpDial.deleteSprite();
        return true;
    }
}

bool Display::loadWatchFace(const String& dialName) {
    _activeDialDir = dialName.startsWith("/") ? dialName : ("/" + dialName);

    // Используем центр текущего профиля платы (в базовых координатах 240x280 / 240x240)
#if IS_ROUND_DISPLAY
    _centerX = 120;
    _centerY = 120;
#else
    _centerX = myFS.config.dialCenterX;
    _centerY = myFS.config.dialCenterY;
#endif

    _bgSprite.setColorDepth(16);
    _bgSprite.setPsram(true);
    _canvas.setColorDepth(16);
    _canvas.setPsram(true);

    if (!_bgSprite.createSprite(LCD_WIDTH, LCD_HEIGHT) ||
        !_canvas.createSprite(LCD_WIDTH, LCD_HEIGHT)) {
#if DEBUG_MODE
        Serial.println("[Display] Failed to create main PSRAM sprites!");
#endif
        return false;
    }

    _parseDialConfig(_activeDialDir + "/config");

    if (!_redrawBackground()) return false;

    // Загружаем стрелки (если файлы присутствуют в папке циферблата)
    _loadHandSprite(_hourSprite, _activeDialDir + "/hour_hand.png", 0.78f);
    _loadHandSprite(_minSprite,  _activeDialDir + "/minute_hand.png", 0.85f);
    _loadHandSprite(_secSprite,  _activeDialDir + "/second_hand.png", 0.76f);
    _loadHandSprite(_subSprite,  _activeDialDir + "/subdial_hand.png", 0.82f);

    // Загружаем сегменты (если файлы присутствуют в папке циферблата)
    _loadSegmentSprite(_segHourSprite,  _activeDialDir + "/hour_segment.png");
    _loadSegmentSprite(_segMinSprite,   _activeDialDir + "/minute_segment.png");
    _loadSegmentSprite(_segSecSprite,   _activeDialDir + "/second_segment.png");
    _loadSegmentSprite(_segSmallSprite, _activeDialDir + "/small_segment.png");

    _faceLoaded = (_itemCount > 0);
    return _faceLoaded;
}

bool Display::applyPreviewConfig(const String& dialName, const String& cfgText) {
    String targetDir = dialName.startsWith("/") ? dialName : ("/" + dialName);
    if (!_faceLoaded || targetDir != _activeDialDir) {
        if (!loadWatchFace(dialName)) return false;
    }

    if (!_parseDialConfigFromText(cfgText)) return false;
    return _redrawBackground();
}

void Display::renderAnalogTime(int hours, int minutes, int seconds, int day, int month, int wday) {
    if (!_faceLoaded) return;

    float uiScale = (float)LCD_WIDTH / 240.0f;
    #if IS_ROUND_DISPLAY
        uiScale *= _roundScale;
    #endif

    // 1. Копируем фон на рабочий холст
    _bgSprite.pushSprite(&_canvas, 0, 0);

    // 2. Отрисовываем элементы с учётом масштаба экрана
    for (int i = 0; i < _itemCount; i++) {
        DialItem& it = _items[i];

#if IS_ROUND_DISPLAY
        float hx = (LCD_WIDTH / 2.0f) + (it.x - 120.0f) * uiScale;
        float hy = (LCD_HEIGHT / 2.0f) + (it.y - 120.0f) * uiScale;
#else
        float hx = it.x * uiScale;
        float hy = it.y * uiScale;
#endif

        if (it.type == "hand") {
            LGFX_Sprite* targetSprite = nullptr;
            float angle = 0.0f;

            if (it.subType == "hour")        targetSprite = &_hourSprite;
            else if (it.subType == "minute") targetSprite = &_minSprite;
            else if (it.subType == "second") targetSprite = &_secSprite;
            else if (it.subType == "small")  targetSprite = &_subSprite;

            if (it.source == "Hour")        angle = ((hours % 12) + minutes / 60.0f) * 30.0f;
            else if (it.source == "Minute") angle = (minutes + seconds / 60.0f) * 6.0f;
            else if (it.source == "Second") angle = seconds * 6.0f;
            else if (it.source == "Month")  angle = (month % 12) * 30.0f;
            else if (it.source == "Date")   angle = (day % 30) * 12.0f;
            else if (it.source == "Week")   angle = (wday % 7) * (360.0f / 7.0f);

            if (targetSprite && targetSprite->width() > 0) {
                targetSprite->setPivot(targetSprite->width() / 2.0f, targetSprite->height() * it.pivotY);
                _canvas.setPivot(hx, hy);
                targetSprite->pushRotateZoom(&_canvas, angle, it.scale * uiScale, it.scale * uiScale, _TRANSPARENT_KEY);
            }
        } else if (it.type == "rect") {
            bool visible = (it.blinkMs == 0) || ((millis() / it.blinkMs) % 2 == 0);

int sx = (int)roundf(hx);
int sy = (int)roundf(hy);
            int sw = (int)roundf(it.w * uiScale);
            int sh = (int)roundf(it.h * uiScale);

            if (it.bgColor != _TRANSPARENT_KEY) {
                _canvas.fillRect(sx, sy, sw, sh, it.bgColor);
            }

            if (visible) {
                LGFX_Sprite* segSpr = &_segSmallSprite;
                if (it.subType == "hour")        segSpr = &_segHourSprite;
                else if (it.subType == "minute") segSpr = &_segMinSprite;
                else if (it.subType == "second") segSpr = &_segSecSprite;

                char buf[16] = {0};
                bool isNumeric = true;

                if (it.source == "Hour") {
                    snprintf(buf, sizeof(buf), "%02d", hours);
                } else if (it.source == "Minute") {
                    snprintf(buf, sizeof(buf), "%02d", minutes);
                } else if (it.source == "Second") {
                    snprintf(buf, sizeof(buf), "%02d", seconds);
                } else if (it.source == "Month") {
                    snprintf(buf, sizeof(buf), "%d", month);
                } else if (it.source == "Date") {
                    snprintf(buf, sizeof(buf), "%02d", day);
                } else if (it.source == "Blink" || it.source == "Colon") {
                    strcpy(buf, ":");
                } else if (it.source == "Weekday" || it.source == "Week") {
                    static const char* WDAYS[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
                    strcpy(buf, WDAYS[wday % 7]);
                    isNumeric = false;
                } else {
                    strncpy(buf, it.source.c_str(), sizeof(buf) - 1);
                    isNumeric = false;
                }

                if (isNumeric) {
                    _drawSevenSegmentItem(segSpr, String(buf), sx + 1, sy + 1, sw - 2, sh - 2, it.fgColor);
                } else {
                    _drawFourteenSegmentText(segSpr, String(buf), sx + 1, sy + 1, sw - 2, sh - 2, it.fgColor);
                }
            }
        }
    }

    // 3. Служебные полосы выводятся ТОЛЬКО на прямоугольном экране (1.69")
#if !IS_ROUND_DISPLAY
    if (_showTopTitle) {
        _canvas.fillRect(0, 0, LCD_WIDTH, 16, TFT_BLACK);
        _canvas.setTextDatum(MC_DATUM);
        _canvas.setTextColor(TFT_CYAN, TFT_BLACK);
        _canvas.setFont(&fonts::Font2);
        _canvas.drawString(APP_NAME, LCD_WIDTH / 2, 8);
    }

    if (_bottomStatus.length() > 0) {
        _canvas.fillRect(0, LCD_HEIGHT - _BOTTOM_BAR_H, LCD_WIDTH, _BOTTOM_BAR_H, TFT_BLACK);
        _canvas.drawFastHLine(0, LCD_HEIGHT - _BOTTOM_BAR_H, LCD_WIDTH, 0x041F);
        _canvas.setTextDatum(MC_DATUM);
        _canvas.setTextColor(0x7E7F, TFT_BLACK);
        _canvas.setFont(&fonts::Font0);
        _canvas.drawString(_bottomStatus, LCD_WIDTH / 2, LCD_HEIGHT - (_BOTTOM_BAR_H / 2));
    }
#endif

    // 4. Вывод готового кадра на экран
#if defined(BOARD_WAVESHARE_146)
    _tft.pushCanvasBuffer((const uint16_t*)_canvas.getBuffer(), LCD_WIDTH, LCD_HEIGHT);
#else
    _canvas.pushSprite(&_tft, 0, 0);
#endif
}

bool Display::_parseDialConfigFromText(const String& content) {
    _itemCount = 0;
    _roundScale = 1.0f;
    int idx = 0;

    while (idx < (int)content.length() && _itemCount < MAX_DIAL_ITEMS) {
        int nextLine = content.indexOf('\n', idx);
        if (nextLine == -1) nextLine = content.length();

        String line = content.substring(idx, nextLine);
        idx = nextLine + 1;
        line.trim();

        if (line.length() == 0 || line.startsWith("#")) continue;

        int eq = line.indexOf('=');
        if (eq == -1) continue;

        String key = line.substring(0, eq);
        String val = line.substring(eq + 1);
        key.trim();
        val.trim();

        if (key == "centerX") {
            _centerX = val.toInt();
        } else if (key == "centerY") {
            _centerY = val.toInt();
        } else if (key == "roundScale") {
            float rs = val.toFloat();
            if (rs >= 0.3f && rs <= 1.5f) _roundScale = rs;
        } else if (key.startsWith("item")) {
            String parts[11];
            int pCount = 0;
            int start = 0;
            while (start < (int)val.length() && pCount < 11) {
                int sep = val.indexOf('|', start);
                if (sep == -1) sep = val.length();
                parts[pCount++] = val.substring(start, sep);
                start = sep + 1;
            }

            if (pCount >= 5) {
                DialItem& it = _items[_itemCount];
                it.type    = parts[0];
                it.subType = parts[1];
                it.source  = parts[2];
                it.x       = parts[3].toInt();
                it.y       = parts[4].toInt();

                if (it.type == "hand") {
                    it.pivotY = (pCount > 5) ? parts[5].toFloat() : 0.80f;
                    it.scale  = (pCount > 6) ? parts[6].toFloat() : 1.0f;
                } else if (it.type == "rect") {
                    it.w       = (pCount > 5) ? parts[5].toInt() : 40;
                    it.h       = (pCount > 6) ? parts[6].toInt() : 24;
                    it.fgColor = (pCount > 7) ? (uint16_t)strtol(parts[7].c_str(), nullptr, 16) : TFT_WHITE;
                    it.bgColor = (pCount > 8) ? (uint16_t)strtol(parts[8].c_str(), nullptr, 16) : TFT_BLACK;
                    it.blinkMs = (pCount > 9) ? parts[9].toInt() : 0;
                }
                _itemCount++;
            }
        }
    }

#if DEBUG_MODE
    Serial.printf("[Display] Parsed %d items (center %d,%d)\n", _itemCount, _centerX, _centerY);
#endif
    return (_itemCount > 0);
}

bool Display::_parseDialConfig(const String& cfgPath) {
    uint8_t* buf = nullptr;
    size_t size = 0;

    if (!myFS.readFileToBuffer(cfgPath, &buf, size)) {
#if DEBUG_MODE
        Serial.printf("[Display] Dial config not found: %s\n", cfgPath.c_str());
#endif
        return false;
    }

    String content = "";
    content.reserve(size + 1);
    for (size_t i = 0; i < size; i++) {
        content += (char)buf[i];
    }
    free(buf);

    return _parseDialConfigFromText(content);
}

void Display::_drawSegmentPiece(LGFX_Sprite* spr, float cx, float cy, float len, float thick, float angleDeg, uint16_t color) {
    if (spr && spr->width() > 0 && spr->height() > 0) {
        float scaleX = len / (float)spr->width();
        float scaleY = thick / (float)spr->height();
        spr->setPivot(spr->width() / 2.0f, spr->height() / 2.0f);
        _canvas.setPivot(cx, cy);
        spr->pushRotateZoom(&_canvas, angleDeg, scaleX, scaleY, _TRANSPARENT_KEY);
    } else {
        // Резервная отрисовка, если PNG сегмента не загружен
        if (angleDeg == 0.0f) {
            _canvas.fillRect((int)(cx - len / 2), (int)(cy - thick / 2), (int)len, (int)thick, color);
        } else {
            _canvas.fillRect((int)(cx - thick / 2), (int)(cy - len / 2), (int)thick, (int)len, color);
        }
    }
}

void Display::_drawSevenSegmentItem(LGFX_Sprite* spr, const String& text, int x, int y, int w, int h, uint16_t color) {
    static const char* SEG7[11] = {
        "1111110", // 0
        "0110000", // 1
        "1101101", // 2
        "1111001", // 3
        "0110011", // 4
        "1011011", // 5
        "1011111", // 6
        "1110000", // 7
        "1111111", // 8
        "1111011", // 9
        "0000001"  // -
    };

    int count = text.length();
    if (count == 0) return;

    float gap = max(2.0f, w * 0.08f);
    float charW = (w - gap * (count - 1)) / (float)count;
    float segLenH = charW * 0.78f;
    float segLenV = (h * 0.5f) * 0.82f;
    float thick = max(3.0f, min(charW * 0.24f, h * 0.12f));

    for (int idx = 0; idx < count; idx++) {
        char ch = text[idx];
        float bx = x + idx * (charW + gap);

        if (ch == ':') {
            int r = max(2, (int)(thick * 0.45f));
            int cx = (int)(bx + charW / 2.0f);
            _canvas.fillRect(cx - r, (int)(y + h * 0.30f) - r, r * 2, r * 2, color);
            _canvas.fillRect(cx - r, (int)(y + h * 0.70f) - r, r * 2, r * 2, color);
            continue;
        }

        int mapIdx = -1;
        if (ch >= '0' && ch <= '9') mapIdx = ch - '0';
        else if (ch == '-') mapIdx = 10;
        if (mapIdx < 0) continue;

        const char* m = SEG7[mapIdx];
        float midX = bx + charW / 2.0f;
        float topY = y + thick * 0.6f;
        float midY = y + h / 2.0f;
        float botY = y + h - thick * 0.6f;
        float leftX = bx + thick * 0.6f;
        float rightX = bx + charW - thick * 0.6f;

        if (m[0] == '1') _drawSegmentPiece(spr, midX, topY, segLenH, thick, 0.0f, color);
        if (m[1] == '1') _drawSegmentPiece(spr, rightX, (topY + midY) / 2.0f, segLenV, thick, 90.0f, color);
        if (m[2] == '1') _drawSegmentPiece(spr, rightX, (midY + botY) / 2.0f, segLenV, thick, 90.0f, color);
        if (m[3] == '1') _drawSegmentPiece(spr, midX, botY, segLenH, thick, 0.0f, color);
        if (m[4] == '1') _drawSegmentPiece(spr, leftX, (midY + botY) / 2.0f, segLenV, thick, 90.0f, color);
        if (m[5] == '1') _drawSegmentPiece(spr, leftX, (topY + midY) / 2.0f, segLenV, thick, 90.0f, color);
        if (m[6] == '1') _drawSegmentPiece(spr, midX, midY, segLenH, thick, 0.0f, color);
    }
}

void Display::_drawFourteenSegmentText(LGFX_Sprite* spr, const String& text, int x, int y, int w, int h, uint16_t color) {
    auto getMask14 = [](char c) -> const char* {
        switch (toupper(c)) {
            case 'A': return "11101111000000";
            case 'D': return "11110000010010";
            case 'E': return "10011111000000";
            case 'F': return "10001111000000";
            case 'H': return "01101111000000";
            case 'I': return "10010000010010";
            case 'M': return "01101100101000";
            case 'N': return "01101100100001";
            case 'O': return "11111100000000";
            case 'R': return "11001111000001";
            case 'S': return "10110111000000";
            case 'T': return "10000000010010";
            case 'U': return "01111100000000";
            case 'W': return "01101100000101";
            default:  return nullptr;
        }
    };

    int count = text.length();
    if (count == 0) return;

    float gap = max(2.0f, w * 0.07f);
    float charW = (w - gap * (count - 1)) / (float)count;
    float thick = max(2.0f, min(charW * 0.18f, h * 0.11f));
    float segH = charW * 0.76f;
    float segHalfH = charW * 0.36f;
    float segV = (h * 0.5f) * 0.80f;
    float diagLen = hypotf(charW * 0.34f, h * 0.34f);
    float diagAng = atan2f(h * 0.34f, charW * 0.34f) * 180.0f / PI;

    for (int idx = 0; idx < count; idx++) {
        const char* m = getMask14(text[idx]);
        if (!m) continue;

        float bx = x + idx * (charW + gap);
        float midX = bx + charW / 2.0f;
        float topY = y + thick * 0.6f;
        float midY = y + h / 2.0f;
        float botY = y + h - thick * 0.6f;
        float leftX = bx + thick * 0.6f;
        float rightX = bx + charW - thick * 0.6f;

        if (m[0]  == '1') _drawSegmentPiece(spr, midX, topY, segH, thick, 0.0f, color);
        if (m[1]  == '1') _drawSegmentPiece(spr, rightX, (topY + midY) / 2.0f, segV, thick, 90.0f, color);
        if (m[2]  == '1') _drawSegmentPiece(spr, rightX, (midY + botY) / 2.0f, segV, thick, 90.0f, color);
        if (m[3]  == '1') _drawSegmentPiece(spr, midX, botY, segH, thick, 0.0f, color);
        if (m[4]  == '1') _drawSegmentPiece(spr, leftX, (midY + botY) / 2.0f, segV, thick, 90.0f, color);
        if (m[5]  == '1') _drawSegmentPiece(spr, leftX, (topY + midY) / 2.0f, segV, thick, 90.0f, color);
        if (m[6]  == '1') _drawSegmentPiece(spr, (leftX + midX) / 2.0f, midY, segHalfH, thick, 0.0f, color);
        if (m[7]  == '1') _drawSegmentPiece(spr, (midX + rightX) / 2.0f, midY, segHalfH, thick, 0.0f, color);
        if (m[8]  == '1') _drawSegmentPiece(spr, (leftX + midX) / 2.0f, (topY + midY) / 2.0f, diagLen, thick, diagAng, color);
        if (m[9]  == '1') _drawSegmentPiece(spr, midX, (topY + midY) / 2.0f, segV, thick, 90.0f, color);
        if (m[10] == '1') _drawSegmentPiece(spr, (midX + rightX) / 2.0f, (topY + midY) / 2.0f, diagLen, thick, -diagAng, color);
        if (m[11] == '1') _drawSegmentPiece(spr, (leftX + midX) / 2.0f, (midY + botY) / 2.0f, diagLen, thick, -diagAng, color);
        if (m[12] == '1') _drawSegmentPiece(spr, midX, (midY + botY) / 2.0f, segV, thick, 90.0f, color);
        if (m[13] == '1') _drawSegmentPiece(spr, (midX + rightX) / 2.0f, (midY + botY) / 2.0f, diagLen, thick, diagAng, color);
    }
}
