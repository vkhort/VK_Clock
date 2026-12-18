#include <Arduino.h>
#include "config_task.h"
#include "classes.h"
#include "display.h"
#include "VK_Clock.h"

Display display;
WorkLittleFS myFS;
WiFiConnect wifiMgr;
VKClock vkClock;

void setup() {
#if SYS_EN_PIN >= 0
    pinMode(SYS_EN_PIN, OUTPUT);
    digitalWrite(SYS_EN_PIN, HIGH);
#endif

    Serial.begin(115200);
#if DEBUG_MODE
    delay(300);
    Serial.println("\n=== Starting " APP_NAME " ===");
#endif

    // 1. Запуск дисплея
    display.begin(DEFAULT_BRIGHTNESS);

    // 2. Монтирование LittleFS и чтение /config (с дозаписью недостающих строк)
    if (!myFS.begin()) {
        display.showStatus("LittleFS Error!");
        while (true) { delay(1000); }
    }
    myFS.loadConfig();

    // 3. Мгновенный старт RTC и отрисовка циферблата ДО подключения к Wi-Fi
    vkClock.begin();

    // 4. Подключение к Wi-Fi (STA -> AP) и запуск веб-сервера
    wifiMgr.setupWiFi(myFS);

    // 5. Синхронизация NTP и вывод IP / статуса в нижней полосе экрана
    vkClock.onWiFiReady();
}

void loop() {
    wifiMgr.handle();
    vkClock.update();
    delay(10);
}
