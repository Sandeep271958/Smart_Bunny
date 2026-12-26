#pragma once

#include <stdint.h>

class OtaManager {
public:
    // Start mDNS-advertised ArduinoOTA (port 3232, smart-bunny.local).
    // Safe to call once Wi-Fi STA is connected.
    void begin();
    void stop();
    void handle();

    bool isActive() const { return _active; }
    bool isUpdating() const { return _updating; }
    const char* activePartitionLabel() const;

    // Rollback protection: mark running OTA image valid once setup & display succeed.
    static void markBootValid();

private:
    bool _active = false;
    bool _updating = false;
    uint8_t _lastPct = 255;

    void drawProgressScreen(uint8_t pct, const char* title, const char* subtitle, uint16_t ringC);
};

extern OtaManager Ota;
