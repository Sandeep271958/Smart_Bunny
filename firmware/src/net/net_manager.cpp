#include "net_manager.h"
#include "ota_manager.h"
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

static void copyLocalStr(char* dst, size_t cap, const char* src) {
    if (!cap) return;
    if (!src) { dst[0] = '\0'; return; }
    strncpy(dst, src, cap - 1);
    dst[cap - 1] = '\0';
}

// Fetch & parse HTTP JSON reliably even when APIs send Transfer-Encoding: chunked
// (Open-Meteo forecast returns chunked HTTP/1.1, which breaks raw http.getStream()!).
static bool httpFetchJson(HTTPClient& http, JsonDocument& doc, const char* tag) {
    http.useHTTP10(true);
    int code = http.GET();
    if (code != 200) {
        Serial.printf("%s HTTP %d\n", tag, code);
        return false;
    }
    int len = http.getSize();
    if (len > 4096) {
        Serial.printf("%s response too large (%d B)\n", tag, len);
        return false;
    }
    String body = http.getString();
    if (!body.length() || body.length() > 4096) {
        Serial.printf("%s invalid body length (%u B)\n", tag, static_cast<unsigned>(body.length()));
        return false;
    }
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        Serial.printf("%s JSON parse error: %s\n", tag, err.c_str());
        return false;
    }
    return true;
}

struct ScopedNetBusy {
    volatile bool& flag;
    explicit ScopedNetBusy(volatile bool& f) : flag(f) { flag = true; }
    ~ScopedNetBusy() { flag = false; }
};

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

    if (!AppState.cfg.wifiSsid[0]) {
        static bool sLoggedEmpty = false;
        if (!sLoggedEmpty) {
            sLoggedEmpty = true;
            Serial.println("[NET] No WiFi SSID configured. Clock/weather/Aura offline.");
        }
        return;
    }

    _started = true;
    Serial.printf("[NET] Starting WiFi STA -> '%s' (free heap %lu)\n",
                  AppState.cfg.wifiSsid, static_cast<unsigned long>(ESP.getFreeHeap()));
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(SMART_BUNNY_HOSTNAME);
    WiFi.begin(AppState.cfg.wifiSsid, AppState.cfg.wifiPass);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);  // Reliable ESP32-C3 SuperMini ceramic antenna association
    WiFi.setAutoReconnect(true);
    applyTimezone();

    xTaskCreate(netTaskEntry, "sb_net", 8192, this, 1, nullptr);
}

bool NetManager::isConnected() const {
    return _started && WiFi.status() == WL_CONNECTED;
}

void NetManager::requestAuraScene(int sceneIdx) {
    const AuraScene& sc = getAuraScene(sceneIdx);
    if (AppState.lock(40)) {
        AppState.aura.pendingSceneIdx = sceneIdx;
        // Optimistic preview so rapid taps on bunny feel instantaneous
        AppState.aura.masterOn = sc.masterOn;
        if (sc.masterOn) {
            AppState.aura.masterBri = sc.masterBri;
            AppState.aura.contrastRatio = sc.contrast;
            AppState.aura.deskColor565 = sc.swatch565;
            AppState.aura.hasDeskColor = true;
            AppState.aura.hasGradient = false;
            AppState.aura.wizLeft.color565 = sc.wlSwatch565;
            AppState.aura.wizRight.color565 = sc.wrSwatch565;
        }
        strncpy(AppState.aura.activePreset, sc.id, sizeof(AppState.aura.activePreset) - 1);
        AppState.aura.activePreset[sizeof(AppState.aura.activePreset) - 1] = '\0';
        AppState.unlock();
    }
}

void NetManager::requestAuraMasterPower(bool on) {
    if (AppState.lock(40)) {
        AppState.aura.masterOn = on;
        AppState.aura.pendingPower = true;
        AppState.aura.pendingPowerVal = on;
        AppState.unlock();
    }
}

void NetManager::requestAuraBrightness(uint8_t bri) {
    if (bri > 100) bri = 100;
    if (AppState.lock(40)) {
        AppState.aura.masterBri = bri;
        AppState.aura.masterOn = (bri > 0);
        AppState.aura.pendingBri = true;
        AppState.aura.pendingBriVal = bri;
        AppState.unlock();
    }
}

