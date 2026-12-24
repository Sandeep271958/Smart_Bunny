#include "net_manager.h"
#include "../app_state.h"
#include "../config.h"
#include "../modes/aura_ui.h"
#include "../animation/themes.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <time.h>
#include <cstdio>
#include <cstring>

NetManager Net;

static String urlEncode(const char* s) {
    String out;
    if (!s) return out;
    for (const char* p = s; *p; p++) {
        char c = *p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == ',') {
            out += c;
        } else if (c == ' ') {
            out += "%20";
        } else {
            char buf[4];
            snprintf(buf, sizeof(buf), "%%%02X", static_cast<unsigned char>(c));
            out += buf;
        }
    }
    return out;
}

static void netTaskEntry(void* param) {
    static_cast<NetManager*>(param)->taskLoop();
}

void NetManager::applyTimezone() {
    configTzTime(AppState.cfg.tzInfo, "pool.ntp.org", "time.google.com");
}

void NetManager::start() {
    if (_started) return;
    _started = true;

    if (!AppState.cfg.wifiSsid[0]) {
        Serial.println("[NET] No WiFi SSID configured. Clock/weather/Aura offline.");
        return;
    }

    Serial.printf("[NET] Starting WiFi STA -> '%s' (free heap %lu)\n",
                  AppState.cfg.wifiSsid, static_cast<unsigned long>(ESP.getFreeHeap()));
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(SMART_BUNNY_HOSTNAME);
    WiFi.begin(AppState.cfg.wifiSsid, AppState.cfg.wifiPass);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);  // Helps ESP32-C3 SuperMini small antenna associate reliably
    WiFi.setAutoReconnect(true);
    applyTimezone();

    xTaskCreate(netTaskEntry, "sb_net", 6144, this, 1, nullptr);
}

bool NetManager::isConnected() const {
    return _started && WiFi.status() == WL_CONNECTED;
}

void NetManager::requestAuraScene(int sceneIdx) {
    if (AppState.lock(40)) {
        AppState.aura.pendingSceneIdx = sceneIdx;
        AppState.unlock();
    }
}

void NetManager::requestWeatherRefresh() {
    _forceWeather = true;
}

void NetManager::reconnectNow() {
    _forceReconnect = true;
}

void NetManager::stopWifiAndRestart() {
    WiFi.disconnect(true);
    delay(200);
    ESP.restart();
}

bool NetManager::geocodeCity(const char* cityName, float& latOut, float& lonOut, char* resolvedName, size_t nameCap) {
    if (!cityName || !cityName[0]) return false;
    HTTPClient http;
    String url = String("http://geocoding-api.open-meteo.com/v1/search?name=") +
                 urlEncode(cityName) + "&count=1&language=en&format=json";
    http.setTimeout(5000);
    if (!http.begin(url)) return false;

    int code = http.GET();
    bool ok = false;
    if (code == 200) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, http.getStream());
        if (!err && doc["results"].is<JsonArray>() && doc["results"].size() > 0) {
            JsonObject r = doc["results"][0];
            latOut = r["latitude"] | 0.0f;
            lonOut = r["longitude"] | 0.0f;
            const char* nm = r["name"] | cityName;
            if (resolvedName && nameCap > 0) {
                strncpy(resolvedName, nm, nameCap - 1);
                resolvedName[nameCap - 1] = '\0';
            }
            ok = true;
            Serial.printf("[WX] Geocoded '%s' -> %.3f, %.3f\n", nm, latOut, lonOut);
        }
    } else {
        Serial.printf("[WX] Geocode HTTP %d\n", code);
    }
    http.end();
    return ok;
}

