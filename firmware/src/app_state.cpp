#include "app_state.h"
#include <Preferences.h>
#include <cstring>
#include <ctime>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

AppStateStore AppState;

static void copyStr(char* dst, size_t cap, const char* src) {
    if (!cap) return;
    if (!src) { dst[0] = '\0'; return; }
    strncpy(dst, src, cap - 1);
    dst[cap - 1] = '\0';
}

void AppStateStore::applyCompileDefaults() {
    copyStr(cfg.wifiSsid, sizeof(cfg.wifiSsid), DEFAULT_WIFI_SSID);
    copyStr(cfg.wifiPass, sizeof(cfg.wifiPass), DEFAULT_WIFI_PASS);
    copyStr(cfg.tzInfo, sizeof(cfg.tzInfo), DEFAULT_TZ_INFO);
    cfg.clock24h = DEFAULT_CLOCK_24H;
    copyStr(cfg.cityName, sizeof(cfg.cityName), DEFAULT_CITY_NAME);
    cfg.weatherLat = DEFAULT_WEATHER_LAT;
    cfg.weatherLon = DEFAULT_WEATHER_LON;
    copyStr(cfg.owmKey, sizeof(cfg.owmKey), DEFAULT_OWM_API_KEY);
    copyStr(cfg.owmCity, sizeof(cfg.owmCity), DEFAULT_OWM_CITY);
    copyStr(cfg.auraHost, sizeof(cfg.auraHost), DEFAULT_AURA_HOST);
    cfg.auraEnabled = DEFAULT_AURA_ENABLED;
    copyStr(cfg.otaPass, sizeof(cfg.otaPass), DEFAULT_OTA_PASSWORD);
}

void AppStateStore::load() {
    if (!_mutex) _mutex = xSemaphoreCreateMutex();
    applyCompileDefaults();

    Preferences p;
    if (!p.begin("sbunny", true)) return;

    String s;
    if (p.isKey("ssid")) { s = p.getString("ssid", ""); copyStr(cfg.wifiSsid, sizeof(cfg.wifiSsid), s.c_str()); }
    if (p.isKey("pass")) { s = p.getString("pass", ""); copyStr(cfg.wifiPass, sizeof(cfg.wifiPass), s.c_str()); }
    if (p.isKey("tz"))   { s = p.getString("tz", DEFAULT_TZ_INFO); copyStr(cfg.tzInfo, sizeof(cfg.tzInfo), s.c_str()); }
    cfg.clock24h = p.getBool("c24h", cfg.clock24h);

    if (p.isKey("city")) { s = p.getString("city", DEFAULT_CITY_NAME); copyStr(cfg.cityName, sizeof(cfg.cityName), s.c_str()); }
    cfg.weatherLat = p.getFloat("wlat", cfg.weatherLat);
    cfg.weatherLon = p.getFloat("wlon", cfg.weatherLon);
    if (p.isKey("owmk")) { s = p.getString("owmk", ""); copyStr(cfg.owmKey, sizeof(cfg.owmKey), s.c_str()); }
    if (p.isKey("owmc")) { s = p.getString("owmc", ""); copyStr(cfg.owmCity, sizeof(cfg.owmCity), s.c_str()); }

    cfg.auraEnabled = p.getBool("auraEn", cfg.auraEnabled);
    cfg.auraAutoPomodoro = p.getBool("auraPomo", cfg.auraAutoPomodoro);
    cfg.auraMirrorTheme = p.getBool("auraMir", cfg.auraMirrorTheme);
    if (p.isKey("auraH")) { s = p.getString("auraH", DEFAULT_AURA_HOST); copyStr(cfg.auraHost, sizeof(cfg.auraHost), s.c_str()); }
    if (p.isKey("auraIp")) { s = p.getString("auraIp", ""); copyStr(cfg.auraLastIp, sizeof(cfg.auraLastIp), s.c_str()); }
    if (p.isKey("otaP"))   { s = p.getString("otaP", "");   copyStr(cfg.otaPass, sizeof(cfg.otaPass), s.c_str()); }

    cfg.touchEnabled = p.getBool("tchEn", DEFAULT_TOUCH_ENABLED);
    cfg.touchPin = p.getUChar("tchPin", DEFAULT_TOUCH_PIN);
    cfg.touchActiveHigh = p.getBool("tchHi", DEFAULT_TOUCH_ACTIVE_HIGH);
    cfg.touch2Enabled = p.getBool("tch2En", DEFAULT_TOUCH2_ENABLED);
    cfg.touch2Pin = p.getUChar("tch2Pin", DEFAULT_TOUCH2_PIN);
    cfg.touch2ActiveHigh = p.getBool("tch2Hi", DEFAULT_TOUCH2_ACTIVE_HIGH);

    cfg.themeIndex = p.getUChar("theme", 0) % static_cast<uint8_t>(ThemeId::THEME_COUNT);
    cfg.exprIndex  = p.getUChar("expr", 0) % static_cast<uint8_t>(ExprId::EXPR_COUNT);
    cfg.autoCycle  = p.getBool("auto", true);
    cfg.clockView  = p.getUChar("cview", 0) % static_cast<uint8_t>(ClockView::VIEW_COUNT);
    cfg.timerOptIdx = p.getUChar("tsel", 1) % NUM_TIMER_OPTIONS;
    cfg.pomoPreset = p.getUChar("ppre", 0) & 1;
    cfg.breatheProto = p.getUChar("bprot", 0) % static_cast<uint8_t>(BreatheProtocol::PROTO_COUNT);

    cfg.nightEnabled   = p.getBool("nEn", true);
    cfg.nightStartHour = p.getUChar("nStart", 23) % 24;
    cfg.nightEndHour   = p.getUChar("nEnd", 7) % 24;
    cfg.hydrateEnabled = p.getBool("hydEn", true);
    cfg.weatherFx      = p.getBool("wxFx", true);

    cfg.lastFocusDateKey   = p.getUInt("fDate", 0);
    cfg.todayFocusCount    = p.getUShort("fToday", 0);
    cfg.streakDays         = p.getUShort("fStrk", 0);
    cfg.totalFocusSessions = p.getUInt("fTot", 0);
    cfg.totalPets          = p.getUInt("pets", 0);
    cfg.happiness          = p.getUChar("happy", 75);
    if (cfg.happiness > 100) cfg.happiness = 100;
    p.end();
}