void NetManager::requestAuraContrast(int8_t contrast) {
    if (contrast < -50) contrast = -50;
    if (contrast > 50) contrast = 50;
    if (AppState.lock(40)) {
        AppState.aura.contrastRatio = contrast;
        AppState.aura.pendingContrast = true;
        AppState.aura.pendingContrastVal = contrast;
        AppState.unlock();
    }
}

void NetManager::requestAuraDeskPower(bool on) {
    if (AppState.lock(40)) {
        AppState.aura.deskPower = on;
        AppState.aura.pendingDeskPower = true;
        AppState.aura.pendingDeskPowerVal = on;
        AppState.unlock();
    }
}

void NetManager::requestWeatherRefresh() { _forceWeather = true; }
void NetManager::reconnectNow() { _forceReconnect = true; }
void NetManager::resetAuraEndpoint() {
    _auraHasIp = false;
    _auraResolvedMs = 0;
    _wsReconnect.onSuccess(millis());
}
void NetManager::setOtaActive(bool active) { _otaActive = active; }

bool NetManager::waitUntilIdle(uint32_t timeoutMs) {
    uint32_t t0 = millis();
    while (_inNetOp && elapsedMs(millis(), t0) < timeoutMs) {
        delay(5);
    }
    return !_inNetOp;
}

void NetManager::stopWifiAndRestart() {
    setOtaActive(true);
    waitUntilIdle(300);
    Ota.stop();
    closeAuraWs(true);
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

    JsonDocument doc;
    bool ok = false;
    if (httpFetchJson(http, doc, "[WX] Geocode") &&
        doc["results"].is<JsonArray>() && doc["results"].size() > 0) {
        JsonObject r = doc["results"][0];
        latOut = r["latitude"] | 0.0f;
        lonOut = r["longitude"] | 0.0f;
        const char* nm = r["name"] | cityName;
        if (resolvedName && nameCap > 0) {
            copyLocalStr(resolvedName, nameCap, nm);
        }
        ok = true;
        Serial.printf("[WX] Geocoded '%s' -> %.4f, %.4f\n", nm, latOut, lonOut);
    }
    http.end();
    return ok;
}

bool NetManager::fetchWeatherOpenMeteo() {
    char cityCopy[48];
    float lat = 0.0f, lon = 0.0f;
    if (AppState.lock(50)) {
        copyLocalStr(cityCopy, sizeof(cityCopy), AppState.cfg.cityName);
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
        bool updated = false;
        if (AppState.lock(50)) {
            AppState.cfg.weatherLat = lat;
            AppState.cfg.weatherLon = lon;
            if (resolved[0]) copyLocalStr(AppState.cfg.cityName, sizeof(AppState.cfg.cityName), resolved);
            updated = true;
            AppState.unlock();
        }
        if (updated) AppState.saveWeatherLoc();
    }

    char url[192];
    snprintf(url, sizeof(url),
             "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
             "&current=temperature_2m,weather_code,is_day",
             lat, lon);

    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(url)) return false;

    JsonDocument doc;
    bool ok = false;
    if (httpFetchJson(http, doc, "[WX] Open-Meteo") && doc["current"].is<JsonObject>()) {
        JsonObject cur = doc["current"];
        float temp = cur["temperature_2m"] | 0.0f;
        int wmo = cur["weather_code"] | 0;
        bool isDay = (cur["is_day"] | 1) != 0;
        const char* lbl = wmoToShortLabel(wmo, isDay);
        if (AppState.lock(50)) {
            AppState.weather.valid = true;
            AppState.weather.tempC = temp;
            AppState.weather.wmoCode = wmo;
            AppState.weather.isDay = isDay;
            copyLocalStr(AppState.weather.source, sizeof(AppState.weather.source), "OM");
            copyLocalStr(AppState.weather.label, sizeof(AppState.weather.label), lbl);
            AppState.weather.updatedAtMs = millis();
            AppState.unlock();
        }
        Serial.printf("[WX] Open-Meteo (%s): %.1f C, %s (WMO %d)\n", cityCopy, temp, lbl, wmo);
        ok = true;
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
        copyLocalStr(key, sizeof(key), AppState.cfg.owmKey);
        copyLocalStr(city, sizeof(city), AppState.cfg.owmCity);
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

    JsonDocument doc;
    bool ok = false;
    if (httpFetchJson(http, doc, "[WX] OWM") && doc["main"].is<JsonObject>()) {
        float temp = doc["main"]["temp"] | 0.0f;
        const char* ic = doc["weather"][0]["icon"] | "03d";
        int wmo = owmIconToWmo(ic);
        bool isDay = (strlen(ic) >= 3 && ic[2] != 'n');
        const char* lbl = wmoToShortLabel(wmo, isDay);
        if (AppState.lock(50)) {
            AppState.weather.valid = true;
            AppState.weather.tempC = temp;
            AppState.weather.wmoCode = wmo;
            AppState.weather.isDay = isDay;
            copyLocalStr(AppState.weather.source, sizeof(AppState.weather.source), "OWM");
            copyLocalStr(AppState.weather.label, sizeof(AppState.weather.label), lbl);
            AppState.weather.updatedAtMs = millis();
            AppState.unlock();
        }
        Serial.printf("[WX] OWM: %.1f C, %s (icon %s)\n", temp, lbl, ic);
        ok = true;
    }
    http.end();
    return ok;
}

