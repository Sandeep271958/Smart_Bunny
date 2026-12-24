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

static void drawTemp(int x, int cy, int size, float tempC, uint16_t c) {
    char b[8];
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
    float a = deg * 0.01745329f;
    float sx = sinf(a), cy = -cosf(a);
    Gfx::thickLine(-sx * tail, -cy * tail, sx * len, cy * len, thk, c);
}

static void drawTopStatusIcons(const struct tm& t, bool timeValid, const ColorTheme& th) {
    // Aura sync indicator dot (top-left of inner bezel)
    if (AppState.cfg.auraEnabled && AppState.aura.online) {
        uint16_t ac = AppState.aura.hasDeskColor ? AppState.aura.deskColor565 : th.accent;
        Gfx::canvas()->fillCircle(88, 28, 3, AppState.aura.masterOn ? ac : th.muted);
    }
    // Night mode tiny dot indicator
    if (AppState.isNightNow(&t, timeValid)) {
        Gfx::canvas()->fillCircle(152, 28, 3, th.accent2);
    }
}

static void drawDigitalClock(const struct tm& t, bool ok, bool wifiConnected, uint32_t nowMs, const ColorTheme& th) {
    Gfx::ring(0, 360, 119, 114, th.track);
    if (ok) {
        Gfx::ring(270, 270 + 6.0f * (t.tm_sec + 1), 119, 114, th.accent);
    }
    drawTopStatusIcons(t, ok, th);

    int h = -1, m = -1;
    if (ok) {
        h = AppState.cfg.clock24h ? t.tm_hour : ((t.tm_hour + 11) % 12 + 1);
        m = t.tm_min;
    }
    bool colonOn = ((nowMs / 500) % 2 == 0) || !ok;
    Gfx::digits4(h, m, SCREEN_CX, 84, 34, 62, 9, th.ink, colonOn, !AppState.cfg.clock24h);

    if (AppState.weather.valid) {
        Gfx::weatherIcon(-22, -62, 22, AppState.weather.wmoCode, AppState.weather.isDay, th);
        drawTemp(122, 56, 3, AppState.weather.tempC, th.accent2);
    }

    if (ok) {
        char dateBuf[24];
        formatDateUpper(t, dateBuf, sizeof(dateBuf), "%a %d %b");
        Gfx::textC(dateBuf, SCREEN_CX, 166, 2, th.muted);

        char foot[32];
        if (!AppState.cfg.clock24h && AppState.cfg.todayFocusCount > 0) {
            snprintf(foot, sizeof(foot), "%s  F:%u  S:%u",
                     t.tm_hour < 12 ? "AM" : "PM",
                     AppState.cfg.todayFocusCount, AppState.cfg.streakDays);
            Gfx::textC(foot, SCREEN_CX, 192, 1, th.accent);
        } else if (!AppState.cfg.clock24h) {
            Gfx::textC(t.tm_hour < 12 ? "AM" : "PM", SCREEN_CX, 192, 2, th.accent);
        } else if (AppState.cfg.todayFocusCount > 0) {
            snprintf(foot, sizeof(foot), "FOCUS %u  STREAK %ud",
                     AppState.cfg.todayFocusCount, AppState.cfg.streakDays);
            Gfx::textC(foot, SCREEN_CX, 192, 1, th.accent);
        }
    }
    drawClockStatusLine(ok, wifiConnected, th, 206);
}

static void drawAnalogClock(const struct tm& t, bool ok, bool wifiConnected, const ColorTheme& th) {
    for (int i = 0; i < 60; i++) {
        float a = i * 6.0f * 0.01745329f;
        float sx = sinf(a), cy = -cosf(a);
        bool hr = (i % 5 == 0);
        float r0 = hr ? 94.0f : 103.0f;
        Gfx::thickLine(sx * r0, cy * r0, sx * 109.0f, cy * 109.0f,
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
    if (AppState.weather.valid) {
        Gfx::weatherIcon(-16, 48, 15, AppState.weather.wmoCode, AppState.weather.isDay, th);
        drawTemp(126, 166, 2, AppState.weather.tempC, th.accent2);
    }
    if (ok) {
        float sec = static_cast<float>(t.tm_sec);
        float mn  = t.tm_min + sec / 60.0f;
        float hr  = (t.tm_hour % 12) + mn / 60.0f;
        drawHand(hr * 30.0f, 48, 8, 7, th.ink);
        drawHand(mn * 6.0f,  80, 10, 5, th.accent);
        drawHand(sec * 6.0f, 92, 16, 2, th.accent2);
        float a = sec * 6.0f * 0.01745329f;
        Gfx::canvas()->fillCircle(Gfx::tf.X(sinf(a) * 92), Gfx::tf.Y(-cosf(a) * 92), 3, th.accent2);
    }
    Gfx::heart(0, 2, 14, th.nose);
    Gfx::canvas()->fillCircle(Gfx::tf.X(-2.5f), Gfx::tf.Y(-1.5f), 2, th.highlight);
    drawClockStatusLine(ok, wifiConnected, th, 206);
}

static void drawHybridBunnyClock(const struct tm& t, bool ok, bool wifiConnected, uint32_t nowMs, const EyePhysics& eyes, const ColorTheme& th) {
    Gfx::ring(0, 360, 119, 115, th.track);
    if (ok) {
        Gfx::ring(270, 270 + 6.0f * (t.tm_sec + 1), 119, 115,
                  (AppState.aura.online && AppState.aura.hasDeskColor) ? AppState.aura.deskColor565 : th.accent);
    }
    int h = -1, m = -1;
    if (ok) {
        h = AppState.cfg.clock24h ? t.tm_hour : ((t.tm_hour + 11) % 12 + 1);
        m = t.tm_min;
    }
    bool colonOn = ((nowMs / 500) % 2 == 0) || !ok;
    Gfx::digits4(h, m, SCREEN_CX, 56, 28, 48, 7, th.ink, colonOn, !AppState.cfg.clock24h);

    if (ok) {
        char d[20];
        formatDateUpper(t, d, sizeof(d), "%a %d %b");
        if (AppState.weather.valid) {
            char line[32];
            snprintf(line, sizeof(line), "%s  %dC", d, static_cast<int>(lroundf(AppState.weather.tempC)));
            Gfx::textC(line, SCREEN_CX, 122, 1, th.accent2);
        } else {
            Gfx::textC(d, SCREEN_CX, 122, 1, th.muted);
        }
    }
    // Cute reactive physics eyes peeking below the clock!
    drawMiniEyes(SCREEN_CX, 162, nowMs / 1000.0f, eyes, th);
    drawClockStatusLine(ok, wifiConnected, th, 206);
}

void drawClockScreen(
    uint32_t nowMs, const struct tm& t, bool timeValid,
    bool wifiConnected, const EyePhysics& eyes, const ColorTheme& th
) {
    Gfx::tf.scale = 1.0f;
    Gfx::tf.cx = SCREEN_CX;
    Gfx::tf.cy = SCREEN_CY;

    auto view = static_cast<ClockView>(AppState.cfg.clockView % static_cast<uint8_t>(ClockView::VIEW_COUNT));
    switch (view) {
        case ClockView::ANALOG_FACE:
            drawAnalogClock(t, timeValid, wifiConnected, th);
            break;
        case ClockView::HYBRID_FACE:
            drawHybridBunnyClock(t, timeValid, wifiConnected, nowMs, eyes, th);
            break;
        case ClockView::DIGITAL_FACE:
        default:
            drawDigitalClock(t, timeValid, wifiConnected, nowMs, th);
            break;
    }
}
