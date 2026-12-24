#include "serial_cli.h"
#include "../app_state.h"
#include "../config.h"
#include "../animation/expressions.h"
#include "../animation/themes.h"
#include "../modes/aura_ui.h"
#include "../net/net_manager.h"
#include <WiFi.h>
#include <cstring>
#include <cstdlib>

static String rxLine;

static void printHelp() {
    Serial.println("\n--- Smart Bunny CLI (115200 baud) ---");
    Serial.println("  help                        Show commands");
    Serial.println("  status                      System, WiFi, weather & Aura diagnostics");
    Serial.println("  <0..18> | face <0..18>      Show expression & pause auto cycle");
    Serial.println("  mode <faces|clock|focus|aura|timer|stopwatch|breathe|theme>");
    Serial.println("  theme <0..7>                Switch color theme");
    Serial.println("  wifi <ssid> <password>      Save WiFi credentials & reconnect");
    Serial.println("  city <name>                 Set Open-Meteo city (zero API key!)");
    Serial.println("  latlon <lat> <lon> [label]  Set exact coordinates");
    Serial.println("  tz <posix_tz>               e.g. IST-5:30");
    Serial.println("  24h <on|off>                Toggle 24-hour clock");
    Serial.println("  owm <api_key> <city,cc>     Optional OpenWeatherMap (`owm off` disables)");
    Serial.println("  aura <host|on|off|pomo_on|pomo_off>");
    Serial.println("  scene <preset_id>           Push Aura Studio scene (e.g. deep-focus, off)");
    Serial.println("  night <start> <end> <on|off>");
    Serial.println("  hydrate <on|off>            Toggle hydration/stretch nudge");
    Serial.println("  setup                       Reboot into SoftAP captive portal");
    Serial.println("  reset                       Factory reset NVS settings");
}

static void printStatus() {
    Serial.println("\n=== Smart Bunny Status ===");
    Serial.printf("Version: %s | Heap: %lu free / %lu max block\n",
                  SMART_BUNNY_VERSION,
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getMaxAllocHeap()));
    Serial.printf("WiFi: %s | SSID: '%s' | IP: %s\n",
                  Net.isConnected() ? "CONNECTED" : "OFFLINE",
                  AppState.cfg.wifiSsid,
                  Net.isConnected() ? WiFi.localIP().toString().c_str() : "-");
    Serial.printf("Theme: %u (%s) | Expr: %u (%s) | Auto: %s\n",
                  AppState.cfg.themeIndex, getTheme(AppState.cfg.themeIndex).name,
                  AppState.cfg.exprIndex, exprName(static_cast<ExprId>(AppState.cfg.exprIndex)),
                  AppState.cfg.autoCycle ? "ON" : "OFF");
    Serial.printf("TZ: %s | 24h: %s | Night: %s (%02u:00-%02u:00)\n",
                  AppState.cfg.tzInfo, AppState.cfg.clock24h ? "ON" : "OFF",
                  AppState.cfg.nightEnabled ? "ON" : "OFF",
                  AppState.cfg.nightStartHour, AppState.cfg.nightEndHour);
    Serial.printf("Weather: %s | %.1f C (WMO %d, %s) | City: %s (%.3f, %.3f)\n",
                  AppState.weather.valid ? AppState.weather.source : "NONE",
                  AppState.weather.tempC, AppState.weather.wmoCode,
                  AppState.weather.isDay ? "day" : "night",
                  AppState.cfg.cityName, AppState.cfg.weatherLat, AppState.cfg.weatherLon);
    Serial.printf("Aura Studio: %s | Hub: %s | Online: %s | Scene: '%s'\n",
                  AppState.cfg.auraEnabled ? "ON" : "OFF",
                  AppState.cfg.auraHost,
                  AppState.aura.online ? "YES" : "NO",
                  AppState.aura.activePreset);
    Serial.printf("Focus Stats: Today=%u | Streak=%ud | Total=%lu\n",
                  AppState.cfg.todayFocusCount, AppState.cfg.streakDays,
                  static_cast<unsigned long>(AppState.cfg.totalFocusSessions));
}

