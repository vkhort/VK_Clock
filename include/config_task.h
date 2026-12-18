#pragma once

#include <Arduino.h>
#include "config.h"

// ============================================================
//  ОСНОВНЫЕ ПАРАМЕТРЫ ПРИЛОЖЕНИЯ VK_CLOCK
// ============================================================
#define APP_VERSION                 "1.0.0"

// Параметры циферблатов в LittleFS
#define WATCHFACES_DIR              "/x"
#define DEFAULT_WATCHFACE           "default"
#define DEFAULT_ACTIVE_DIAL         "rolex"

// ==================== НАСТРОЙКИ OPENWEATHERMAP ====================
inline String apiKey = "***************************************";
inline int cityId = 559853;  // Gorki
inline String units = "metric";
inline String lang = "en";  // ru или en

// ==================== НАСТРОЙКИ ВРЕМЕНИ ====================
inline const char* ntpServer = "pool.ntp.org";
inline const long gmtOffset = 10800;
inline const int daylightOffset = 0;

// Omkar Cloud API ключ для золота (пользователь может изменить через веб)
inline String omkarCloudAPI = "***************************************"; // для курса золота - GOLD

struct Currency {
    String name;
    String url;
    String jsonPath;
};

inline Currency currencies[] = {
  {"BTC", "https://binance.com", "price"},
  {"BRENT", "https://commodities-api.com", "rates.BRENT"},
  {"EUR", "https://exchangerate-api.com", "rates.EUR"},
  {"RUB", "https://exchangerate-api.com", "rates.RUB"},
  {"CNY", "https://exchangerate-api.com", "rates.CNY"}
};

inline const int CURRENCY_COUNT = 5;

// Замените нижнюю часть include/config_task.h (начиная с РАСПИНОВКА ДИСПЛЕЯ...) на этот блок:

// ============================================================
//  ВЫБОР АППАРАТНОГО ПРОФИЛЯ ПЛАТЫ
// ============================================================
#if !defined(BOARD_WAVESHARE_169) && !defined(BOARD_WAVESHARE_146) && !defined(BOARD_S3ZERO_GC9A01)
    #define BOARD_WAVESHARE_169
#endif

#if defined(BOARD_WAVESHARE_169)
    #include "boards/waveshare_169/board_config.h"
#elif defined(BOARD_WAVESHARE_146)
    #include "boards/waveshare_146/board_config.h"
#elif defined(BOARD_S3ZERO_GC9A01)
    #include "boards/s3zero_gc9a01/board_config.h"
#endif

#define DISPLAY_REFRESH_MS          500
#define NTP_RETRY_INTERVAL          20      // Интервал повтора при неудаче (сек)
#define NTP_SUCCESS_INTERVAL        86400   // Интервал синхронизации при успехе (24 часа)
