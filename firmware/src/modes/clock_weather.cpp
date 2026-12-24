#include "clock_weather.h"
#include "../display/gfx_primitives.h"
#include "../animation/expressions.h"
#include "../animation/themes.h"
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cmath>

static void formatDateUpper(const struct tm& t, char* buf, size_t n, const char* fmt) {
    strftime(buf, n, fmt, &t);
    for (char* p = buf; *p; p++) *p = static_cast<char>(toupper(*p));
}

static void drawTempRight(int x, int cy, int size, float tempC, uint16_t c) {
    char b[10];
    snprintf(b, sizeof(b), "%d", static_cast<int>(lroundf(tempC)));
    auto* cv = Gfx::canvas();
    cv->setTextSize(size);
    cv->setTextColor(c);
    cv->setCursor(x, cy - 4 * size);
    cv->print(b);
    int dx = x + static_cast<int>(strlen(b)) * 6 * size + size;
    cv->drawCircle(dx + size, cy - 3 * size, size + 1, c);
    cv->drawCircle(dx + size, cy - 3 * size, size, c);
}

static void drawClockStatusLine(bool timeValid, bool wifiConnected, const ColorTheme& th, int y) {
    if (timeValid) return;
    if (!AppState.cfg.wifiSsid[0]) {
        Gfx::textC("HOLD BOOT: SETUP WIFI", SCREEN_CX, y, 1, th.muted);
    } else if (!wifiConnected) {
        Gfx::textC("connecting WiFi...", SCREEN_CX, y, 1, th.muted);
    } else {
        Gfx::textC("syncing NTP time...", SCREEN_CX, y, 1, th.muted);
    }
}

static void drawHand(float deg, float len, float tail, float thk, uint16_t c) {
    float sx = fastSinDeg(deg), cy = -fastCosDeg(deg);
    Gfx::thickLine(-sx * tail, -cy * tail, sx * len, cy * len, thk, c);
}

static void drawTopStatusIcons(const struct tm& t, bool timeValid, const AuraState& auraSnap, const ColorTheme& th) {
    if (AppState.cfg.auraEnabled && auraSnap.online) {
        uint16_t ac = auraSnap.hasDeskColor ? auraSnap.deskColor565 : th.accent;
        Gfx::canvas()->fillCircle(84, 24, 3, auraSnap.masterOn ? ac : th.muted);
    }
    if (AppState.isNightNow(&t, timeValid)) {
        Gfx::canvas()->fillCircle(156, 24, 3, th.accent2);
    }
}

