#include "setup_portal.h"
#include "../app_state.h"
#include "../config.h"
#include "../display/gfx_primitives.h"
#include "../animation/themes.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

static const char kPortalHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Bunny // Setup</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#07090e;color:#f1f5f9;font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;display:flex;align-items:center;justify-content:center;min-height:100vh;padding:20px}
.card{background:rgba(255,255,255,.04);border:1px solid rgba(255,255,255,.1);border-radius:22px;padding:28px 24px;width:100%;max-width:420px;box-shadow:0 24px 60px rgba(0,0,0,.6)}
.pill{display:inline-block;padding:4px 12px;background:rgba(0,242,254,.12);border:1px solid rgba(0,242,254,.3);border-radius:999px;font-size:11px;font-weight:700;letter-spacing:1.4px;color:#00f2fe;text-transform:uppercase;margin-bottom:14px}
h1{font-size:22px;margin-bottom:6px}
p{font-size:13px;color:#94a3b8;line-height:1.45;margin-bottom:18px}
label{display:block;font-size:11px;font-weight:600;color:#cbd5e1;text-transform:uppercase;letter-spacing:.8px;margin:12px 0 6px}
input[type=text],input[type=password]{width:100%;padding:12px 14px;background:rgba(255,255,255,.06);border:1px solid rgba(255,255,255,.14);border-radius:10px;color:#fff;font-size:14px;outline:none}
input:focus{border-color:#00f2fe}
.row{display:flex;align-items:center;gap:8px;margin-top:12px;font-size:13px;color:#cbd5e1}
button{width:100%;margin-top:20px;padding:13px;border:none;border-radius:12px;background:linear-gradient(135deg,#00f2fe,#f59e0b);color:#07090e;font-weight:700;font-size:14px;cursor:pointer}
.foot{text-align:center;font-size:11px;color:#64748b;margin-top:16px}
</style>
</head>
<body>
<div class="card">
  <div class="pill">Smart Bunny Setup</div>
  <h1>Connect Your Companion</h1>
  <p>Configure Wi-Fi, weather city (zero-key Open-Meteo), timezone, and your Aura Studio room lighting hub.</p>
  <form method="POST" action="/save">
    <label>Wi-Fi SSID</label><input type="text" name="ssid" required placeholder="Your 2.4GHz Wi-Fi name">
    <label>Wi-Fi Password</label><input type="password" name="pass" placeholder="Wi-Fi password">
    <label>City (for Live Weather)</label><input type="text" name="city" value="Chennai" placeholder="e.g. Chennai, Bengaluru, Kochi">
    <label>POSIX Timezone</label><input type="text" name="tz" value="IST-5:30" placeholder="e.g. IST-5:30">
    <label>Aura Studio Hub Host / IP</label><input type="text" name="aura" value="aura-hub.local" placeholder="aura-hub.local or 192.168.1.x">
    <div class="row"><input type="checkbox" id="aen" name="aura_en" value="1" checked><label for="aen" style="margin:0;text-transform:none;letter-spacing:0">Enable Aura Studio room sync</label></div>
    <button type="submit">Save &amp; Reboot Smart Bunny</button>
  </form>
  <div class="foot">Smart Bunny // ESP32-C3 SuperMini</div>
</div>
</body></html>)rawliteral";

static const char kSavedHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Saved</title>
<style>body{background:#07090e;color:#f1f5f9;font-family:-apple-system,sans-serif;display:flex;align-items:center;justify-content:center;min-height:100vh;text-align:center;padding:24px}h1{color:#00f2fe;margin-bottom:8px}p{color:#94a3b8}</style>
</head><body><div><h1>Saved!</h1><p>Smart Bunny is rebooting and connecting to your Wi-Fi now.</p></div></body></html>)rawliteral";

static void drawSetupScreen(const ColorTheme& th) {
    auto* cv = Gfx::canvas();
    cv->fillScreen(th.bg);
    Gfx::ring(0, 360, 119, 113, th.accent);
    Gfx::textC("SETUP MODE", SCREEN_CX, 56, 2, th.accent);
    Gfx::textC("JOIN WI-FI:", SCREEN_CX, 96, 1, th.muted);
    Gfx::pillBadge("Smart-Bunny-Setup", SCREEN_CX, 118, 1, th.surface, th.ink, th.accent2);
    Gfx::textC("OPEN IN BROWSER:", SCREEN_CX, 154, 1, th.muted);
    Gfx::textC("192.168.4.1", SCREEN_CX, 174, 2, th.accent2);
    Gfx::textC("tap btn: cancel & reboot", SCREEN_CX, 204, 1, th.muted);
    cv->flush();
}

void runSetupPortalBlocking() {
    const ColorTheme& th = getTheme(AppState.cfg.themeIndex);
    drawSetupScreen(th);

    WiFi.mode(WIFI_AP);
    WiFi.softAP("Smart-Bunny-Setup");
    delay(150);
    IPAddress apIp = WiFi.softAPIP();
    Serial.printf("[SETUP] SoftAP 'Smart-Bunny-Setup' ready at http://%s\n", apIp.toString().c_str());

    DNSServer dns;
    dns.start(53, "*", apIp);

    WebServer server(80);
    bool shouldReboot = false;
    uint32_t rebootAt = 0;

    auto servePortal = [&server]() {
        server.send(200, "text/html", kPortalHtml);
    };
    server.on("/", HTTP_GET, servePortal);
    server.on("/setup", HTTP_GET, servePortal);
    server.on("/generate_204", HTTP_GET, servePortal);
    server.on("/hotspot-detect.html", HTTP_GET, servePortal);
    server.on("/connecttest.txt", HTTP_GET, servePortal);
    server.on("/save", HTTP_POST, [&]() {
        String ssid = server.arg("ssid");
        String pass = server.arg("pass");
        String city = server.arg("city");
        String tz   = server.arg("tz");
        String aura = server.arg("aura");
        bool auraEn = server.hasArg("aura_en");
        ssid.trim(); city.trim(); tz.trim(); aura.trim();

        if (ssid.length() > 0) {
            strncpy(AppState.cfg.wifiSsid, ssid.c_str(), sizeof(AppState.cfg.wifiSsid) - 1);
            strncpy(AppState.cfg.wifiPass, pass.c_str(), sizeof(AppState.cfg.wifiPass) - 1);
            AppState.saveWifi();
        }
        if (city.length() > 0) {
            strncpy(AppState.cfg.cityName, city.c_str(), sizeof(AppState.cfg.cityName) - 1);
            AppState.cfg.weatherLat = 0.0f;
            AppState.cfg.weatherLon = 0.0f;
            AppState.saveWeatherLoc();
        }
        if (tz.length() > 0) {
            strncpy(AppState.cfg.tzInfo, tz.c_str(), sizeof(AppState.cfg.tzInfo) - 1);
            AppState.saveTz();
        }
        if (aura.length() > 0) {
            strncpy(AppState.cfg.auraHost, aura.c_str(), sizeof(AppState.cfg.auraHost) - 1);
        }
        AppState.cfg.auraEnabled = auraEn;
        AppState.saveAura();

        server.send(200, "text/html", kSavedHtml);
        Serial.printf("[SETUP] Saved SSID='%s' city='%s' aura='%s'\n",
                      AppState.cfg.wifiSsid, AppState.cfg.cityName, AppState.cfg.auraHost);
        shouldReboot = true;
        rebootAt = millis() + 1200;
    });
    server.onNotFound(servePortal);
    server.begin();

    bool released = false;
    while (true) {
        dns.processNextRequest();
        server.handleClient();
        if (shouldReboot && millis() >= rebootAt) {
            ESP.restart();
        }
        // Allow user to cancel setup by tapping the face button (after initial release)
        bool pressed = (digitalRead(FACE_BTN) == LOW || digitalRead(BOOT_BTN) == LOW);
        if (!pressed) released = true;
        else if (released) { delay(120); ESP.restart(); }
        delay(5);
    }
}
