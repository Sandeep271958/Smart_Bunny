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

    char cityName[48] = "Chennai";
    float weatherLat = 0.0f;
    float weatherLon = 0.0f;
    char owmKey[48] = "";
    char owmCity[48] = "";

    bool auraEnabled = true;
    char auraHost[64] = "aura-hub.local";
    bool auraAutoPomodoro = true;   // Auto-push Deep Focus / Rest Break scenes to Aura Studio

    uint8_t themeIndex = 0;         // ThemeId::OBSIDIAN
    uint8_t exprIndex = 0;
    bool autoCycle = true;
    uint8_t clockView = 0;          // ClockView::DIGITAL
    uint8_t timerOptIdx = 1;        // Default 3 min
    uint8_t pomoPreset = 0;         // 0 = 25/5, 1 = 50/10

    bool nightEnabled = true;
    uint8_t nightStartHour = 23;
    uint8_t nightEndHour = 7;

    bool hydrateEnabled = true;
    uint32_t idleSleepMs = IDLE_SLEEP_MS;

    // Daily focus stats
    uint32_t lastFocusDateKey = 0;  // YYYYMMDD
    uint16_t todayFocusCount = 0;
    uint16_t streakDays = 0;
    uint32_t totalFocusSessions = 0;
};

struct WeatherState {
    bool valid = false;
    float tempC = 0.0f;
    int wmoCode = 0;       // Open-Meteo WMO code (0=clear, 1-3=clouds, 45/48=fog, 51-67/80-82=rain, 71-77=snow, 95+=storm)
    bool isDay = true;
    char source[8] = "";   // "OM" or "OWM"
    char label[24] = "";
    uint32_t updatedAtMs = 0;
};

struct AuraState {
    bool online = false;
    bool masterOn = true;
    uint8_t masterBri = 0;
    char activePreset[32] = "";
    uint16_t deskColor565 = rgb565(0, 242, 254);
    bool hasDeskColor = false;
    uint32_t lastSyncMs = 0;
    int pendingSceneIdx = -1;     // -1 = none, >=0 = scene index to push
    bool pendingPowerOnly = false;
    bool pendingPowerState = true;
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
    void saveUi();
    void saveNight();
    void saveStats();
    void factoryResetConfig();

    // Mutex helpers for cross-task safety (UI loop vs Net task)
    bool lock(uint32_t timeoutMs = 50);
    void unlock();

    bool isNightNow(const struct tm* localTime, bool timeValid) const;
    uint32_t dateKeyFromTm(const struct tm* localTime, bool timeValid) const;

private:
    void applyCompileDefaults();
    SemaphoreHandle_t _mutex = nullptr;
};

extern AppStateStore AppState;