static void drawDigitalClock(
    const struct tm& t, bool ok, bool wifiConnected,
    const WeatherState& wx, const AuraState& auraSnap,
    uint32_t nowMs, const ColorTheme& th
) {
    uint16_t ringC = (AppState.cfg.auraEnabled && auraSnap.online && auraSnap.masterOn && auraSnap.hasDeskColor)
        ? auraSnap.deskColor565 : th.accent;
    Gfx::ring(0, 360, 119, 114, th.track);
    if (ok) {
        Gfx::ring(270, 270 + 6.0f * (t.tm_sec + 1), 119, 114, ringC);
    }
    drawTopStatusIcons(t, ok, auraSnap, th);

    int h = -1, m = -1;
    if (ok) {
        h = AppState.cfg.clock24h ? t.tm_hour : ((t.tm_hour + 11) % 12 + 1);
        m = t.tm_min;
    }
    // Silky pulsing colon instead of harsh binary blink!
    float pulse = 0.5f + 0.5f * fastSin(static_cast<float>(nowMs) * 0.006283f);
    uint16_t colonC = ok ? lerp565Int(th.bg, th.accent, static_cast<uint8_t>(65 + pulse * 190)) : th.ink;
    Gfx::digits4(h, m, SCREEN_CX, 84, 34, 62, 9, th.ink, true, !AppState.cfg.clock24h, colonC, true);

    if (wx.valid) {
        // Smart offset so negative/3-digit temps never collide with the weather icon
        int tempInt = static_cast<int>(lroundf(wx.tempC));
        int iconShift = (tempInt < -9 || tempInt >= 100) ? -34 : -24;
        Gfx::weatherIcon(static_cast<float>(iconShift), -62.0f, 21.0f, wx.wmoCode, wx.isDay, th);
        drawTempRight(SCREEN_CX + iconShift + 26, 56, 3, wx.tempC, th.accent2);
    }

    if (ok) {
        char dateBuf[24];
        formatDateUpper(t, dateBuf, sizeof(dateBuf), "%a %d %b");
        Gfx::textC(dateBuf, SCREEN_CX, 166, 2, th.muted);

        char foot[36];
        if (!AppState.cfg.clock24h && AppState.cfg.todayFocusCount > 0) {
            snprintf(foot, sizeof(foot), "%s  F:%u  S:%u",
                     t.tm_hour < 12 ? "AM" : "PM",
                     AppState.cfg.todayFocusCount, AppState.cfg.streakDays);
            Gfx::textC(foot, SCREEN_CX, 190, 1, th.accent);
        } else if (!AppState.cfg.clock24h) {
            Gfx::textC(t.tm_hour < 12 ? "AM" : "PM", SCREEN_CX, 190, 2, th.accent);
        } else if (AppState.cfg.todayFocusCount > 0) {
            snprintf(foot, sizeof(foot), "FOCUS %u  STREAK %ud",
                     AppState.cfg.todayFocusCount, AppState.cfg.streakDays);
            Gfx::textC(foot, SCREEN_CX, 190, 1, th.accent);
        } else if (wx.valid && wx.label[0]) {
            Gfx::textC(wx.label, SCREEN_CX, 190, 1, th.muted);
        }
    }
    if (ok && AppState.cfg.auraEnabled && auraSnap.online) {
        Gfx::textC("2x: room power", SCREEN_CX, 206, 1, th.muted);
    } else {
        drawClockStatusLine(ok, wifiConnected, th, 206);
    }
}

static void drawAnalogClock(
    const struct tm& t, bool ok, bool wifiConnected,
    const WeatherState& wx, const ColorTheme& th
) {
    // Precompute 60 clock dial tick directions once (zero trig in steady-state!)
    static bool sInit = false;
    static float sSin[60], sCos[60];
    if (!sInit) {
        for (int i = 0; i < 60; i++) {
            float deg = static_cast<float>(i * 6);
            sSin[i] = fastSinDeg(deg);
            sCos[i] = -fastCosDeg(deg);
        }
        sInit = true;
    }

    for (int i = 0; i < 60; i++) {
        bool hr = (i % 5 == 0);
        float r0 = hr ? 94.0f : 103.0f;
        Gfx::thickLine(sSin[i] * r0, sCos[i] * r0, sSin[i] * 109.0f, sCos[i] * 109.0f,
                       hr ? 4.0f : 1.5f, hr ? th.ink : th.muted);
    }
    Gfx::textC("12", 120, 40, 2, th.ink);
    Gfx::textC("3", 200, 120, 2, th.ink);
    Gfx::textC("6", 120, 200, 2, th.ink);
    Gfx::textC("9", 40, 120, 2, th.ink);

    if (ok) {
        char d[12];
        formatDateUpper(t, d, sizeof(d), "%d %b");
        Gfx::textC(d, SCREEN_CX, 72, 2, th.muted);
    }
    if (wx.valid) {
        Gfx::weatherIcon(-18, 48, 15, wx.wmoCode, wx.isDay, th);
        drawTempRight(124, 166, 2, wx.tempC, th.accent2);
    }
    if (ok) {
        float sec = static_cast<float>(t.tm_sec);
        float mn  = t.tm_min + sec / 60.0f;
        float hr  = (t.tm_hour % 12) + mn / 60.0f;
        drawHand(hr * 30.0f, 48, 8, 7, th.ink);
        drawHand(mn * 6.0f,  80, 10, 5, th.accent);
        drawHand(sec * 6.0f, 92, 16, 2, th.accent2);
        int tipX, tipY;
        Gfx::tf.map(sSin[t.tm_sec % 60] * 92.0f, sCos[t.tm_sec % 60] * 92.0f, tipX, tipY);
        Gfx::canvas()->fillCircle(tipX, tipY, 3, th.accent2);
    }
    Gfx::heart(0, 2, 14, th.nose);
    Gfx::canvas()->fillCircle(Gfx::tf.X(-2.5f), Gfx::tf.Y(-1.5f), 2, th.highlight);
    drawClockStatusLine(ok, wifiConnected, th, 206);
}