static void parseBulbObject(JsonObjectConst obj, AuraBulbSnapshot& dst) {
    dst.power = obj["power"] | true;
    dst.brightness = obj["brightness"] | 75;
    copyLocalStr(dst.mode, sizeof(dst.mode), obj["mode"] | "cct");
    dst.kelvin = obj["kelvin"] | 2700;

    if (strcmp(dst.mode, "rgb") == 0) {
        uint16_t c = 0;
        if (parseHexColor565(obj["color"] | "", c)) dst.color565 = c;
    } else {
        dst.color565 = kelvinToRgb565(dst.kelvin);
    }
}

// Shared JSON state parser used by BOTH persistent WS push AND HTTP fallback!
static bool applyAuraStateJson(const JsonDocument& doc, bool viaWs) {
    if (!doc["payload"].is<JsonObjectConst>()) return false;
    JsonObjectConst p = doc["payload"].as<JsonObjectConst>();
    if (doc["type"].is<const char*>() && strcmp(doc["type"].as<const char*>(), "state") != 0) {
        return false; // Ignore unrelated broadcast messages (e.g. wizDiscovery)
    }

    bool mOn = p["isMasterOn"] | true;
    uint8_t mBri = p["masterBrightness"] | 0;
    int8_t contrast = p["contrastRatio"] | 0;
    bool syncCorners = p["syncCorners"] | true;
    const char* preset = p["activePreset"] | "";
    const char* hubIp = p["network"]["hubIp"] | "";

    JsonObjectConst desk = p["devices"]["desk"].as<JsonObjectConst>();
    bool deskPwr = desk["power"] | true;
    uint8_t deskBri = desk["brightness"] | 85;
    const char* deskEff = desk["effect"] | "solid";
    uint8_t deskSpd = desk["speed"] | 50;
    uint8_t deskInt = desk["intensity"] | 50;
    const char* deskHex = desk["color"] | "";
    uint16_t desk565 = 0;
    bool hasC = parseHexColor565(deskHex, desk565);

    bool hasGrad = desk["hasGradient"] | false;
    uint16_t stops[4] = {0, 0, 0, 0};
    if (hasGrad && desk["gradientStops"].is<JsonArrayConst>()) {
        JsonArrayConst arr = desk["gradientStops"].as<JsonArrayConst>();
        int idx = 0;
        for (JsonVariantConst v : arr) {
            if (idx >= 4) break;
            if (!parseHexColor565(v.as<const char*>(), stops[idx])) stops[idx] = desk565;
            idx++;
        }
        if (idx < 4) hasGrad = false;
    }

    bool hasWl = p["devices"]["wizLeft"].is<JsonObjectConst>();
    bool hasWr = p["devices"]["wizRight"].is<JsonObjectConst>();
    AuraBulbSnapshot wl, wr;
    if (hasWl) parseBulbObject(p["devices"]["wizLeft"].as<JsonObjectConst>(), wl);
    if (hasWr) parseBulbObject(p["devices"]["wizRight"].as<JsonObjectConst>(), wr);

    uint8_t fps = p["telemetry"]["fps"] | 0;
    uint32_t up = p["telemetry"]["uptime"] | 0;

    bool saveNewIp = false;
    if (AppState.lock(40)) {
        AppState.aura.online = true;
        if (viaWs) AppState.aura.wsConnected = true;
        AppState.aura.masterOn = mOn;
        AppState.aura.masterBri = mBri;
        AppState.aura.contrastRatio = contrast;
        AppState.aura.syncCorners = syncCorners;
        strncpy(AppState.aura.activePreset, preset, sizeof(AppState.aura.activePreset) - 1);
        AppState.aura.activePreset[sizeof(AppState.aura.activePreset) - 1] = '\0';

        AppState.aura.deskPower = deskPwr;
        AppState.aura.deskBri = deskBri;
        strncpy(AppState.aura.deskEffect, deskEff, sizeof(AppState.aura.deskEffect) - 1);
        AppState.aura.deskEffect[sizeof(AppState.aura.deskEffect) - 1] = '\0';
        AppState.aura.deskSpeed = deskSpd;
        AppState.aura.deskIntensity = deskInt;
        if (hasC) {
            AppState.aura.deskColor565 = desk565;
            AppState.aura.hasDeskColor = true;
        }
        AppState.aura.hasGradient = hasGrad;
        for (int i = 0; i < 4; i++) AppState.aura.gradientStops[i] = stops[i];

        if (hasWl) AppState.aura.wizLeft = wl;
        if (hasWr) AppState.aura.wizRight = wr;
        AppState.aura.hubFps = fps;
        AppState.aura.hubUptimeSec = up;
        AppState.aura.lastSyncMs = millis();
        AppState.aura.rxUpdateCount++;

        IPAddress checkIp;
        if (hubIp[0] && checkIp.fromString(hubIp) &&
            checkIp != IPAddress(0, 0, 0, 0) && checkIp[0] != 127) {
            copyLocalStr(AppState.aura.hubIp, sizeof(AppState.aura.hubIp), hubIp);
            if (strcmp(AppState.cfg.auraLastIp, hubIp) != 0) {
                copyLocalStr(AppState.cfg.auraLastIp, sizeof(AppState.cfg.auraLastIp), hubIp);
                saveNewIp = true;
            }
        }
        AppState.unlock();
    }
    if (saveNewIp) {
        AppState.saveAura();
        Serial.printf("[AURA] Cached hub IP -> %s (instant future reconnects!)\n", hubIp);
    }
    return true;
}

