#pragma once
#include <Wire.h>
#include <LovyanGFX.hpp>
#include <Arduino_GFX_Library.h>
#include "board_config.h"

class LGFX_BoardDisplay : public lgfx::LGFX_Device {
    lgfx::Panel_NULL    _panel_null;
    Arduino_DataBus*    _qspi_bus = nullptr;
    Arduino_GFX*        _spd_gfx  = nullptr;

    void _resetViaTCA9554() {
        Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
        Wire.beginTransmission(TCA9554_I2C_ADDR);
        Wire.write(0x03);
        Wire.write(0x00);
        Wire.endTransmission();

        Wire.beginTransmission(TCA9554_I2C_ADDR);
        Wire.write(0x01);
        Wire.write(0x00);
        Wire.endTransmission();
        delay(50);

        Wire.beginTransmission(TCA9554_I2C_ADDR);
        Wire.write(0x01);
        Wire.write(0xFF);
        Wire.endTransmission();
        delay(120);
    }

public:
    LGFX_BoardDisplay() {
        auto cfg = _panel_null.config();
        cfg.panel_width  = LCD_WIDTH;
        cfg.panel_height = LCD_HEIGHT;
        _panel_null.config(cfg);
        setPanel(&_panel_null);

        _qspi_bus = new Arduino_ESP32QSPI(
            LCD_CS_PIN, LCD_CLK_PIN, LCD_D0_PIN, LCD_D1_PIN, LCD_D2_PIN, LCD_D3_PIN
        );
        _spd_gfx = new Arduino_SPD2010(_qspi_bus, GFX_NOT_DEFINED);
    }

    bool init(void) {
        pinMode(LCD_BL_PIN, OUTPUT);
        digitalWrite(LCD_BL_PIN, HIGH);
        _resetViaTCA9554();
        lgfx::LGFX_Device::init();
        return (_spd_gfx != nullptr) ? _spd_gfx->begin() : false;
    }

    void setRotation(uint_fast8_t r) {
        lgfx::LGFX_Device::setRotation(r);
        if (_spd_gfx) _spd_gfx->setRotation(r);
    }

    void setBrightness(uint8_t brightness) {
        analogWrite(LCD_BL_PIN, brightness);
    }

    void fillScreen(uint32_t color) {
        if (_spd_gfx) _spd_gfx->fillScreen((uint16_t)color);
    }

    // Принимает готовый 16-битный буфер из _canvas и мгновенно отправляет на SPD2010
    void pushCanvasBuffer(const uint16_t* buf, int w, int h) {
        if (_spd_gfx && buf) {
            _spd_gfx->draw16bitBeRGBBitmap(0, 0, (uint16_t*)buf, w, h);
        }
    }
};
