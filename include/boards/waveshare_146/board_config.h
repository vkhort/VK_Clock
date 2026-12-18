#pragma once

#define BOARD_NAME                  "Waveshare_146"
#define IS_ROUND_DISPLAY            1
#define HAS_EXT_RTC                 1

// QSPI пины дисплея SPD2010 на Waveshare ESP32-S3-Touch-LCD-1.46
#define LCD_CS_PIN                  21
#define LCD_CLK_PIN                 40
#define LCD_D0_PIN                  46
#define LCD_D1_PIN                  45
#define LCD_D2_PIN                  42
#define LCD_D3_PIN                  41
#define LCD_RST_PIN                 -1      // Сброс через расширитель I2C TCA9554
#define LCD_BL_PIN                  5

#define LCD_WIDTH                   412
#define LCD_HEIGHT                  412
#define DIAL_CENTER_X               206
#define DIAL_CENTER_Y               206
#define DEFAULT_BRIGHTNESS          200

// Шина I2C (RTC PCF85063 + тач SPD2010 + IMU QMI8658 + TCA9554)
#define I2C_SDA_PIN                 11
#define I2C_SCL_PIN                 10
#define TCA9554_I2C_ADDR            0x20

#define SYS_EN_PIN                  -1