bool NetManager::resolveAuraHost(char* ipBuf, size_t ipCap, bool forceMdns) {
    char host[64];
    char lastIp[20];
    if (AppState.lock(40)) {
        strncpy(host, AppState.cfg.auraHost, sizeof(host) - 1);
        host[sizeof(host) - 1] = '\0';
        strncpy(lastIp, AppState.cfg.auraLastIp, sizeof(lastIp) - 1);
        lastIp[sizeof(lastIp) - 1] = '\0';
        AppState.unlock();
    } else {
        return false;
    }
    if (!host[0]) return false;

    // 1. Direct IPv4 fast path
    IPAddress ip;
    if (ip.fromString(host)) {
        snprintf(ipBuf, ipCap, "%s", host);
        return true;
    }

    // 2. Cached runtime IP (60s TTL)
    uint32_t now = millis();
    if (!forceMdns && _auraHasIp && elapsedMs(now, _auraResolvedMs) < 60000UL) {
        IPAddress cached(_auraIpRaw);
        snprintf(ipBuf, ipCap, "%s", cached.toString().c_str());
        return true;
    }

    // 3. mDNS resolution (aura-hub.local)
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
        // 4. Fallback to NVS-persisted last known IP if mDNS temporarily dropped!
        IPAddress saved;
        if (lastIp[0] && saved.fromString(lastIp)) {
            _auraHasIp = true;
            _auraIpRaw = static_cast<uint32_t>(saved);
            _auraResolvedMs = now - 45000UL; // retry mDNS again in ~15s
            snprintf(ipBuf, ipCap, "%s", lastIp);
            return true;
        }
        return false;
    }

    snprintf(ipBuf, ipCap, "%s", host);
    return true;
}

void NetManager::closeAuraWs(bool markOffline) {
    if (_wsOpen || _wsClient.connected()) {
        _wsClient.stop();
    }
    _wsOpen = false;
    _wsAwaitingPong = false;
    _wsDecoder.reset();
    if (AppState.lock(30)) {
        AppState.aura.wsConnected = false;
        if (markOffline) AppState.aura.online = false;
        AppState.unlock();
    }
}

