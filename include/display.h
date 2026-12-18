#pragma once

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "config_task.h"
#include "classes.h"

#define MAX_DIAL_ITEMS 10

struct DialItem {
    String type;        // "hand" или "rect"
    String subType;     // Для hand: "hour", "minute", "second", "small"; для rect: "font", "sprites"
    String source;      // "Hour", "Minute", "Second", "Month", "Week", "Date", "DayNight"
    int x;
    int y;
    int w;              // Для rect
    int h;              // Для rect
    float pivotY;       // Для hand (ось вращения 0.0..1.0)
    float scale;        // Для hand (масштаб)
    uint16_t fgColor;   // Для rect (цвет текста)
    uint16_t bgColor;   // Для rect (цвет фона)
    uint32_t blinkMs;   // Для rect (период мигания)
};

// Конфигурация шины SPI и панели ST7789V2 для Waveshare ESP32-S3-Touch-LCD-1.69
#if defined(BOARD_WAVESHARE_169)
    #include "boards/waveshare_169/board_display.h"
#elif defined(BOARD_WAVESHARE_146)
    #include "boards/waveshare_146/board_display.h"
#elif defined(BOARD_S3ZERO_GC9A01)
    #include "boards/s3zero_gc9a01/board_display.h"
#endif


// Класс управления выводом на дисплей
class Display {
private:
    LGFX_BoardDisplay _tft;
    uint8_t _brightness;
    String _currentStatus;
    String _connectBaseText;
    uint8_t _dotCount;

    LGFX_Sprite _bgSprite{&_tft};
    LGFX_Sprite _canvas{&_tft};
    LGFX_Sprite _hourSprite{&_tft};
    LGFX_Sprite _minSprite{&_tft};
    LGFX_Sprite _secSprite{&_tft};
    LGFX_Sprite _subSprite{&_tft};
    LGFX_Sprite _segHourSprite{&_tft};
    LGFX_Sprite _segMinSprite{&_tft};
    LGFX_Sprite _segSecSprite{&_tft};
    LGFX_Sprite _segSmallSprite{&_tft};

    bool _faceLoaded = false;
    static constexpr uint16_t _TRANSPARENT_KEY = 0xF81F;

    bool _showTopTitle = true;

    static constexpr int _HEADER_Y      = 55;
    static constexpr int _STATUS_Y      = 130;
    static constexpr int _STATUS_H      = 60;
    static constexpr int _BOTTOM_BAR_H  = 18;

    String _activeDialDir;
    DialItem _items[MAX_DIAL_ITEMS];
    int _itemCount = 0;

    int _centerX = DIAL_CENTER_X;
    int _centerY = DIAL_CENTER_Y;
    float _roundScale = 1.0f;
    String _bottomStatus = "";

    void _drawHeader();
    void _clearStatusLine();
    bool _loadHandSprite(LGFX_Sprite& sprite, const String& path, float pivotRatioY);
    bool _parseDialConfigFromText(const String& content);
    bool _parseDialConfig(const String& cfgPath);
    bool _redrawBackground();

public:
    Display();

    void begin(uint8_t brightness = DEFAULT_BRIGHTNESS);
    void setBrightness(uint8_t brightness);
    void setTopTitleVisible(bool show) { _showTopTitle = show; }

    void setDialCenter(int cx, int cy);
    int getDialCenterX() const { return _centerX; }
    int getDialCenterY() const { return _centerY; }

    // Вывод текста в стартовую информационную строку (до загрузки циферблата)
    void showStatus(const String& text);

    // Нижняя служебная строка поверх циферблата (нижние 18 px)
    void setBottomStatus(const String& text);

    // Начало подключения к сети ("Connect <SSID>") и добавление бегущих точек
    void startConnect(const String& ssid);
    void appendConnectDot();

    // Загрузка циферблата и отрисовка аналогового времени
    bool loadWatchFace(const String& dialName = DEFAULT_ACTIVE_DIAL);
    bool applyPreviewConfig(const String& dialName, const String& cfgText);
    void renderAnalogTime(int hours, int minutes, int seconds, int day, int month, int wday = 1);

    bool _loadSegmentSprite(LGFX_Sprite& sprite, const String& path);
    void _drawSegmentPiece(LGFX_Sprite* spr, float cx, float cy, float len, float thick, float angleDeg, uint16_t color);
    void _drawSevenSegmentItem(LGFX_Sprite* spr, const String& text, int x, int y, int w, int h, uint16_t color);
    void _drawFourteenSegmentText(LGFX_Sprite* spr, const String& text, int x, int y, int w, int h, uint16_t color);

};
