#pragma once

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <Network.h>
#include <WiFi.h>
#include <WebServer.h>

#include "config.h"
#include "config_task.h"
#include "html_const.h"

// #include "display.h"
class Display; // Предварительное объявление класса дисплея

#ifndef MAX_WIFI_NETWORKS
#define MAX_WIFI_NETWORKS 3
#endif

struct WiFiNetwork {
    String ssid;
    String pass;
};

// ==================== КЛАСС РАБОТЫ С LITTLEFS ====================
class WorkLittleFS {
public:
    struct ConfigData {
        WiFiNetwork networks[MAX_WIFI_NETWORKS];
        String apSsid;
        String apPass;
        String activeDial;
        int dialCenterX;
        int dialCenterY;

        ConfigData() {
            networks[0] = { SSID0, PASS0 };
            networks[1] = { SSID1, PASS1 };
            networks[2] = { SSID2, PASS2 };
            apSsid = APP_NAME;
            apPass = APP_PASS;
            activeDial = DEFAULT_ACTIVE_DIAL;
            dialCenterX = DIAL_CENTER_X;
            dialCenterY = DIAL_CENTER_Y;
        }
    };

    bool fileExists(const String& path);
    bool getPngSize(const String& path, uint32_t& width, uint32_t& height);
    bool readFileToBuffer(const String& path, uint8_t** outBuf, size_t& outSize);

    ConfigData config;

private:
    String configPath;
    String tempPath;
    bool _initialized;

    bool writeRawText(const String& path, const String& content);
    String readRawText(const String& path);

public:
    WorkLittleFS(const String& configFile = CONFIG_FILE);

    bool begin(bool formatOnFail = true);
    bool formatFS();
    bool exists();
    bool createConfigIfNotExists();
    bool loadConfig();
    bool saveConfig();
    bool saveConfig(const ConfigData& data);
    bool updateValue(const String& key, const String& value);
    void setDefaults(ConfigData& data);
    bool deleteConfig();
    void printDirectory(const String& path = "/", uint8_t numSpaces = 2);
};

// ==================== КЛАСС РАБОТЫ С WI-FI И WEB-СЕРВЕРОМ ====================
class WiFiConnect {
public:
    enum class Mode { STA_MODE, AP_MODE, DISCONNECTED };
    enum class Status { IDLE, CONNECTING, CONNECTED, FAILED, AP_ACTIVE };

    WiFiConnect();

    bool setupWiFi(WorkLittleFS& fs);
    void handle();

    String getIPAddress();
    String getAPIPAddress();
    String getCurrentSSID() const { return activeSSID; }
    Mode getMode() const { return currentMode; }
    Status getStatus() const { return currentStatus; }
    bool isConnected() const { return WiFi.status() == WL_CONNECTED; }

private:
    Mode currentMode;
    Status currentStatus;
    String activeSSID;

    WorkLittleFS* fsRef;
    WebServer server;

    bool connectToNetwork(const String& ssid, const String& pass, unsigned long timeoutMs);
    void startAP();
    void setupWebServer();

    void handleRootPage();
    void handleSaveConfig();
};