bool NetManager::fetchWeatherOpenMeteo() {
    char cityCopy[48];
    float lat = 0.0f, lon = 0.0f;
    if (AppState.lock(50)) {
        strncpy(cityCopy, AppState.cfg.cityName, sizeof(cityCopy) - 1);
        cityCopy[sizeof(cityCopy) - 1] = '\0';
        lat = AppState.cfg.weatherLat;
        lon = AppState.cfg.weatherLon;
        AppState.unlock();
    } else {
        return false;
    }

    if (lat == 0.0f && lon == 0.0f) {
        char resolved[48] = "";
        if (!geocodeCity(cityCopy, lat, lon, resolved, sizeof(resolved))) {
            return false;
        }
        if (AppState.lock(50)) {
            AppState.cfg.weatherLat = lat;
            AppState.cfg.weatherLon = lon;
            if (resolved[0]) strncpy(AppState.cfg.cityName, resolved, sizeof(AppState.cfg.cityName) - 1);
            AppState.saveWeatherLoc();
            AppState.unlock();
        }
    }

    char url[192];
    snprintf(url, sizeof(url),
             "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,weather_code,is_day",
             lat, lon);

    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(url)) return false;

    int code = http.GET();
    bool ok = false;
    if (code == 200) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, http.getStream());
        if (!err && doc["current"].is<JsonObject>()) {
            JsonObject cur = doc["current"];
            float temp = cur["temperature_2m"] | 0.0f;
            int wmo = cur["weather_code"] | 0;
            bool isDay = (cur["is_day"] | 1) != 0;
            if (AppState.lock(50)) {
                AppState.weather.valid = true;
                AppState.weather.tempC = temp;
                AppState.weather.wmoCode = wmo;
                AppState.weather.isDay = isDay;
                strncpy(AppState.weather.source, "OM", sizeof(AppState.weather.source));
                AppState.weather.updatedAtMs = millis();
                AppState.unlock();
            }
            Serial.printf("[WX] Open-Meteo: %.1f C, WMO %d (%s)\n", temp, wmo, isDay ? "day" : "night");
            ok = true;
        }
    } else {
        Serial.printf("[WX] Open-Meteo HTTP %d\n", code);
    }
    http.end();
    return ok;
}

static int owmIconToWmo(const char* ic) {
    if (!ic) return 0;
    int code = atoi(ic);
    switch (code) {
        case 1: return 0;
        case 2: return 2;
        case 3: case 4: return 3;
        case 9: case 10: return 61;
        case 11: return 95;
        case 13: return 71;
        case 50: return 45;
        default: return 3;
    }
}

bool NetManager::fetchWeatherOwm() {
    char key[48], city[48];
    if (AppState.lock(50)) {
        strncpy(key, AppState.cfg.owmKey, sizeof(key));
        strncpy(city, AppState.cfg.owmCity, sizeof(city));
        AppState.unlock();
    } else {
        return false;
    }
    if (!key[0] || !city[0]) return false;

    String url = String("http://api.openweathermap.org/data/2.5/weather?q=") +
                 urlEncode(city) + "&units=metric&appid=" + key;

    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(url)) return false;

    int code = http.GET();
    bool ok = false;
    if (code == 200) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, http.getStream());
        if (!err && doc["main"].is<JsonObject>()) {
            float temp = doc["main"]["temp"] | 0.0f;
            const char* ic = doc["weather"][0]["icon"] | "03d";
            if (AppState.lock(50)) {
                AppState.weather.valid = true;
                AppState.weather.tempC = temp;
                AppState.weather.wmoCode = owmIconToWmo(ic);
                AppState.weather.isDay = (strlen(ic) >= 3 && ic[2] != 'n');
                strncpy(AppState.weather.source, "OWM", sizeof(AppState.weather.source));
                AppState.weather.updatedAtMs = millis();
                AppState.unlock();
            }
            Serial.printf("[WX] OWM: %.1f C (icon %s)\n", temp, ic);
            ok = true;
        }
    } else {
        Serial.printf("[WX] OWM HTTP %d\n", code);
    }
    http.end();
    return ok;
}

