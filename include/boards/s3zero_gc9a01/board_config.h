#pragma once

#define BOARD_NAME                  "S3Zero_GC9A01"
#define IS_ROUND_DISPLAY            1
#define HAS_EXT_RTC                 0       // Внешнего I2C RTC нет (работает внутренний RTC ESP32-S3)

// Твои проверенные пины для GC9A01 на ESP32-S3-Zero
#define LCD_CLK_PIN                 12
#define LCD_DIN_PIN                 11
#define LCD_DC_PIN                  8
#define LCD_CS_PIN                  10
#define LCD_RST_PIN                 9
#define LCD_BL_PIN                  -1      // Подсветка без отдельного пина (напрямую 3.3V)

#define LCD_WIDTH                   240
#define LCD_HEIGHT                  240
#define DIAL_CENTER_X               120
#define DIAL_CENTER_Y               120
#define DEFAULT_BRIGHTNESS          255

#define I2C_SDA_PIN                 -1
#define I2C_SCL_PIN                 -1
#define SYS_EN_PIN                  -1