bool NetManager::sendWsFrame(uint8_t firstByte, const uint8_t* payload, uint32_t len) {
    if (!_wsOpen || !_wsClient.connected()) return false;
    uint8_t maskKey[4] = {
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF),
        static_cast<uint8_t>(esp_random() & 0xFF)
    };
    uint8_t frameBuf[548];
    uint32_t frameLen = encodeWsMaskedFrame(firstByte, payload, len, maskKey, frameBuf, sizeof(frameBuf));
    if (frameLen == 0) return false;
    size_t written = _wsClient.write(frameBuf, frameLen);
    if (written != frameLen) {
        closeAuraWs(true);
        _wsReconnect.onFailure(millis());
        return false;
    }
    return true;
}

bool NetManager::sendAuraWsText(const char* jsonBuf, int jsonLen, const char* logTag) {
    if (!jsonBuf || jsonLen <= 0) return false;
    if (!sendWsFrame(0x81, reinterpret_cast<const uint8_t*>(jsonBuf), static_cast<uint32_t>(jsonLen))) {
        return false;
    }
    Serial.printf("[AURA] WS TX %s\n", logTag);
    return true;
}

bool NetManager::connectAuraWs() {
    char ipBuf[64];
    if (!resolveAuraHost(ipBuf, sizeof(ipBuf), _wsReconnect.shouldReResolveMdns())) {
        _wsReconnect.onFailure(millis());
        return false;
    }

    _wsClient.stop();
    _wsClient.setTimeout(2000);
    if (!_wsClient.connect(ipBuf, 80, 1200)) {
        _auraHasIp = false;
        _wsReconnect.onFailure(millis());
        return false;
    }

    uint8_t nonce[16];
    for (int i = 0; i < 16; i += 4) {
        uint32_t r = esp_random();
        nonce[i]     = static_cast<uint8_t>(r & 0xFF);
        nonce[i + 1] = static_cast<uint8_t>((r >> 8) & 0xFF);
        nonce[i + 2] = static_cast<uint8_t>((r >> 16) & 0xFF);
        nonce[i + 3] = static_cast<uint8_t>((r >> 24) & 0xFF);
    }
    char keyB64[32];
    if (encodeBase64(nonce, sizeof(nonce), keyB64, sizeof(keyB64)) == 0) {
        _wsClient.stop();
        _wsReconnect.onFailure(millis());
        return false;
    }

    char req[220];
    snprintf(req, sizeof(req),
             "GET /ws HTTP/1.1\r\n"
             "Host: %s\r\n"
             "Upgrade: websocket\r\n"
             "Connection: Upgrade\r\n"
             "Sec-WebSocket-Key: %s\r\n"
             "Sec-WebSocket-Version: 13\r\n\r\n",
             ipBuf, keyB64);
    _wsClient.print(req);

    // Wait for HTTP/1.1 101 Switching Protocols status line + blank header terminator
    uint32_t t0 = millis();
    char statusLine[64] = "";
    size_t sp = 0;
    bool gotStatus = false;
    bool sawNl = false;
    bool headersDone = false;

    while (_wsClient.connected() && elapsedMs(millis(), t0) < 1500) {
        if (!_wsClient.available()) {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }
        char c = static_cast<char>(_wsClient.read());
        if (!gotStatus) {
            if (c == '\n') { gotStatus = true; sawNl = true; }
            else if (c != '\r' && sp < sizeof(statusLine) - 1) statusLine[sp++] = c;
        } else {
            if (c == '\r') continue;
            if (c == '\n') {
                if (sawNl) { headersDone = true; break; }
                sawNl = true;
            } else {
                sawNl = false;
            }
        }
    }
    statusLine[sp] = '\0';
    if (!gotStatus || !headersDone || !isHttp101Upgrade(statusLine)) {
        _wsClient.stop();
        _wsReconnect.onFailure(millis());
        return false;
    }

    _wsOpen = true;
    _wsDecoder.reset();
    _wsLastRxMs = millis();
    _wsLastPingMs = _wsLastRxMs;
    _wsAwaitingPong = false;
    _wsReconnect.onSuccess(_wsLastRxMs);
    if (AppState.lock(30)) {
        AppState.aura.online = true;
        AppState.aura.wsConnected = true;
        AppState.unlock();
    }
    Serial.printf("[AURA] Persistent two-way WS linked -> ws://%s/ws\n", ipBuf);
    return true;
}