bool NetManager::resolveAuraHost(char* ipBuf, size_t ipCap) {
    char host[64];
    if (AppState.lock(40)) {
        strncpy(host, AppState.cfg.auraHost, sizeof(host));
        host[sizeof(host) - 1] = '\0';
        AppState.unlock();
    } else {
        return false;
    }
    if (!host[0]) return false;

    // Direct IPv4 fast path
    IPAddress ip;
    if (ip.fromString(host)) {
        snprintf(ipBuf, ipCap, "%s", host);
        return true;
    }

    // Re-resolve .local host every 60s or when missing
    uint32_t now = millis();
    if (_auraHasIp && (now - _auraResolvedMs) < 60000UL) {
        IPAddress cached(_auraIpRaw);
        snprintf(ipBuf, ipCap, "%s", cached.toString().c_str());
        return true;
    }

    size_t len = strlen(host);
    if (len > 6 && strcasecmp(host + len - 6, ".local") == 0) {
        if (!_mdnsStarted) {
            _mdnsStarted = MDNS.begin(SMART_BUNNY_HOSTNAME);
        }
        String bare(host);
        bare.remove(bare.length() - 6);
        IPAddress res = MDNS.queryHost(bare, 900);
        if (res != IPAddress(0, 0, 0, 0)) {
            _auraHasIp = true;
            _auraIpRaw = static_cast<uint32_t>(res);
            _auraResolvedMs = now;
            snprintf(ipBuf, ipCap, "%s", res.toString().c_str());
            return true;
        }
        return false;
    }

    snprintf(ipBuf, ipCap, "%s", host);
    return true;
}

bool NetManager::pollAuraState() {
    char ipBuf[64];
    if (!resolveAuraHost(ipBuf, sizeof(ipBuf))) {
        if (AppState.lock(30)) { AppState.aura.online = false; AppState.unlock(); }
        return false;
    }

    char url[96];
    snprintf(url, sizeof(url), "http://%s/api/state", ipBuf);

    HTTPClient http;
    http.setTimeout(1500);
    if (!http.begin(url)) return false;

    int code = http.GET();
    bool ok = false;
    if (code == 200) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, http.getStream());
        if (!err && doc["payload"].is<JsonObject>()) {
            JsonObject p = doc["payload"];
            bool mOn = p["isMasterOn"] | true;
            uint8_t mBri = p["masterBrightness"] | 0;
            const char* preset = p["activePreset"] | "";
            const char* deskHex = p["devices"]["desk"]["color"] | "";
            uint16_t desk565 = 0;
            bool hasC = parseHexColor565(deskHex, desk565);

            if (AppState.lock(40)) {
                AppState.aura.online = true;
                AppState.aura.masterOn = mOn;
                AppState.aura.masterBri = mBri;
                strncpy(AppState.aura.activePreset, preset, sizeof(AppState.aura.activePreset) - 1);
                AppState.aura.activePreset[sizeof(AppState.aura.activePreset) - 1] = '\0';
                if (hasC) {
                    AppState.aura.deskColor565 = desk565;
                    AppState.aura.hasDeskColor = true;
                }
                AppState.aura.lastSyncMs = millis();
                AppState.unlock();
            }
            ok = true;
        }
    } else {
        if (AppState.lock(30)) { AppState.aura.online = false; AppState.unlock(); }
        _auraHasIp = false;  // Re-resolve next retry in case IP changed
    }
    http.end();
    return ok;
}

