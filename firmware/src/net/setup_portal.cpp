#include "setup_portal.h"
#include "net_manager.h"
#include "ota_manager.h"
#include "../app_state.h"
#include "../config.h"
#include "../display/gfx_primitives.h"
#include "../animation/themes.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <ArduinoJson.h>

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
p{font-size:13px;color:#94a3b8;line-height:1.45;margin-bottom:16px}
label{display:block;font-size:11px;font-weight:600;color:#cbd5e1;text-transform:uppercase;letter-spacing:.8px;margin:12px 0 6px}
input[type=text],input[type=password],select{width:100%;padding:12px 14px;background:rgba(255,255,255,.06);border:1px solid rgba(255,255,255,.14);border-radius:10px;color:#fff;font-size:14px;outline:none}
select option{background:#0f172a;color:#fff}
input:focus,select:focus{border-color:#00f2fe}
.scan{width:100%;padding:10px;background:rgba(0,242,254,.08);border:1px solid rgba(0,242,254,.28);border-radius:10px;color:#00f2fe;font-weight:600;font-size:13px;cursor:pointer;margin-bottom:6px}
.row{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:13px;color:#cbd5e1}
button.save{width:100%;margin-top:20px;padding:13px;border:none;border-radius:12px;background:linear-gradient(135deg,#00f2fe,#f59e0b);color:#07090e;font-weight:700;font-size:14px;cursor:pointer}
.foot{text-align:center;font-size:12px;color:#64748b;margin-top:16px}
.foot a{color:#00f2fe;text-decoration:none;font-weight:600}
</style>
</head>
<body>
<div class="card">
  <div class="pill">Smart Bunny Setup</div>
  <h1>Connect Your Companion</h1>
  <p>Configure Wi-Fi, live weather (zero-key Open-Meteo), timezone, and your Aura Studio room lighting hub.</p>
  <button type="button" class="scan" id="scanBtn" onclick="scanWifi()">Scan 2.4GHz Networks</button>
  <form method="POST" action="/save">
    <label>Discovered Networks</label>
    <select id="netSel" onchange="if(this.value)document.getElementById('ssid').value=this.value"><option value="">Tap scan or enter SSID below...</option></select>
    <label>Wi-Fi SSID</label><input id="ssid" type="text" name="ssid" required placeholder="Your 2.4GHz Wi-Fi name">
    <label>Wi-Fi Password</label><input type="password" name="pass" placeholder="Wi-Fi password">
    <label>City (for Live Weather)</label><input id="city" type="text" name="city" value="Hyderabad" placeholder="e.g. Hyderabad, Bengaluru, Chennai">
    <label>POSIX Timezone</label><input id="tz" type="text" name="tz" value="IST-5:30" placeholder="e.g. IST-5:30">
    <label>Aura Studio Hub Host / IP</label><input id="aura" type="text" name="aura" value="aura-hub.local" placeholder="aura-hub.local or 192.168.1.x">
    <div class="row"><input type="checkbox" id="aen" name="aura_en" value="1" checked><label for="aen" style="margin:0;text-transform:none;letter-spacing:0">Enable Aura Studio two-way sync</label></div>
    <div class="row"><input type="checkbox" id="amir" name="aura_mir" value="1"><label for="amir" style="margin:0;text-transform:none;letter-spacing:0">Mirror room colors on dark themes</label></div>
    <div class="row"><input type="checkbox" id="wxfx" name="wxfx" value="1" checked><label for="wxfx" style="margin:0;text-transform:none;letter-spacing:0">Ambient rain/snow/sun particles</label></div>
    <div class="row"><input type="checkbox" id="tch" name="touch_en" value="1"><label for="tch" style="margin:0;text-transform:none;letter-spacing:0">Touch sensor #1: Left/Top (GPIO 7)</label></div>
    <div class="row"><input type="checkbox" id="tch2" name="touch2_en" value="1"><label for="tch2" style="margin:0;text-transform:none;letter-spacing:0">Touch sensor #2: Right stereo (GPIO 20 / RX)</label></div>
    <div class="row"><input type="checkbox" id="c24h" name="c24h" value="1"><label for="c24h" style="margin:0;text-transform:none;letter-spacing:0">Use 24-hour clock</label></div>
    <button class="save" type="submit">Save &amp; Reboot Smart Bunny</button>
  </form>
  <div class="foot"><a href="/update">Wireless Firmware Update (OTA) &rarr;</a></div>
</div>
<script>
function scanWifi(){
  const b=document.getElementById('scanBtn'),s=document.getElementById('netSel');
  b.disabled=true;b.innerText='Scanning...';
  fetch('/scan').then(r=>r.json()).then(d=>{
    b.disabled=false;b.innerText='Scan 2.4GHz Networks';
    s.innerHTML='<option value="">Select network or type below...</option>';
    (d.networks||[]).forEach(n=>{
      const o=document.createElement('option');o.value=n.ssid;
      o.textContent=(n.secure?'[Lock] ':'')+n.ssid+' ('+n.rssi+' dBm)';s.appendChild(o);
    });
  }).catch(()=>{b.disabled=false;b.innerText='Scan 2.4GHz Networks';});
}
fetch('/current').then(r=>r.json()).then(c=>{
  if(c.city)document.getElementById('city').value=c.city;
  if(c.tz)document.getElementById('tz').value=c.tz;
  if(c.aura)document.getElementById('aura').value=c.aura;
  document.getElementById('aen').checked=!!c.aura_en;
  document.getElementById('amir').checked=!!c.aura_mir;
  document.getElementById('wxfx').checked=!!c.wxfx;
  document.getElementById('tch').checked=!!c.touch_en;
  document.getElementById('tch2').checked=!!c.touch2_en;
  document.getElementById('c24h').checked=!!c.c24h;
}).catch(()=>{});
</script>
</body></html>)rawliteral";

static const char kOtaHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Bunny // Web OTA</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{background:#07090e;color:#f1f5f9;font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;display:flex;align-items:center;justify-content:center;min-height:100vh;padding:20px}
.card{background:rgba(255,255,255,.04);border:1px solid rgba(255,255,255,.1);border-radius:22px;padding:30px 24px;width:100%;max-width:420px;text-align:center;box-shadow:0 24px 60px rgba(0,0,0,.6)}
.pill{display:inline-block;padding:4px 12px;background:rgba(0,242,254,.12);border:1px solid rgba(0,242,254,.3);border-radius:999px;font-size:11px;font-weight:700;letter-spacing:1.4px;color:#00f2fe;text-transform:uppercase;margin-bottom:14px}
h1{font-size:22px;margin-bottom:6px}
p{font-size:13px;color:#94a3b8;line-height:1.45;margin-bottom:20px}
.drop{border:2px dashed rgba(255,255,255,.18);border-radius:14px;padding:24px 14px;cursor:pointer;margin-bottom:16px}
.drop:hover{border-color:#00f2fe}
.fname{font-family:monospace;font-size:12px;color:#00f2fe;margin-top:8px;word-break:break-all}
input[type=file]{display:none}
button{width:100%;padding:13px;border:none;border-radius:12px;background:linear-gradient(135deg,#00f2fe,#f59e0b);color:#07090e;font-weight:700;font-size:14px;cursor:pointer}
button:disabled{opacity:.4;cursor:not-allowed}
.barbg{display:none;width:100%;height:10px;background:rgba(255,255,255,.08);border-radius:99px;overflow:hidden;margin-top:18px}
.bar{height:100%;width:0%;background:linear-gradient(90deg,#00f2fe,#10b981);transition:width .15s}
.st{margin-top:10px;font-size:13px;color:#94a3b8}
.back{display:inline-block;margin-top:18px;font-size:12px;color:#64748b;text-decoration:none}
.back:hover{color:#00f2fe}
</style>
</head>
<body>
<div class="card">
  <div class="pill">Dual-OTA Safe Rollback</div>
  <h1>Update Smart Bunny</h1>
  <p>Upload compiled <code>firmware.bin</code>. Your previous version stays protected until the new firmware boots cleanly.</p>
  <div class="drop" onclick="document.getElementById('f').click()">
    <div style="font-size:14px;font-weight:600">Tap to choose firmware.bin</div>
    <div class="fname" id="fn">No file selected</div>
  </div>
  <input id="f" type="file" accept=".bin" onchange="pick(this)">
  <button id="btn" disabled onclick="go()">Upload &amp; Flash OTA</button>
  <div class="barbg" id="bg"><div class="bar" id="bar"></div></div>
  <div class="st" id="st"></div>
  <a class="back" href="/">&larr; Back to Setup</a>
</div>
<script>
let file=null;
function pick(inp){if(inp.files&&inp.files[0]){file=inp.files[0];document.getElementById('fn').innerText=file.name+' ('+Math.round(file.size/1024)+' KB)';document.getElementById('btn').disabled=false}}
function go(){
  if(!file)return;
  const btn=document.getElementById('btn'),bg=document.getElementById('bg'),bar=document.getElementById('bar'),st=document.getElementById('st');
  btn.disabled=true;bg.style.display='block';st.innerText='Uploading... 0%';
  const fd=new FormData();fd.append('update',file);
  const xhr=new XMLHttpRequest();xhr.open('POST','/update',true);
  xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded*100/e.total);bar.style.width=p+'%';st.innerText='Flashing... '+p+'%'}};
  xhr.onload=()=>{if(xhr.status===200&&xhr.responseText.indexOf('OK')>=0){bar.style.width='100%';st.style.color='#10b981';st.innerText='Complete! Rebooting Smart Bunny...'}else{st.style.color='#ef4444';st.innerText='Failed: '+xhr.responseText;btn.disabled=false}};
  xhr.onerror=()=>{st.style.color='#00f2fe';st.innerText='Upload sent — Smart Bunny is rebooting!'};
  xhr.send(fd);
}
</script>
</body></html>)rawliteral";

static const char kSavedHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Saved</title>
<style>body{background:#07090e;color:#f1f5f9;font-family:-apple-system,sans-serif;display:flex;align-items:center;justify-content:center;min-height:100vh;text-align:center;padding:24px}h1{color:#00f2fe;margin-bottom:8px}p{color:#94a3b8}</style>
</head><body><div><h1>Saved!</h1><p>Smart Bunny is rebooting and connecting to your Wi-Fi now.</p></div></body></html>)rawliteral";

static void drawPortalScreen(const char* hdr, const char* line1, const char* line2, const ColorTheme& th) {
    auto* cv = Gfx::canvas();
    cv->fillScreen(th.bg);
    Gfx::ring(0, 360, 119, 113, th.accent);
    Gfx::textC(hdr, SCREEN_CX, 56, 2, th.accent);
    Gfx::textC(line1, SCREEN_CX, 96, 1, th.muted);
    Gfx::pillBadge(line2, SCREEN_CX, 120, 1, th.surface, th.ink, th.accent2);
    Gfx::textC("OPEN IN BROWSER:", SCREEN_CX, 154, 1, th.muted);
    Gfx::textC(line2[0] == '1' ? line2 : "192.168.4.1", SCREEN_CX, 174, 2, th.accent2);
    Gfx::textC("tap btn: cancel & reboot", SCREEN_CX, 204, 1, th.muted);
    cv->flush();
}

static void drawWebOtaProgress(uint32_t written, uint32_t total, const ColorTheme& th) {
    auto* cv = Gfx::canvas();
    cv->fillScreen(th.bg);
    float frac = (total > 0) ? (static_cast<float>(written) / static_cast<float>(total)) : 0.0f;
    Gfx::bezelProgress(frac, 119, 108, th.accent, th.track);
    Gfx::textC("WEB OTA", SCREEN_CX, 60, 2, th.accent);
    char b[24];
    if (total > 0) snprintf(b, sizeof(b), "%u%%", static_cast<unsigned>((written * 100ULL) / total));
    else snprintf(b, sizeof(b), "%u KB", static_cast<unsigned>(written / 1024U));
    Gfx::textC(b, SCREEN_CX, 116, 3, th.ink);
    Gfx::textC("DO NOT POWER OFF", SCREEN_CX, 168, 1, th.muted);
    cv->flush();
}

static void attachOtaRoutes(WebServer& server, bool& shouldReboot, uint32_t& rebootAt, const ColorTheme& th) {
    server.on("/update", HTTP_GET, [&server]() {
        server.send(200, "text/html", kOtaHtml);
    });
    server.on("/update", HTTP_POST,
        [&server, &shouldReboot, &rebootAt]() {
            bool ok = !Update.hasError();
            server.sendHeader("Connection", "close");
            server.send(200, "text/plain", ok ? "OK" : "FAIL");
            if (ok) {
                shouldReboot = true;
                rebootAt = millis() + 900;
            }
        },
        [&server, &th]() {
            static uint32_t sLastDrawnKb = 0;
            HTTPUpload& up = server.upload();
            if (up.status == UPLOAD_FILE_START) {
                sLastDrawnKb = 0;
                Serial.printf("[WEB-OTA] Start: %s\n", up.filename.c_str());
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                    Update.printError(Serial);
                }
                drawWebOtaProgress(0, up.totalSize, th);
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (Update.write(up.buf, up.currentSize) != up.currentSize) {
                    Update.printError(Serial);
                }
                uint32_t kb = static_cast<uint32_t>(up.totalSize / 1024U);
                if (kb >= sLastDrawnKb + 48U) {
                    sLastDrawnKb = kb;
                    drawWebOtaProgress(up.totalSize, server.arg("size").toInt(), th);
                }
            } else if (up.status == UPLOAD_FILE_END) {
                if (Update.end(true)) {
                    Serial.printf("[WEB-OTA] Success: %u bytes\n", static_cast<unsigned>(up.totalSize));
                    drawWebOtaProgress(100, 100, th);
                } else {
                    Update.printError(Serial);
                }
            }
        }
    );
}

static void runPortalLoop(bool useStaIfConnected, bool startOnOta) {
    Net.setOtaActive(true);
    Ota.stop();
    const ColorTheme& th = getTheme(AppState.cfg.themeIndex);
    analogWrite(TFT_BL, gammaPwm(BL_NORMAL));

    bool staMode = useStaIfConnected && (WiFi.status() == WL_CONNECTED);
    DNSServer dns;
    if (staMode) {
        String ipStr = WiFi.localIP().toString();
        MDNS.begin(SMART_BUNNY_HOSTNAME);
        drawPortalScreen("WEB OTA", "OPEN /update ON:", ipStr.c_str(), th);
        Serial.printf("[WEB-OTA] Ready at http://%s/update (or http://%s.local/update)\n",
                      ipStr.c_str(), SMART_BUNNY_HOSTNAME);
    } else {
        WiFi.mode(WIFI_AP);
        WiFi.softAP("Smart-Bunny-Setup");
        delay(150);
        IPAddress apIp = WiFi.softAPIP();
        dns.start(53, "*", apIp);
        drawPortalScreen(startOnOta ? "WEB OTA AP" : "SETUP MODE",
                         "JOIN WI-FI:",
                         "Smart-Bunny-Setup",
                         th);
        Serial.printf("[SETUP] SoftAP 'Smart-Bunny-Setup' ready at http://%s%s\n",
                      apIp.toString().c_str(), startOnOta ? "/update" : "/");
    }

    WebServer server(80);
    bool shouldReboot = false;
    uint32_t rebootAt = 0;

    auto serveRoot = [&server, startOnOta]() {
        server.send(200, "text/html", startOnOta ? kOtaHtml : kPortalHtml);
    };
    server.on("/", HTTP_GET, serveRoot);
    server.on("/setup", HTTP_GET, [&server]() { server.send(200, "text/html", kPortalHtml); });
    server.on("/generate_204", HTTP_GET, serveRoot);
    server.on("/hotspot-detect.html", HTTP_GET, serveRoot);
    server.on("/connecttest.txt", HTTP_GET, serveRoot);

    attachOtaRoutes(server, shouldReboot, rebootAt, th);

    server.on("/current", HTTP_GET, [&server]() {
        JsonDocument doc;
        doc["city"] = AppState.cfg.cityName;
        doc["tz"] = AppState.cfg.tzInfo;
        doc["aura"] = AppState.cfg.auraHost;
        doc["aura_en"] = AppState.cfg.auraEnabled;
        doc["aura_mir"] = AppState.cfg.auraMirrorTheme;
        doc["wxfx"] = AppState.cfg.weatherFx;
        doc["touch_en"] = AppState.cfg.touchEnabled;
        doc["touch2_en"] = AppState.cfg.touch2Enabled;
        doc["c24h"] = AppState.cfg.clock24h;
        String out;
        serializeJson(doc, out);
        server.send(200, "application/json", out);
    });

    server.on("/scan", HTTP_GET, [&server]() {
        int n = WiFi.scanNetworks(false, false);
        JsonDocument doc;
        JsonArray arr = doc["networks"].to<JsonArray>();
        for (int i = 0; i < n && i < 15; i++) {
            String s = WiFi.SSID(i);
            if (s.length() == 0) continue;
            JsonObject o = arr.add<JsonObject>();
            o["ssid"] = s;
            o["rssi"] = WiFi.RSSI(i);
            o["secure"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        }
        WiFi.scanDelete();
        String out;
        serializeJson(doc, out);
        server.send(200, "application/json", out);
    });

    server.on("/save", HTTP_POST, [&]() {
        String ssid = server.arg("ssid");
        String pass = server.arg("pass");
        String city = server.arg("city");
        String tz   = server.arg("tz");
        String aura = server.arg("aura");
        ssid.trim(); city.trim(); tz.trim(); aura.trim();

        if (ssid.length() > 0) {
            strncpy(AppState.cfg.wifiSsid, ssid.c_str(), sizeof(AppState.cfg.wifiSsid) - 1);
            strncpy(AppState.cfg.wifiPass, pass.c_str(), sizeof(AppState.cfg.wifiPass) - 1);
            AppState.saveWifi();
        }
        if (city.length() > 0 && strcasecmp(city.c_str(), AppState.cfg.cityName) != 0) {
            strncpy(AppState.cfg.cityName, city.c_str(), sizeof(AppState.cfg.cityName) - 1);
            AppState.cfg.cityName[sizeof(AppState.cfg.cityName) - 1] = '\0';
            if (strcasecmp(city.c_str(), "Hyderabad") == 0) {
                AppState.cfg.weatherLat = 17.4102f;
                AppState.cfg.weatherLon = 78.3586f;
            } else {
                AppState.cfg.weatherLat = 0.0f;
                AppState.cfg.weatherLon = 0.0f;
            }
            AppState.saveWeatherLoc();
        }
        if (tz.length() > 0) strncpy(AppState.cfg.tzInfo, tz.c_str(), sizeof(AppState.cfg.tzInfo) - 1);
        AppState.cfg.clock24h = server.hasArg("c24h");
        AppState.saveTz();

        if (aura.length() > 0) strncpy(AppState.cfg.auraHost, aura.c_str(), sizeof(AppState.cfg.auraHost) - 1);
        AppState.cfg.auraEnabled = server.hasArg("aura_en");
        AppState.cfg.auraMirrorTheme = server.hasArg("aura_mir");
        AppState.saveAura();

        AppState.cfg.touchEnabled = server.hasArg("touch_en");
        AppState.cfg.touch2Enabled = server.hasArg("touch2_en");
        AppState.saveTouch();

        AppState.cfg.weatherFx = server.hasArg("wxfx");
        AppState.saveNight();

        server.send(200, "text/html", kSavedHtml);
        Serial.printf("[SETUP] Saved SSID='%s' city='%s' aura='%s'\n",
                      AppState.cfg.wifiSsid, AppState.cfg.cityName, AppState.cfg.auraHost);
        shouldReboot = true;
        rebootAt = millis() + 1200;
    });
    server.onNotFound(serveRoot);
    server.begin();

    bool released = false;
    while (true) {
        if (!staMode) dns.processNextRequest();
        server.handleClient();
        if (shouldReboot && static_cast<int32_t>(millis() - rebootAt) >= 0) {
            ESP.restart();
        }
        bool pressed = (digitalRead(FACE_BTN) == LOW || digitalRead(BOOT_BTN) == LOW);
        if (!pressed) released = true;
        else if (released) { delay(120); ESP.restart(); }
        delay(5);
    }
}

void runSetupPortalBlocking() {
    runPortalLoop(false, false);
}

void runWebOtaBlocking() {
    runPortalLoop(true, true);
}