static void drawHybridBunnyClock(
    const struct tm& t, bool ok, bool wifiConnected,
    const WeatherState& wx, const AuraState& auraSnap,
    uint32_t nowMs, const EyePhysics& eyes,
    const ParticleSystem* particles, const ColorTheme& th
) {
    uint16_t ringC = (AppState.cfg.auraEnabled && auraSnap.online && auraSnap.masterOn && auraSnap.hasDeskColor)
        ? auraSnap.deskColor565 : th.accent;
    Gfx::ring(0, 360, 119, 115, th.track);
    if (ok) {
        Gfx::ring(270, 270 + 6.0f * (t.tm_sec + 1), 119, 115, ringC);
    }

    // Subtle weather/ambient particles softly drifting behind the hybrid bunny clock
    if (particles) {
        float tSec = static_cast<float>(nowMs) * 0.001f;
        for (int i = 0; i < ParticleSystem::MAX_PARTICLES; i++) {
            const Particle& p = particles->at(i);
            if (p.active && !p.foreground) Gfx::particle(p, th, tSec);
        }
    }

    int h = -1, m = -1;
    if (ok) {
        h = AppState.cfg.clock24h ? t.tm_hour : ((t.tm_hour + 11) % 12 + 1);
        m = t.tm_min;
    }
    float pulse = 0.5f + 0.5f * fastSin(static_cast<float>(nowMs) * 0.006283f);
    uint16_t colonC = ok ? lerp565Int(th.bg, th.accent, static_cast<uint8_t>(65 + pulse * 190)) : th.ink;
    Gfx::digits4(h, m, SCREEN_CX, 56, 28, 48, 7, th.ink, true, !AppState.cfg.clock24h, colonC, true);

    if (ok) {
        char d[20];
        formatDateUpper(t, d, sizeof(d), "%a %d %b");
        if (wx.valid) {
            char line[40];
            snprintf(line, sizeof(line), "%s  %dC %s",
                     d, static_cast<int>(lroundf(wx.tempC)),
                     wx.label[0] ? wx.label : "");
            Gfx::textC(line, SCREEN_CX, 122, 1, th.accent2);
        } else {
            Gfx::textC(d, SCREEN_CX, 122, 1, th.muted);
        }
    }
    drawMiniEyes(SCREEN_CX, 162, nowMs / 1000.0f, eyes, th);
    drawClockStatusLine(ok, wifiConnected, th, 206);
}

void drawClockScreen(
    uint32_t nowMs, const struct tm& t, bool timeValid,
    bool wifiConnected, const WeatherState& wx, const AuraState& auraSnap,
    const EyePhysics& eyes, const ParticleSystem* particles, const ColorTheme& th
) {
    Gfx::tf.reset();
    auto view = static_cast<ClockView>(AppState.cfg.clockView % static_cast<uint8_t>(ClockView::VIEW_COUNT));
    switch (view) {
        case ClockView::ANALOG_FACE:
            drawAnalogClock(t, timeValid, wifiConnected, wx, th);
            break;
        case ClockView::HYBRID_FACE:
            drawHybridBunnyClock(t, timeValid, wifiConnected, wx, auraSnap, nowMs, eyes, particles, th);
            break;
        case ClockView::DIGITAL_FACE:
        default:
            drawDigitalClock(t, timeValid, wifiConnected, wx, auraSnap, nowMs, th);
            break;
    }
}
