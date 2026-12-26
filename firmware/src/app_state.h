#pragma once

#include <Arduino.h>
#include "types.h"
#include "config.h"

// Shared runtime configuration & persistent telemetry (stored in NVS "sbunny")
struct AppConfig {
    char wifiSsid[64] = "";
    char wifiPass[64] = "";
    char tzInfo[48] = "IST-5:30";
    bool clock24h = false;

    char cityName[48] = "Hyderabad";
    float weatherLat = 17.4102f;
    float weatherLon = 78.3586f;
    char owmKey[48] = "";
    char owmCity[48] = "";

    bool auraEnabled = true;
    char auraHost[64] = "aura-hub.local";
    char auraLastIp[20] = "";       // Auto-cached hub IP for instant mDNS-free reconnect
    bool auraAutoPomodoro = true;   // Auto-push Deep Focus / Rest Break scenes to Aura Studio
    bool auraMirrorTheme = false;   // Dynamically tint dark themes with live room desk/bulb glow

    // Optional ArduinoOTA password (empty = open LAN on smart-bunny.local:3232)
    char otaPass[32] = "";

    // Optional behind-case capacitive touch sensors (1x or 2x TTP223 modules)
    bool touchEnabled = DEFAULT_TOUCH_ENABLED;
    uint8_t touchPin = DEFAULT_TOUCH_PIN;
    bool touchActiveHigh = DEFAULT_TOUCH_ACTIVE_HIGH;
    bool touch2Enabled = DEFAULT_TOUCH2_ENABLED;
    uint8_t touch2Pin = DEFAULT_TOUCH2_PIN;
    bool touch2ActiveHigh = DEFAULT_TOUCH2_ACTIVE_HIGH;

    uint8_t themeIndex = 0;         // ThemeId::OBSIDIAN
    uint8_t exprIndex = 0;
    bool autoCycle = true;
    uint8_t clockView = 0;          // ClockView::DIGITAL_FACE
    uint8_t timerOptIdx = 1;        // Default 3 min
    uint8_t pomoPreset = 0;         // 0 = 25/5, 1 = 50/10
    uint8_t breatheProto = 0;       // BreatheProtocol::BOX_4444

    bool nightEnabled = true;
    uint8_t nightStartHour = 23;
    uint8_t nightEndHour = 7;

    bool hydrateEnabled = true;
    bool weatherFx = true;          // Ambient rain/snow/firefly/sun-mote particles
    uint32_t idleSleepMs = IDLE_SLEEP_MS;

    // Daily focus stats
    uint32_t lastFocusDateKey = 0;  // YYYYMMDD
    uint16_t todayFocusCount = 0;
    uint16_t streakDays = 0;
    uint32_t totalFocusSessions = 0;

    // Companion affection / bond telemetry
    uint32_t totalPets = 0;
    uint8_t happiness = 75;         // 0..100 gentle mood vitality
};

struct WeatherState {
    bool valid = false;
    float tempC = 0.0f;
    int wmoCode = 0;
    bool isDay = true;
    char source[8] = "";   // "OM" or "OWM"
    char label[16] = "";
    uint32_t updatedAtMs = 0;
};

struct AuraBulbSnapshot {
    bool power = true;
    uint8_t brightness = 75;
    char mode[8] = "cct";       // "rgb" or "cct"
    uint16_t color565 = rgb565(255, 196, 128);
    uint16_t kelvin = 2700;
};

struct AuraState {
    bool online = false;
    bool wsConnected = false;       // True when persistent two-way /ws stream is live!
    bool masterOn = true;
    uint8_t masterBri = 80;
    int8_t contrastRatio = 0;
    bool syncCorners = true;
    char activePreset[28] = "";
    char hubIp[20] = "";
    uint32_t rxUpdateCount = 0;

    // Live Desk WS2812B Strip
    bool deskPower = true;
    uint8_t deskBri = 85;
    char deskEffect[24] = "solid";
    uint8_t deskSpeed = 50;
    uint8_t deskIntensity = 50;
    uint16_t deskColor565 = rgb565(0, 242, 254);
    bool hasDeskColor = false;
    bool hasGradient = false;
    uint16_t gradientStops[4] = {0, 0, 0, 0};

    // Live Independent Corner Philips WiZ Bulbs
    AuraBulbSnapshot wizLeft;
    AuraBulbSnapshot wizRight;

    // Hub Telemetry
    uint8_t hubFps = 0;
    uint32_t hubUptimeSec = 0;
    uint32_t lastSyncMs = 0;

    // Pending outbound control command (latest-wins coalescing per type)
    int pendingSceneIdx = -1;
    bool pendingPower = false;
    bool pendingPowerVal = true;
    bool pendingBri = false;
    uint8_t pendingBriVal = 80;
    bool pendingContrast = false;
    int8_t pendingContrastVal = 0;
    bool pendingDeskPower = false;
    bool pendingDeskPowerVal = true;
};

class AppStateStore {
public:
    AppConfig cfg;
    WeatherState weather;
    AuraState aura;

    void load();
    void saveWifi();
    void saveWeatherLoc();
    void saveOwm();
    void saveTz();
    void saveAura();
    void saveOta();
    void saveTouch();
    void saveUi();
    void saveNight();
    void saveStats();
    void factoryResetConfig();

    // Mutex helpers for cross-task safety (UI loop vs Net task)
    bool lock(uint32_t timeoutMs = 50);
    void unlock();

    // Fast atomic stack snapshots for tear-free UI rendering
    WeatherState snapshotWeather();
    AuraState snapshotAura();

    bool isNightNow(const struct tm* localTime, bool timeValid) const;
    uint32_t dateKeyFromTm(const struct tm* localTime, bool timeValid) const;

private:
    void applyCompileDefaults();
    SemaphoreHandle_t _mutex = nullptr;
};

extern AppStateStore AppState;