bool NetManager::pushAuraSceneWs(int sceneIdx) {
    char ipBuf[64];
    if (!resolveAuraHost(ipBuf, sizeof(ipBuf))) return false;

    const AuraScene& sc = getAuraScene(sceneIdx);
    char jsonBuf[512];
    int jsonLen = formatAuraSceneJson(sc, jsonBuf, sizeof(jsonBuf));
    if (jsonLen <= 0 || jsonLen >= static_cast<int>(sizeof(jsonBuf))) return false;

    WiFiClient client;
    client.setTimeout(2);
    if (!client.connect(ipBuf, 80, 1800)) {
        Serial.printf("[AURA] WS connect failed (%s)\n", ipBuf);
        _auraHasIp = false;
        return false;
    }

    // Minimal RFC 6455 HTTP Upgrade request (16 random bytes base64-ish via fixed valid key)
    client.print("GET /ws HTTP/1.1\r\n");
    client.print("Host: "); client.print(ipBuf); client.print("\r\n");
    client.print("Upgrade: websocket\r\n");
    client.print("Connection: Upgrade\r\n");
    client.print("Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n");
    client.print("Sec-WebSocket-Version: 13\r\n\r\n");

    uint32_t t0 = millis();
    String statusLine;
    while (client.connected() && (millis() - t0 < 1500)) {
        if (client.available()) {
            statusLine = client.readStringUntil('\n');
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (statusLine.indexOf("101") < 0) {
        client.stop();
        Serial.printf("[AURA] WS handshake failed: %s\n", statusLine.c_str());
        return false;
    }
    // Drain remaining upgrade headers
    while (client.available()) {
        String hdr = client.readStringUntil('\n');
        if (hdr == "\r" || hdr.length() == 0) break;
    }

    uint8_t maskKey[4] = {
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF)
    };
    uint8_t frameBuf[540];
    uint32_t frameLen = encodeWsTextFrame(
        reinterpret_cast<const uint8_t*>(jsonBuf),
        static_cast<uint32_t>(jsonLen),
        maskKey,
        frameBuf,
        sizeof(frameBuf)
    );
    if (frameLen == 0) {
        client.stop();
        return false;
    }
    client.write(frameBuf, frameLen);
    client.flush();
    vTaskDelay(pdMS_TO_TICKS(80));

    // Send clean masked WS close frame (opcode 0x8)
    uint8_t closeFrame[6] = {0x88, 0x80, 0x12, 0x34, 0x56, 0x78};
    client.write(closeFrame, sizeof(closeFrame));
    client.stop();

    Serial.printf("[AURA] Pushed scene '%s' to %s\n", sc.id, ipBuf);
    if (AppState.lock(40)) {
        AppState.aura.online = true;
        AppState.aura.masterOn = sc.masterOn;
        strncpy(AppState.aura.activePreset, sc.id, sizeof(AppState.aura.activePreset) - 1);
        AppState.aura.deskColor565 = sc.swatch565;
        AppState.aura.hasDeskColor = sc.masterOn;
        AppState.aura.lastSyncMs = millis();
        AppState.unlock();
    }
    return true;
}

void NetManager::taskLoop() {
    bool firstWeather = true;
    for (;;) {
        if (_forceReconnect) {
            _forceReconnect = false;
            WiFi.disconnect();
            vTaskDelay(pdMS_TO_TICKS(150));
            WiFi.begin(AppState.cfg.wifiSsid, AppState.cfg.wifiPass);
            WiFi.setTxPower(WIFI_POWER_8_5dBm);
            _mdnsStarted = false;
            _auraHasIp = false;
            firstWeather = true;
        }

        if (WiFi.status() == WL_CONNECTED) {
            if (!_mdnsStarted) {
                _mdnsStarted = MDNS.begin(SMART_BUNNY_HOSTNAME);
                Serial.printf("[NET] Connected! IP=%s RSSI=%d dBm\n",
                              WiFi.localIP().toString().c_str(), WiFi.RSSI());
            }

            uint32_t now = millis();

            // 1. Weather refresh (OpenWeatherMap if configured, else zero-key Open-Meteo)
            if (firstWeather || _forceWeather || (now - _lastWeatherMs) >= WEATHER_REFRESH_MS) {
                _forceWeather = false;
                firstWeather = false;
                bool ok = (AppState.cfg.owmKey[0] && AppState.cfg.owmCity[0])
                              ? fetchWeatherOwm()
                              : fetchWeatherOpenMeteo();
                _lastWeatherMs = ok ? now : (now - WEATHER_REFRESH_MS + 60000UL);
            }

            // 2. Push pending Aura Studio scene update immediately
            int pendingScene = -1;
            if (AppState.cfg.auraEnabled && AppState.lock(30)) {
                pendingScene = AppState.aura.pendingSceneIdx;
                AppState.aura.pendingSceneIdx = -1;
                AppState.unlock();
            }
            if (pendingScene >= 0) {
                pushAuraSceneWs(pendingScene);
                _lastAuraPollMs = now;
                _auraFailCount = 0;
                _auraNextTryMs = now + AURA_POLL_MS;
            }

            // 3. Periodic Aura Studio state poll with gentle backoff when hub is offline
            if (AppState.cfg.auraEnabled && now >= _auraNextTryMs && (now - _lastAuraPollMs) >= AURA_POLL_MS) {
                _lastAuraPollMs = now;
                if (pollAuraState()) {
                    _auraFailCount = 0;
                    _auraNextTryMs = now + AURA_POLL_MS;
                } else {
                    _auraFailCount++;
                    uint32_t backoff = (_auraFailCount >= 5) ? 30000UL : (AURA_POLL_MS * (_auraFailCount + 1));
                    _auraNextTryMs = now + backoff;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}