void NetManager::serviceAuraWsIncoming(uint32_t nowMs) {
    if (!_wsOpen) return;
    if (!_wsClient.connected()) {
        Serial.println("[AURA] WS disconnected by peer, will reconnect.");
        closeAuraWs(true);
        _wsReconnect.onFailure(nowMs);
        return;
    }

    int budget = 2048; // bounded per tick so UI & WiFi stay snappy
    while (_wsClient.available() > 0 && budget-- > 0) {
        int ch = _wsClient.read();
        if (ch < 0) break;
        WsRxEvent ev = _wsDecoder.feed(static_cast<uint8_t>(ch));
        if (ev == WsRxEvent::NONE) continue;

        _wsLastRxMs = nowMs;
        _wsAwaitingPong = false;

        if (ev == WsRxEvent::TEXT) {
            JsonDocument doc;
            DeserializationError err = deserializeJson(doc, _wsDecoder.textPayload(), _wsDecoder.textLength());
            if (!err) {
                applyAuraStateJson(doc, true);
            }
        } else if (ev == WsRxEvent::PING) {
            // Immediate RFC 6455 masked Pong echoing ping payload!
            sendWsFrame(0x8A, _wsDecoder.ctrlPayload(), static_cast<uint32_t>(_wsDecoder.ctrlLength()));
        } else if (ev == WsRxEvent::CLOSE || ev == WsRxEvent::ERROR) {
            Serial.printf("[AURA] WS %s -> reconnecting.\n", ev == WsRxEvent::CLOSE ? "closed" : "frame error");
            closeAuraWs(true);
            _wsReconnect.onFailure(nowMs);
            return;
        }
    }

    // App-layer keepalive (SmartLight responds to {"type":"getState"} with full broadcast!)
    if (_wsAwaitingPong) {
        if (elapsedMs(nowMs, _wsLastPingMs) >= AURA_WS_TIMEOUT_MS) {
            Serial.println("[AURA] WS keepalive timeout -> reconnecting.");
            closeAuraWs(true);
            _auraHasIp = false;
            _wsReconnect.onFailure(nowMs);
        }
    } else if (elapsedMs(nowMs, _wsLastRxMs) >= AURA_WS_PING_MS) {
        char pingJson[28];
        int n = formatAuraGetStateJson(pingJson, sizeof(pingJson));
        if (sendAuraWsText(pingJson, n, "getState")) {
            _wsAwaitingPong = true;
            _wsLastPingMs = nowMs;
        }
    }
}

bool NetManager::pollAuraStateHttp(bool allowMdns) {
    char ipBuf[64];
    bool okHost = false;
    if (allowMdns) {
        okHost = resolveAuraHost(ipBuf, sizeof(ipBuf), false);
    } else if (_auraHasIp) {
        IPAddress cached(_auraIpRaw);
        snprintf(ipBuf, sizeof(ipBuf), "%s", cached.toString().c_str());
        okHost = true;
    } else if (AppState.lock(30)) {
        IPAddress tmp;
        if (tmp.fromString(AppState.cfg.auraHost)) {
            copyLocalStr(ipBuf, sizeof(ipBuf), AppState.cfg.auraHost);
            okHost = true;
        } else if (AppState.cfg.auraLastIp[0] && tmp.fromString(AppState.cfg.auraLastIp)) {
            copyLocalStr(ipBuf, sizeof(ipBuf), AppState.cfg.auraLastIp);
            okHost = true;
        }
        AppState.unlock();
    }
    if (!okHost) {
        if (AppState.lock(30)) { AppState.aura.online = false; AppState.unlock(); }
        return false;
    }

    char url[96];
    snprintf(url, sizeof(url), "http://%s/api/state", ipBuf);

    HTTPClient http;
    http.setTimeout(1400);
    if (!http.begin(url)) return false;

    JsonDocument doc;
    bool ok = false;
    if (httpFetchJson(http, doc, "[AURA] HTTP")) {
        ok = applyAuraStateJson(doc, false);
    } else {
        if (AppState.lock(30)) { AppState.aura.online = false; AppState.unlock(); }
        _auraHasIp = false;
    }
    http.end();
    return ok;
}

