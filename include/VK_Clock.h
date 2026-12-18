#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>

#include "config.h"
#include "config_task.h"
#include "display.h"
#include "classes.h"

#define PCF85063_ADDR 0x51

// ==================== КЛАСС АППАРАТНЫХ ЧАСОВ PCF85063 ====================
class WorkRTC {
private:
    bool _initialized;

    uint8_t _decToBcd(uint8_t val) { return (val / 10 * 16) + (val % 10); }
    uint8_t _bcdToDec(uint8_t val) { return (val / 16 * 10) + (val % 16); }

public:
    WorkRTC();

    bool begin();
    bool readTimeToSystem();                         // Чтение из PCF85063 в системное время ESP32
    bool writeSystemTime(const struct tm& timeinfo); // Запись актуального времени в PCF85063
    bool isReady() const { return _initialized; }
};

// ==================== ОСНОВНОЙ КЛАСС ЧАСОВ VK_CLOCK ====================
class VKClock {
private:
    WorkRTC _rtc;
    bool _timeSynced;
    bool _faceReady;
    unsigned long _lastTickMs;
    unsigned long _lastNtpAttemptMs;
    struct tm _timeInfo;

    void _renderNow();

public:
    VKClock();

    // Шаг 1 при старте: чтение RTC -> загрузка циферблата -> мгновенный вывод времени
    void begin();

    // Шаг 2 при старте (после подключения Wi-Fi): сверка NTP и обновление нижней строки статуса
    void onWiFiReady();

    // Обновление нижней служебной строки (IP / статус Wi-Fi / NTP)
    void updateStatusLine();

    // Основной цикл обновления (вызывается в loop())
    void update();

    // Принудительная синхронизация по NTP и запись в микросхему RTC (для старта и API)
    bool syncNTPAndRTC(uint32_t timeoutMs = 5000);

    // Обработчик команд от веб-редактора DialEditor (LIST, GET_CFG, PREVIEW_CFG, SAVE_CFG)
    String processEditorCommand(const String& cmd, const String& face, const String& body);
    void handleSerialEditor();

    bool isTimeSynced() const { return _timeSynced; }
};
