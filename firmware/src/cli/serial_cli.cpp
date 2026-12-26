#include "serial_cli.h"
#include "../app_state.h"
#include "../config.h"
#include "../animation/expressions.h"
#include "../animation/themes.h"
#include "../modes/aura_ui.h"
#include "../net/net_manager.h"
#include "../net/ota_manager.h"
#include <WiFi.h>
#include <cstring>
#include <cstdlib>

static String rxLine;

static void copyCliStr(char* dst, size_t cap, const char* src) {
    if (!cap) return;
    if (!src) { dst[0] = '\0'; return; }
    strncpy(dst, src, cap - 1);
    dst[cap - 1] = '\0';
}

static void printHelp() {
    Serial.println("\n--- Smart Bunny CLI v" SMART_BUNNY_VERSION " (115200 baud) ---");
    Serial.println("  help                        Show commands");
    Serial.println("  status | stats              System, WiFi, weather, bond & Aura diagnostics");
    Serial.println("  <0..23> | face <0..23>      Show expression & pause auto cycle");
    Serial.println("  pet | boop | yawn | hug     Trigger interactive bunny reactions!");
    Serial.println("  mode <faces|clock|focus|aura|timer|stopwatch|breathe|theme>");
    Serial.println("  theme <0..12>               Switch color theme");
    Serial.println("  mirror <on|off>             Live Aura Studio room-color theme mirror");
    Serial.println("  touch <on|off|high|low|pin N>   Configure TTP223 #1 (Left/Top, GPIO 7)");
    Serial.println("  touch2 <on|off|high|low|pin N>  Configure TTP223 #2 (Right, GPIO 20/RX)");
    Serial.println("  wxfx <on|off>               Toggle ambient rain/snow/sun-mote particles");
    Serial.println("  breathe <box|478|coherent>  Select breathing protocol");
    Serial.println("  wifi <ssid> <password>      Save WiFi credentials & reconnect");
    Serial.println("  city <name>                 Set Open-Meteo city (zero API key!)");
    Serial.println("  latlon <lat> <lon> [label]  Set exact coordinates");
    Serial.println("  tz <posix_tz>               e.g. IST-5:30");
    Serial.println("  24h <on|off>                Toggle 24-hour clock");
    Serial.println("  owm <api_key> <city,cc>     Optional OpenWeatherMap (`owm off` disables)");
    Serial.println("  aura <host|on|off|pomo_on|pomo_off|power on|off|bri N|contrast N|desk on|off|list|status>");
    Serial.println("  scene <preset_id>           Push any of 21 Aura Studio scenes");
    Serial.println("  night <start> <end> <on|off>");
    Serial.println("  hydrate <on|off>            Toggle hydration/stretch nudge");
    Serial.println("  ota | ota pass <pw|off>     Inspect OTA status or set ArduinoOTA password");
    Serial.println("  otaweb                      Launch browser drag-and-drop /update Web OTA");
    Serial.println("  setup                       Reboot into SoftAP captive portal");
    Serial.println("  reset                       Factory reset NVS settings");
}

static void printAuraStatus() {
    AuraState a = AppState.snapshotAura();
    Serial.println("\n--- The Aura Studio Live Telemetry ---");
    Serial.printf("Sync: %s | Mirror: %s | AutoPomo: %s | Hub: %s\n",
                  AppState.cfg.auraEnabled ? "ON" : "OFF",
                  AppState.cfg.auraMirrorTheme ? "ON" : "OFF",
                  AppState.cfg.auraAutoPomodoro ? "ON" : "OFF",
                  AppState.cfg.auraHost);
    Serial.printf("Online: %s (%s) | IP: %s (cached: %s) | Master: %s (%u%%) | Contrast: %+d | Preset: '%s' | FPS: %u | RX: %lu\n",
                  a.online ? "YES" : "NO",
                  a.wsConnected ? "WS LIVE" : (a.online ? "HTTP" : "OFFLINE"),
                  a.hubIp[0] ? a.hubIp : "-",
                  AppState.cfg.auraLastIp[0] ? AppState.cfg.auraLastIp : "-",
                  a.masterOn ? "ON" : "OFF", a.masterBri,
                  static_cast<int>(a.contrastRatio), a.activePreset, a.hubFps,
                  static_cast<unsigned long>(a.rxUpdateCount));
    Serial.printf("Desk: %s %u%% effect='%s' spd=%u int=%u grad=%s\n",
                  a.deskPower ? "ON" : "OFF", a.deskBri, a.deskEffect,
                  a.deskSpeed, a.deskIntensity, a.hasGradient ? "YES" : "NO");
    Serial.printf("WiZ L: %s %u%% mode=%s %uK | WiZ R: %s %u%% mode=%s %uK\n",
                  a.wizLeft.power ? "ON" : "OFF", a.wizLeft.brightness, a.wizLeft.mode, a.wizLeft.kelvin,
                  a.wizRight.power ? "ON" : "OFF", a.wizRight.brightness, a.wizRight.mode, a.wizRight.kelvin);
}