bool NetManager::pushAuraSceneOptimisticAndSend(int sceneIdx) {
    const AuraScene& sc = getAuraScene(sceneIdx);
    char jsonBuf[520];
    int jsonLen = formatAuraSceneJson(sc, jsonBuf, sizeof(jsonBuf));
    if (jsonLen <= 0 || jsonLen >= static_cast<int>(sizeof(jsonBuf))) return false;
    return sendAuraWsText(jsonBuf, jsonLen, sc.id);
}

void NetManager::flushPendingAuraCommands() {
    if (!AppState.cfg.auraEnabled) return;

    int pendingScene = -1;
    bool doPwr = false, pwrVal = true;
    bool doBri = false; uint8_t briVal = 80;
    bool doCon = false; int8_t conVal = 0;
    bool doDesk = false, deskVal = true;

    if (!AppState.lock(25)) return;
    pendingScene = AppState.aura.pendingSceneIdx;
    doPwr = AppState.aura.pendingPower;    pwrVal = AppState.aura.pendingPowerVal;
    doBri = AppState.aura.pendingBri;      briVal = AppState.aura.pendingBriVal;
    doCon = AppState.aura.pendingContrast; conVal = AppState.aura.pendingContrastVal;
    doDesk = AppState.aura.pendingDeskPower; deskVal = AppState.aura.pendingDeskPowerVal;
    bool hasAny = (pendingScene >= 0) || doPwr || doBri || doCon || doDesk;
    AppState.unlock();

    if (!hasAny) return;
    if (!_wsOpen) {
        if (!_wsReconnect.ready(millis()) || !connectAuraWs()) return;
    }

    // Clear just before sending, and restore any unsent command on socket write failure
    if (!AppState.lock(25)) return;
    pendingScene = AppState.aura.pendingSceneIdx;
    doPwr = AppState.aura.pendingPower;    pwrVal = AppState.aura.pendingPowerVal;
    doBri = AppState.aura.pendingBri;      briVal = AppState.aura.pendingBriVal;
    doCon = AppState.aura.pendingContrast; conVal = AppState.aura.pendingContrastVal;
    doDesk = AppState.aura.pendingDeskPower; deskVal = AppState.aura.pendingDeskPowerVal;
    AppState.aura.pendingSceneIdx = -1;
    AppState.aura.pendingPower = false;
    AppState.aura.pendingBri = false;
    AppState.aura.pendingContrast = false;
    AppState.aura.pendingDeskPower = false;
    AppState.unlock();

    bool failScene = false, failPwr = false, failBri = false, failCon = false, failDesk = false;
    char cmdJson[160];
    if (pendingScene >= 0 && !pushAuraSceneOptimisticAndSend(pendingScene)) failScene = true;
    if (!failScene && doPwr) {
        int n = formatAuraMasterPowerJson(pwrVal, cmdJson, sizeof(cmdJson));
        if (!sendAuraWsText(cmdJson, n, pwrVal ? "power:ON" : "power:OFF")) failPwr = true;
    } else if (failScene) {
        failPwr = doPwr;
    }
    if (!failScene && !failPwr && doBri) {
        int n = formatAuraBrightnessJson(briVal, cmdJson, sizeof(cmdJson));
        if (!sendAuraWsText(cmdJson, n, "brightness")) failBri = true;
    } else if (failScene || failPwr) {
        failBri = doBri;
    }
    if (!failScene && !failPwr && !failBri && doCon) {
        int n = formatAuraContrastJson(conVal, cmdJson, sizeof(cmdJson));
        if (!sendAuraWsText(cmdJson, n, "contrast")) failCon = true;
    } else if (failScene || failPwr || failBri) {
        failCon = doCon;
    }
    if (!failScene && !failPwr && !failBri && !failCon && doDesk) {
        int n = formatAuraDeskPowerJson(deskVal, cmdJson, sizeof(cmdJson));
        if (!sendAuraWsText(cmdJson, n, deskVal ? "desk:ON" : "desk:OFF")) failDesk = true;
    } else if (failScene || failPwr || failBri || failCon) {
        failDesk = doDesk;
    }

    if ((failScene || failPwr || failBri || failCon || failDesk) && AppState.lock(25)) {
        if (failScene && AppState.aura.pendingSceneIdx < 0) AppState.aura.pendingSceneIdx = pendingScene;
        if (failPwr && !AppState.aura.pendingPower) { AppState.aura.pendingPower = true; AppState.aura.pendingPowerVal = pwrVal; }
        if (failBri && !AppState.aura.pendingBri) { AppState.aura.pendingBri = true; AppState.aura.pendingBriVal = briVal; }
        if (failCon && !AppState.aura.pendingContrast) { AppState.aura.pendingContrast = true; AppState.aura.pendingContrastVal = conVal; }
        if (failDesk && !AppState.aura.pendingDeskPower) { AppState.aura.pendingDeskPower = true; AppState.aura.pendingDeskPowerVal = deskVal; }
        AppState.unlock();
    }
}