void AppStateStore::saveWifi() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putString("ssid", cfg.wifiSsid);
    p.putString("pass", cfg.wifiPass);
    p.end();
}

void AppStateStore::saveWeatherLoc() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putString("city", cfg.cityName);
    p.putFloat("wlat", cfg.weatherLat);
    p.putFloat("wlon", cfg.weatherLon);
    p.end();
}

void AppStateStore::saveOwm() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putString("owmk", cfg.owmKey);
    p.putString("owmc", cfg.owmCity);
    p.end();
}

void AppStateStore::saveTz() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putString("tz", cfg.tzInfo);
    p.putBool("c24h", cfg.clock24h);
    p.end();
}

void AppStateStore::saveAura() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putBool("auraEn", cfg.auraEnabled);
    p.putBool("auraPomo", cfg.auraAutoPomodoro);
    p.putBool("auraMir", cfg.auraMirrorTheme);
    p.putString("auraH", cfg.auraHost);
    p.putString("auraIp", cfg.auraLastIp);
    p.end();
}

void AppStateStore::saveOta() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putString("otaP", cfg.otaPass);
    p.end();
}

void AppStateStore::saveTouch() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putBool("tchEn", cfg.touchEnabled);
    p.putUChar("tchPin", cfg.touchPin);
    p.putBool("tchHi", cfg.touchActiveHigh);
    p.putBool("tch2En", cfg.touch2Enabled);
    p.putUChar("tch2Pin", cfg.touch2Pin);
    p.putBool("tch2Hi", cfg.touch2ActiveHigh);
    p.end();
}

void AppStateStore::saveUi() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putUChar("theme", cfg.themeIndex);
    p.putUChar("expr", cfg.exprIndex);
    p.putBool("auto", cfg.autoCycle);
    p.putUChar("cview", cfg.clockView);
    p.putUChar("tsel", cfg.timerOptIdx);
    p.putUChar("ppre", cfg.pomoPreset);
    p.putUChar("bprot", cfg.breatheProto);
    p.end();
}

void AppStateStore::saveNight() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putBool("nEn", cfg.nightEnabled);
    p.putUChar("nStart", cfg.nightStartHour);
    p.putUChar("nEnd", cfg.nightEndHour);
    p.putBool("hydEn", cfg.hydrateEnabled);
    p.putBool("wxFx", cfg.weatherFx);
    p.end();
}

void AppStateStore::saveStats() {
    Preferences p;
    if (!p.begin("sbunny", false)) return;
    p.putUInt("fDate", cfg.lastFocusDateKey);
    p.putUShort("fToday", cfg.todayFocusCount);
    p.putUShort("fStrk", cfg.streakDays);
    p.putUInt("fTot", cfg.totalFocusSessions);
    p.putUInt("pets", cfg.totalPets);
    p.putUChar("happy", cfg.happiness);
    p.end();
}

void AppStateStore::factoryResetConfig() {
    Preferences p;
    if (p.begin("sbunny", false)) {
        p.clear();
        p.end();
    }
    applyCompileDefaults();
}

bool AppStateStore::lock(uint32_t timeoutMs) {
    if (!_mutex) return true;
    return xSemaphoreTake(_mutex, pdMS_TO_TICKS(timeoutMs)) == pdTRUE;
}

void AppStateStore::unlock() {
    if (_mutex) xSemaphoreGive(_mutex);
}

WeatherState AppStateStore::snapshotWeather() {
    WeatherState out;
    if (lock(5)) {
        out = weather;
        unlock();
    }
    return out;
}

AuraState AppStateStore::snapshotAura() {
    AuraState out;
    if (lock(5)) {
        out = aura;
        unlock();
    }
    return out;
}

bool AppStateStore::isNightNow(const struct tm* localTime, bool timeValid) const {
    if (!cfg.nightEnabled || !timeValid || !localTime) return false;
    return isHourInWindow(localTime->tm_hour, cfg.nightStartHour, cfg.nightEndHour);
}

uint32_t AppStateStore::dateKeyFromTm(const struct tm* localTime, bool timeValid) const {
    if (!timeValid || !localTime) return 0;
    return static_cast<uint32_t>(
        (localTime->tm_year + 1900) * 10000 +
        (localTime->tm_mon + 1) * 100 +
        localTime->tm_mday
    );
}