static void handleLine(String line, const CliCallbacks& cb) {
    line.trim();
    if (!line.length()) return;

    // Bare number shortcut: 0..18 jumps to expression (ESCLabs compatible!)
    bool allDigits = true;
    for (size_t i = 0; i < line.length(); i++) {
        if (line[i] < '0' || line[i] > '9') { allDigits = false; break; }
    }
    if (allDigits) {
        int n = line.toInt();
        if (n >= 0 && n < static_cast<int>(ExprId::EXPR_COUNT)) {
            AppState.cfg.autoCycle = false;
            cb.setExpr(n, true);
            cb.setMode(AppMode::FACES);
            return;
        }
    }

    int sp = line.indexOf(' ');
    String cmd = (sp < 0) ? line : line.substring(0, sp);
    String arg = (sp < 0) ? "" : line.substring(sp + 1);
    cmd.toLowerCase();
    arg.trim();

    if (cmd == "help") {
        printHelp();
    } else if (cmd == "status") {
        printStatus();
    } else if (cmd == "face") {
        int n = arg.toInt();
        if (n >= 0 && n < static_cast<int>(ExprId::EXPR_COUNT)) {
            AppState.cfg.autoCycle = false;
            cb.setExpr(n, true);
            cb.setMode(AppMode::FACES);
        }
    } else if (cmd == "theme") {
        int n = arg.toInt();
        if (n >= 0 && n < static_cast<int>(ThemeId::THEME_COUNT)) {
            cb.setTheme(n, true);
        }
    } else if (cmd == "mode") {
        arg.toLowerCase();
        if (arg == "faces") cb.setMode(AppMode::FACES);
        else if (arg == "clock") cb.setMode(AppMode::CLOCK);
        else if (arg == "focus" || arg == "pomo") cb.setMode(AppMode::FOCUS);
        else if (arg == "aura") cb.setMode(AppMode::AURA);
        else if (arg == "timer") cb.setMode(AppMode::TIMER_SET);
        else if (arg == "stopwatch" || arg == "sw") cb.setMode(AppMode::STOPWATCH);
        else if (arg == "breathe") cb.setMode(AppMode::BREATHE);
        else if (arg == "theme") cb.setMode(AppMode::THEME);
    } else if (cmd == "wifi") {
        int s2 = arg.indexOf(' ');
        if (s2 > 0) {
            String ssid = arg.substring(0, s2);
            String pass = arg.substring(s2 + 1);
            strncpy(AppState.cfg.wifiSsid, ssid.c_str(), sizeof(AppState.cfg.wifiSsid) - 1);
            strncpy(AppState.cfg.wifiPass, pass.c_str(), sizeof(AppState.cfg.wifiPass) - 1);
            AppState.saveWifi();
            Serial.printf("[CLI] Saved WiFi '%s'. Reconnecting...\n", ssid.c_str());
            if (Net.isStarted()) Net.reconnectNow();
            else Net.start();
        } else {
            Serial.println("Usage: wifi <ssid> <password>");
        }
    } else if (cmd == "city" && arg.length() > 0) {
        if (AppState.lock(50)) {
            strncpy(AppState.cfg.cityName, arg.c_str(), sizeof(AppState.cfg.cityName) - 1);
            AppState.cfg.weatherLat = 0.0f;
            AppState.cfg.weatherLon = 0.0f;
            AppState.saveWeatherLoc();
            AppState.unlock();
        }
        Net.requestWeatherRefresh();
        Serial.printf("[CLI] City set to '%s'. Refreshing weather...\n", arg.c_str());
    } else if (cmd == "latlon") {
        char lbl[32] = "";
        float lat = 0, lon = 0;
        int parsed = sscanf(arg.c_str(), "%f %f %31s", &lat, &lon, lbl);
        if (parsed >= 2) {
            if (AppState.lock(50)) {
                AppState.cfg.weatherLat = lat;
                AppState.cfg.weatherLon = lon;
                if (parsed >= 3) strncpy(AppState.cfg.cityName, lbl, sizeof(AppState.cfg.cityName) - 1);
                AppState.saveWeatherLoc();
                AppState.unlock();
            }
            Net.requestWeatherRefresh();
            Serial.printf("[CLI] Coordinates set: %.4f, %.4f\n", lat, lon);
        }
    } else if (cmd == "tz" && arg.length() > 0) {
        strncpy(AppState.cfg.tzInfo, arg.c_str(), sizeof(AppState.cfg.tzInfo) - 1);
        AppState.saveTz();
        Net.applyTimezone();
        Serial.printf("[CLI] Timezone set: %s\n", arg.c_str());
    } else if (cmd == "24h") {
        AppState.cfg.clock24h = (arg == "on" || arg == "1" || arg == "true");
        AppState.saveTz();
        Serial.printf("[CLI] 24h clock: %s\n", AppState.cfg.clock24h ? "ON" : "OFF");
    } else if (cmd == "owm") {
        if (arg == "off") {
            AppState.cfg.owmKey[0] = '\0';
            AppState.cfg.owmCity[0] = '\0';
            AppState.saveOwm();
            Net.requestWeatherRefresh();
            Serial.println("[CLI] Switched back to zero-key Open-Meteo.");
        } else {
            int s2 = arg.indexOf(' ');
            if (s2 > 0) {
                String k = arg.substring(0, s2);
                String c = arg.substring(s2 + 1);
                strncpy(AppState.cfg.owmKey, k.c_str(), sizeof(AppState.cfg.owmKey) - 1);
                strncpy(AppState.cfg.owmCity, c.c_str(), sizeof(AppState.cfg.owmCity) - 1);
                AppState.saveOwm();
                Net.requestWeatherRefresh();
                Serial.println("[CLI] OpenWeatherMap configured.");
            }
        }
    } else if (cmd == "aura") {
        if (arg == "on") AppState.cfg.auraEnabled = true;
        else if (arg == "off") AppState.cfg.auraEnabled = false;
        else if (arg == "pomo_on") AppState.cfg.auraAutoPomodoro = true;
        else if (arg == "pomo_off") AppState.cfg.auraAutoPomodoro = false;
        else if (arg.length() > 0) {
            strncpy(AppState.cfg.auraHost, arg.c_str(), sizeof(AppState.cfg.auraHost) - 1);
            AppState.cfg.auraEnabled = true;
        }
        AppState.saveAura();
        Serial.printf("[CLI] Aura: %s (host='%s', autoPomo=%s)\n",
                      AppState.cfg.auraEnabled ? "ON" : "OFF",
                      AppState.cfg.auraHost,
                      AppState.cfg.auraAutoPomodoro ? "ON" : "OFF");
    } else if (cmd == "scene") {
        int idx = findAuraSceneById(arg.c_str());
        if (idx >= 0) cb.pushAuraScene(idx);
        else Serial.println("Unknown scene. Try: deep-focus, warm-minimal, cyberpunk, aurora, sunset, cinema, zen-sanctuary, ocean-abyss, off");
    } else if (cmd == "night") {
        int st = 23, en = 7;
        char onoff[8] = "on";
        if (sscanf(arg.c_str(), "%d %d %7s", &st, &en, onoff) >= 2) {
            AppState.cfg.nightStartHour = static_cast<uint8_t>(st % 24);
            AppState.cfg.nightEndHour = static_cast<uint8_t>(en % 24);
            AppState.cfg.nightEnabled = (strcasecmp(onoff, "off") != 0);
            AppState.saveNight();
            Serial.printf("[CLI] Night mode: %s (%02u:00-%02u:00)\n",
                          AppState.cfg.nightEnabled ? "ON" : "OFF",
                          AppState.cfg.nightStartHour, AppState.cfg.nightEndHour);
        }
    } else if (cmd == "hydrate") {
        AppState.cfg.hydrateEnabled = (arg != "off" && arg != "0");
        AppState.saveNight();
        Serial.printf("[CLI] Hydration nudge: %s\n", AppState.cfg.hydrateEnabled ? "ON" : "OFF");
    } else if (cmd == "setup") {
        cb.enterSetupPortal();
    } else if (cmd == "reset") {
        AppState.factoryResetConfig();
        Serial.println("[CLI] Config cleared. Rebooting...");
        delay(300);
        ESP.restart();
    } else {
        Serial.printf("[CLI] Unknown command '%s'. Type 'help'.\n", cmd.c_str());
    }
}

void pollSerialCli(const CliCallbacks& cb, AppMode currentMode) {
    (void)currentMode;
    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c == '\r') continue;
        if (c == '\n') {
            handleLine(rxLine, cb);
            rxLine = "";
        } else if (rxLine.length() < 160) {
            rxLine += c;
        }
    }
}