void NetManager::taskLoop() {
    bool firstWeather = true;
    for (;;) {
        // Yield Wi-Fi & heap completely while an OTA flash write is in progress
        if (_otaActive) {
            if (_wsOpen) closeAuraWs(false);
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        if (_forceReconnect) {
            _forceReconnect = false;
            ScopedNetBusy busy(_inNetOp);
            char ssid[64] = "", pass[64] = "";
            if (AppState.lock(50)) {
                copyLocalStr(ssid, sizeof(ssid), AppState.cfg.wifiSsid);
                copyLocalStr(pass, sizeof(pass), AppState.cfg.wifiPass);
                AppState.unlock();
            }
            closeAuraWs(true);
            WiFi.disconnect();
            vTaskDelay(pdMS_TO_TICKS(150));
            if (ssid[0]) {
                WiFi.begin(ssid, pass);
                WiFi.setTxPower(WIFI_POWER_8_5dBm);
            }
            _mdnsStarted = false;
            _auraHasIp = false;
            _weatherFailCount = 0;
            _wsReconnect.onSuccess(millis());
            firstWeather = true;
        }

        if (WiFi.status() == WL_CONNECTED) {
            ScopedNetBusy busy(_inNetOp);
            if (!_mdnsStarted) {
                _mdnsStarted = MDNS.begin(SMART_BUNNY_HOSTNAME);
                Serial.printf("[NET] Connected! IP=%s RSSI=%d dBm\n",
                              WiFi.localIP().toString().c_str(), WiFi.RSSI());
            }

            uint32_t now = millis();

            // 1. Weather refresh (Hyderabad Aparna Zenon by default, zero API key!)
            if (firstWeather || _forceWeather || elapsedMs(now, _lastWeatherMs) >= WEATHER_REFRESH_MS) {
                _forceWeather = false;
                firstWeather = false;
                bool useOwm = false;
                if (AppState.lock(30)) {
                    useOwm = (AppState.cfg.owmKey[0] && AppState.cfg.owmCity[0]);
                    AppState.unlock();
                }
                bool ok = useOwm ? fetchWeatherOwm() : fetchWeatherOpenMeteo();
                if (ok) {
                    _weatherFailCount = 0;
                    _lastWeatherMs = millis();
                } else {
                    if (_weatherFailCount < 10) _weatherFailCount++;
                    uint32_t retryMs = (_weatherFailCount <= 2) ? 15000UL : 60000UL;
                    _lastWeatherMs = millis() - WEATHER_REFRESH_MS + retryMs;
                }
            }

            // 2. Seamless two-way persistent WebSocket with The Aura Studio
            if (!AppState.cfg.auraEnabled) {
                if (_wsOpen) closeAuraWs(true);
                // Clear stale queued commands so re-enabling Aura later won't fire old actions
                if (AppState.lock(20)) {
                    AppState.aura.pendingSceneIdx = -1;
                    AppState.aura.pendingPower = false;
                    AppState.aura.pendingBri = false;
                    AppState.aura.pendingContrast = false;
                    AppState.aura.pendingDeskPower = false;
                    AppState.unlock();
                }
            } else if (_wsOpen) {
                serviceAuraWsIncoming(millis());
                flushPendingAuraCommands();
            } else if (_wsReconnect.ready(now)) {
                if (connectAuraWs()) {
                    serviceAuraWsIncoming(millis());
                    flushPendingAuraCommands();
                } else if (elapsedMs(now, _lastAuraPollMs) >= AURA_POLL_MS) {
                    // Graceful HTTP fallback without repeating a blocking mDNS lookup!
                    _lastAuraPollMs = now;
                    pollAuraStateHttp(false);
                }
            }
        } else if (_wsOpen) {
            closeAuraWs(true);
        }

        vTaskDelay(pdMS_TO_TICKS(_wsOpen ? 25 : 150));
    }
}