static void printStatus() {
    WeatherState w = AppState.snapshotWeather();
    Serial.println("\n=== Smart Bunny Status ===");
    Serial.printf("Version: %s | Partition: %s | Heap: %lu free / %lu max block\n",
                  SMART_BUNNY_VERSION,
                  Ota.activePartitionLabel(),
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getMaxAllocHeap()));
    Serial.printf("OTA: %s (%s.local:3232, auth: %s)\n",
                  Ota.isActive() ? "READY" : "WAITING WIFI",
                  SMART_BUNNY_HOSTNAME,
                  AppState.cfg.otaPass[0] ? "password" : "open-LAN");
    Serial.printf("WiFi: %s | SSID: '%s' | IP: %s\n",
                  Net.isConnected() ? "CONNECTED" : "OFFLINE",
                  AppState.cfg.wifiSsid,
                  Net.isConnected() ? WiFi.localIP().toString().c_str() : "-");
    Serial.printf("Theme: %u (%s) | Mirror: %s | Expr: %u (%s) | Auto: %s | WxFX: %s\n",
                  AppState.cfg.themeIndex, getTheme(AppState.cfg.themeIndex).name,
                  AppState.cfg.auraMirrorTheme ? "ON" : "OFF",
                  AppState.cfg.exprIndex, exprName(static_cast<ExprId>(AppState.cfg.exprIndex)),
                  AppState.cfg.autoCycle ? "ON" : "OFF",
                  AppState.cfg.weatherFx ? "ON" : "OFF");
    Serial.printf("TZ: %s | 24h: %s | Night: %s (%02u:00-%02u:00)\n",
                  AppState.cfg.tzInfo, AppState.cfg.clock24h ? "ON" : "OFF",
                  AppState.cfg.nightEnabled ? "ON" : "OFF",
                  AppState.cfg.nightStartHour, AppState.cfg.nightEndHour);
    Serial.printf("Weather: %s | %.1f C %s (WMO %d, %s) | City: %s (%.3f, %.3f)\n",
                  w.valid ? w.source : "NONE",
                  w.tempC, w.label, w.wmoCode,
                  w.isDay ? "day" : "night",
                  AppState.cfg.cityName, AppState.cfg.weatherLat, AppState.cfg.weatherLon);
    Serial.printf("Focus Stats: Today=%u | Streak=%ud | Total=%lu | Pets=%lu | Happiness=%u%%\n",
                  AppState.cfg.todayFocusCount, AppState.cfg.streakDays,
                  static_cast<unsigned long>(AppState.cfg.totalFocusSessions),
                  static_cast<unsigned long>(AppState.cfg.totalPets),
                  AppState.cfg.happiness);
    Serial.printf("Touch1: %s (GPIO %u %s) | Touch2: %s (GPIO %u %s)\n",
                  AppState.cfg.touchEnabled ? "ON" : "OFF", AppState.cfg.touchPin,
                  AppState.cfg.touchActiveHigh ? "HIGH" : "LOW",
                  AppState.cfg.touch2Enabled ? "ON" : "OFF", AppState.cfg.touch2Pin,
                  AppState.cfg.touch2ActiveHigh ? "HIGH" : "LOW");
    printAuraStatus();
}

