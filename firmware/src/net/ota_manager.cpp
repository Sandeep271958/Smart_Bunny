#include "ota_manager.h"
#include "net_manager.h"
#include "../app_state.h"
#include "../config.h"
#include "../display/gfx_primitives.h"
#include "../animation/themes.h"
#include <ArduinoOTA.h>
#include <WiFi.h>
#include <esp_ota_ops.h>
#include <cstdio>

OtaManager Ota;

const char* OtaManager::activePartitionLabel() const {
    const esp_partition_t* p = esp_ota_get_running_partition();
    return p ? p->label : "unknown";
}

void OtaManager::markBootValid() {
    const esp_partition_t* running = esp_ota_get_running_partition();
    if (!running) return;
    esp_ota_img_states_t state = ESP_OTA_IMG_UNDEFINED;
    if (esp_ota_get_state_partition(running, &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY) {
        if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
            Serial.printf("[OTA] Verified new image on '%s' — rollback cancelled!\n", running->label);
        } else {
            Serial.println("[OTA] Warning: failed to mark OTA partition valid.");
        }
    }
}

void OtaManager::drawProgressScreen(uint8_t pct, const char* title, const char* subtitle, uint16_t ringC) {
    auto* cv = Gfx::canvas();
    if (!cv) return;
    const ColorTheme& th = getTheme(AppState.cfg.themeIndex);
    cv->fillScreen(th.bg);

    float frac = static_cast<float>(pct) / 100.0f;
    Gfx::bezelProgress(frac, 119, 108, ringC, th.track);
    Gfx::textC(title, SCREEN_CX, 58, 2, ringC);

    char pbuf[12];
    snprintf(pbuf, sizeof(pbuf), "%u%%", pct);
    Gfx::textC(pbuf, SCREEN_CX, 114, 4, th.ink);

    Gfx::textC(subtitle, SCREEN_CX, 166, 1, th.muted);
    Gfx::pillBadge(SMART_BUNNY_HOSTNAME ".local", SCREEN_CX, 194, 1, th.surface, th.accent, th.accent);
    cv->flush();
}

void OtaManager::begin() {
    if (_active) return;

    ArduinoOTA.setHostname(SMART_BUNNY_HOSTNAME);
    ArduinoOTA.setPort(3232);
    if (AppState.cfg.otaPass[0]) {
        ArduinoOTA.setPassword(AppState.cfg.otaPass);
    }
    ArduinoOTA.setRebootOnSuccess(false); // We show a clean 100% completion screen first

    ArduinoOTA.onStart([this]() {
        _updating = true;
        _lastPct = 255;
        Net.setOtaActive(true);
        Net.waitUntilIdle(400);
        WiFi.setSleep(false);
        analogWrite(TFT_BL, gammaPwm(BL_NORMAL));
        const char* kind = (ArduinoOTA.getCommand() == U_FLASH) ? "FIRMWARE" : "FILESYSTEM";
        Serial.printf("[OTA] Start updating %s (partition: %s)\n", kind, activePartitionLabel());
        drawProgressScreen(0, "OTA UPDATE", "DO NOT POWER OFF", getTheme(AppState.cfg.themeIndex).accent);
    });

    ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
        if (total == 0) return;
        uint8_t pct = static_cast<uint8_t>((static_cast<uint64_t>(progress) * 100ULL) / total);
        if (pct > 100) pct = 100;
        if (pct == _lastPct || (pct < 100 && _lastPct != 255 && (pct - _lastPct) < 2)) return;
        _lastPct = pct;
        char sub[28];
        snprintf(sub, sizeof(sub), "%u / %u KB", progress / 1024U, total / 1024U);
        drawProgressScreen(pct, "OTA UPDATE", sub, getTheme(AppState.cfg.themeIndex).accent);
    });

    ArduinoOTA.onEnd([this]() {
        Serial.println("[OTA] Update complete! Rebooting into new partition...");
        drawProgressScreen(100, "OTA DONE!", "REBOOTING...", getTheme(AppState.cfg.themeIndex).green);
        delay(600);
        ESP.restart();
    });

    ArduinoOTA.onError([this](ota_error_t err) {
        const char* msg = "ERROR";
        if (err == OTA_AUTH_ERROR) msg = "AUTH FAILED";
        else if (err == OTA_BEGIN_ERROR) msg = "BEGIN FAILED";
        else if (err == OTA_CONNECT_ERROR) msg = "CONNECT FAILED";
        else if (err == OTA_RECEIVE_ERROR) msg = "RECEIVE FAILED";
        else if (err == OTA_END_ERROR) msg = "END FAILED";
        Serial.printf("[OTA] Error[%u]: %s\n", static_cast<unsigned>(err), msg);
        drawProgressScreen(_lastPct == 255 ? 0 : _lastPct, "OTA FAILED", msg, getTheme(AppState.cfg.themeIndex).danger);
        delay(1800);
        _updating = false;
        WiFi.setSleep(true);
        Net.setOtaActive(false);
    });

    ArduinoOTA.begin();
    _active = true;
    Serial.printf("[OTA] Ready at %s.local:3232 (running partition: %s, auth: %s)\n",
                  SMART_BUNNY_HOSTNAME, activePartitionLabel(),
                  AppState.cfg.otaPass[0] ? "password" : "open-LAN");
}

void OtaManager::stop() {
    if (!_active) return;
    ArduinoOTA.end();
    _active = false;
    _updating = false;
}

void OtaManager::handle() {
    if (!_active) return;
    ArduinoOTA.handle();
}
