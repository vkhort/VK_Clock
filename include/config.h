#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#ifndef DEBUG_MODE
#define DEBUG_MODE              0
#endif

// ============================================================
//  НАСТРОЙКИ WI-FI ПО УМОЛЧАНИЮ (3 слота)
// ============================================================
#define CONFIG_FILE             "/config"
#define DELETE_CURRENT_CONFIG   0
#define MAX_WIFI_NETWORKS       3
#define MAX_SSID_LEN            32
#define MAX_PWD_LEN             64

// ============================================================
//  ОСНОВНЫЕ ПАРАМЕТРЫ ПРИЛОЖЕНИЯ VK_CLOCK
// ============================================================
#define APP_NAME                "VK_Clock"
#define APP_PASS                "12345678"
#define SSID0                   "VK_Clock"
#define PASS0                   "12345678"
#define SSID1                   ""
#define PASS1                   ""
#define SSID2                   ""
#define PASS2                   ""

// Таймауты и параметры сети
#define WIFI_RETRY_DELAY_MS     500
#define WIFI_TIMEOUT_MS         5000
#define NET_STABILIZATION_DELAY_MS   60
#define START_WIFI_PROTECTION_MS     4000

#endif // CONFIG_H