static void handleLine(String line, const CliCallbacks& cb) {
    line.trim();
    if (!line.length()) return;

    // Bare number shortcut: 0..23 jumps to expression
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
    } else if (cmd == "status" || cmd == "stats") {
        printStatus();
    } else if (cmd == "pet") {
        if (cb.triggerPet) cb.triggerPet();
    } else if (cmd == "boop") {
        if (cb.triggerBoop) cb.triggerBoop();
    } else if (cmd == "yawn") {
        if (cb.triggerYawn) cb.triggerYawn();
    } else if (cmd == "hug") {
        if (cb.triggerHug) cb.triggerHug();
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
        } else {
            Serial.printf("Theme index 0..%d\n", static_cast<int>(ThemeId::THEME_COUNT) - 1);
        }
    } else if (cmd == "mirror") {
        AppState.cfg.auraMirrorTheme = (arg == "on" || arg == "1" || arg == "true");
        AppState.saveAura();
        Serial.printf("[CLI] Aura Mirror Theme: %s\n", AppState.cfg.auraMirrorTheme ? "ON" : "OFF");
    } else if (cmd == "touch") {
        String low = arg; low.toLowerCase();
        if (low == "on") AppState.cfg.touchEnabled = true;
        else if (low == "off") AppState.cfg.touchEnabled = false;
        else if (low == "high") AppState.cfg.touchActiveHigh = true;
        else if (low == "low") AppState.cfg.touchActiveHigh = false;
        else if (low.startsWith("pin ")) {
            int p = low.substring(4).toInt();
            if (p >= 0 && p <= 255 && isSafeTouchPin(static_cast<uint8_t>(p))) {
                if (AppState.cfg.touch2Enabled && static_cast<uint8_t>(p) == AppState.cfg.touch2Pin) {
                    Serial.println("[CLI] Pin already used by Touch2!");
                    return;
                }
                AppState.cfg.touchPin = static_cast<uint8_t>(p);
                pinMode(AppState.cfg.touchPin, AppState.cfg.touchActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
            } else {
                Serial.println("[CLI] Unsafe/used GPIO! Safe ESP32-C3 SuperMini pins: 7 (Left/Top) or 20 (Right/RX).");
                return;
            }
        }
        AppState.saveTouch();
        if (AppState.cfg.touchEnabled) {
            pinMode(AppState.cfg.touchPin, AppState.cfg.touchActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
        }
        Serial.printf("[CLI] Touch1 sensor: %s (GPIO %u, %s)\n",
                      AppState.cfg.touchEnabled ? "ON" : "OFF",
                      AppState.cfg.touchPin,
                      AppState.cfg.touchActiveHigh ? "active-HIGH" : "active-LOW");
    } else if (cmd == "touch2") {
        String low = arg; low.toLowerCase();
        if (low == "on") AppState.cfg.touch2Enabled = true;
        else if (low == "off") AppState.cfg.touch2Enabled = false;
        else if (low == "high") AppState.cfg.touch2ActiveHigh = true;
        else if (low == "low") AppState.cfg.touch2ActiveHigh = false;
        else if (low.startsWith("pin ")) {
            int p = low.substring(4).toInt();
            if (p >= 0 && p <= 255 && isSafeTouchPin(static_cast<uint8_t>(p)) &&
                static_cast<uint8_t>(p) != AppState.cfg.touchPin) {
                AppState.cfg.touch2Pin = static_cast<uint8_t>(p);
            } else {
                Serial.println("[CLI] Unsafe/used GPIO! Safe distinct 2nd pin: 20 (RX) or 7.");
                return;
            }
        }
        AppState.saveTouch();
        if (AppState.cfg.touch2Enabled) {
            pinMode(AppState.cfg.touch2Pin, AppState.cfg.touch2ActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
        }
        Serial.printf("[CLI] Touch2 stereo sensor: %s (GPIO %u, %s)\n",
                      AppState.cfg.touch2Enabled ? "ON" : "OFF",
                      AppState.cfg.touch2Pin,
                      AppState.cfg.touch2ActiveHigh ? "active-HIGH" : "active-LOW");
    } else if (cmd == "wxfx") {
        AppState.cfg.weatherFx = (arg != "off" && arg != "0");
        AppState.saveNight();
        Serial.printf("[CLI] Weather ambient particles: %s\n", AppState.cfg.weatherFx ? "ON" : "OFF");
    } else if (cmd == "breathe") {
        arg.toLowerCase();
        if (arg == "478" || arg == "relax") AppState.cfg.breatheProto = static_cast<uint8_t>(BreatheProtocol::RELAX_478);
        else if (arg == "coherent" || arg == "55") AppState.cfg.breatheProto = static_cast<uint8_t>(BreatheProtocol::COHERENT_55);
        else AppState.cfg.breatheProto = static_cast<uint8_t>(BreatheProtocol::BOX_4444);
        AppState.saveUi();
        cb.setMode(AppMode::BREATHE);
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
            if (AppState.lock(50)) {
                copyCliStr(AppState.cfg.wifiSsid, sizeof(AppState.cfg.wifiSsid), ssid.c_str());
                copyCliStr(AppState.cfg.wifiPass, sizeof(AppState.cfg.wifiPass), pass.c_str());
                AppState.unlock();
            }
            AppState.saveWifi();
            Serial.printf("[CLI] Saved WiFi '%s'. Reconnecting...\n", ssid.c_str());
            if (Net.isStarted()) Net.reconnectNow();
            else Net.start();
        } else {
            Serial.println("Usage: wifi <ssid> <password> (for SSIDs with spaces, use 'setup' portal)");
        }
    } else if (cmd == "city" && arg.length() > 0) {
        if (AppState.lock(50)) {
            copyCliStr(AppState.cfg.cityName, sizeof(AppState.cfg.cityName), arg.c_str());
            if (strcasecmp(arg.c_str(), "Hyderabad") == 0) {
                AppState.cfg.weatherLat = 17.4102f;
                AppState.cfg.weatherLon = 78.3586f;
            } else {
                AppState.cfg.weatherLat = 0.0f;
                AppState.cfg.weatherLon = 0.0f;
            }
            AppState.unlock();
        }
        AppState.saveWeatherLoc();
        Net.requestWeatherRefresh();
        Serial.printf("[CLI] City set to '%s'. Refreshing weather...\n", arg.c_str());
    } else if (cmd == "latlon") {
        char lbl[32] = "";
        float lat = 0, lon = 0;
        int parsed = sscanf(arg.c_str(), "%f %f %31s", &lat, &lon, lbl);
        if (parsed >= 2 && lat >= -90.0f && lat <= 90.0f && lon >= -180.0f && lon <= 180.0f) {
            if (AppState.lock(50)) {
                AppState.cfg.weatherLat = lat;
                AppState.cfg.weatherLon = lon;
                if (parsed >= 3) copyCliStr(AppState.cfg.cityName, sizeof(AppState.cfg.cityName), lbl);
                AppState.unlock();
            }
            AppState.saveWeatherLoc();
            Net.requestWeatherRefresh();
            Serial.printf("[CLI] Coordinates set: %.4f, %.4f\n", lat, lon);
        } else {
            Serial.println("Usage: latlon <lat -90..90> <lon -180..180> [label]");
        }
    } else if (cmd == "tz" && arg.length() > 0) {
        if (AppState.lock(50)) {
            copyCliStr(AppState.cfg.tzInfo, sizeof(AppState.cfg.tzInfo), arg.c_str());
            AppState.unlock();
        }
        AppState.saveTz();
        Net.applyTimezone();
        Serial.printf("[CLI] Timezone set: %s\n", arg.c_str());
    } else if (cmd == "24h") {
        AppState.cfg.clock24h = (arg == "on" || arg == "1" || arg == "true");
        AppState.saveTz();
        Serial.printf("[CLI] 24h clock: %s\n", AppState.cfg.clock24h ? "ON" : "OFF");
    } else if (cmd == "owm") {
        if (arg == "off") {
            if (AppState.lock(50)) {
                AppState.cfg.owmKey[0] = '\0';
                AppState.cfg.owmCity[0] = '\0';
                AppState.unlock();
            }
            AppState.saveOwm();
            Net.requestWeatherRefresh();
            Serial.println("[CLI] Switched back to zero-key Open-Meteo.");
        } else {
            int s2 = arg.indexOf(' ');
            if (s2 > 0) {
                String k = arg.substring(0, s2);
                String c = arg.substring(s2 + 1);
                if (AppState.lock(50)) {
                    copyCliStr(AppState.cfg.owmKey, sizeof(AppState.cfg.owmKey), k.c_str());
                    copyCliStr(AppState.cfg.owmCity, sizeof(AppState.cfg.owmCity), c.c_str());
                    AppState.unlock();
                }
                AppState.saveOwm();
                Net.requestWeatherRefresh();
                Serial.println("[CLI] OpenWeatherMap configured.");
            }
        }
    } else if (cmd == "aura") {
        String low = arg;
        low.toLowerCase();
        if (low == "on") { AppState.cfg.auraEnabled = true; AppState.saveAura(); }
        else if (low == "off") { AppState.cfg.auraEnabled = false; AppState.saveAura(); }
        else if (low == "pomo_on") { AppState.cfg.auraAutoPomodoro = true; AppState.saveAura(); }
        else if (low == "pomo_off") { AppState.cfg.auraAutoPomodoro = false; AppState.saveAura(); }
        else if (low == "status") { printAuraStatus(); return; }
        else if (low == "list") {
            Serial.println("--- Aura Studio Scenes (21) ---");
            for (int i = 0; i < getNumAuraScenes(); i++) {
                const AuraScene& sc = getAuraScene(i);
                Serial.printf("  %2d: %-20s (%s)\n", i, sc.id, sc.label);
            }
            return;
        } else if (low.startsWith("power ")) {
            String v = low.substring(6); v.trim();
            AuraState a = AppState.snapshotAura();
            bool target = (v == "toggle") ? !a.masterOn : (v == "on" || v == "1");
            Net.requestAuraMasterPower(target);
            Serial.printf("[CLI] Queued Aura Master Power -> %s\n", target ? "ON" : "OFF");
            return;
        } else if (low.startsWith("desk ")) {
            String v = low.substring(5); v.trim();
            bool target = (v == "on" || v == "1");
            Net.requestAuraDeskPower(target);
            Serial.printf("[CLI] Queued Aura Desk Strip Power -> %s\n", target ? "ON" : "OFF");
            return;
        } else if (low.startsWith("bri ")) {
            int val = low.substring(4).toInt();
            if (val < 0) val = 0;
            if (val > 100) val = 100;
            Net.requestAuraBrightness(static_cast<uint8_t>(val));
            Serial.printf("[CLI] Queued Aura Brightness -> %d%%\n", val);
            return;
        } else if (low.startsWith("contrast ")) {
            int val = low.substring(9).toInt();
            if (val < -50) val = -50;
            if (val > 50) val = 50;
            Net.requestAuraContrast(static_cast<int8_t>(val));
            Serial.printf("[CLI] Queued Aura Contrast -> %+d\n", val);
            return;
        } else if (arg.length() > 0) {
            if (AppState.lock(50)) {
                copyCliStr(AppState.cfg.auraHost, sizeof(AppState.cfg.auraHost), arg.c_str());
                AppState.cfg.auraLastIp[0] = '\0';
                AppState.cfg.auraEnabled = true;
                AppState.unlock();
            }
            AppState.saveAura();
            Net.resetAuraEndpoint();
        }
        printAuraStatus();
    } else if (cmd == "scene") {
        int idx = findAuraSceneById(arg.c_str());
        if (idx >= 0) cb.pushAuraScene(idx);
        else Serial.println("Unknown scene. Type 'aura list' to see all 21 scenes.");
    } else if (cmd == "night") {
        int st = 23, en = 7;
        char onoff[8] = "on";
        if (sscanf(arg.c_str(), "%d %d %7s", &st, &en, onoff) >= 2) {
            AppState.cfg.nightStartHour = static_cast<uint8_t>(((st % 24) + 24) % 24);
            AppState.cfg.nightEndHour = static_cast<uint8_t>(((en % 24) + 24) % 24);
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
    } else if (cmd == "ota") {
        if (arg.startsWith("pass ")) {
            String pw = arg.substring(5); pw.trim();
            if (pw == "off" || pw == "none") AppState.cfg.otaPass[0] = '\0';
            else {
                strncpy(AppState.cfg.otaPass, pw.c_str(), sizeof(AppState.cfg.otaPass) - 1);
                AppState.cfg.otaPass[sizeof(AppState.cfg.otaPass) - 1] = '\0';
            }
            AppState.saveOta();
            Ota.stop();
            if (Net.isConnected()) Ota.begin();
            Serial.printf("[OTA] Auth updated -> %s\n", AppState.cfg.otaPass[0] ? "password" : "open-LAN");
        } else {
            Serial.printf("[OTA] Partition: %s | Status: %s | Host: %s.local:3232 | Auth: %s\n",
                          Ota.activePartitionLabel(),
                          Ota.isActive() ? "READY" : "WAITING WIFI",
                          SMART_BUNNY_HOSTNAME,
                          AppState.cfg.otaPass[0] ? "password" : "open-LAN");
        }
    } else if (cmd == "otaweb") {
        if (cb.enterWebOta) cb.enterWebOta();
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
