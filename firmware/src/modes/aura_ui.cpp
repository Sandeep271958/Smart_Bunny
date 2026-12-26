#include "aura_ui.h"
#include "../display/gfx_primitives.h"
#include "../animation/expressions.h"
#include "../animation/themes.h"
#include <cstdio>
#include <cstring>
#include <cmath>

// Complete 21-scene catalog matching The_Aura_Studio dashboard/app.js v3.0 verbatim
// (including independent Left & Right Philips WiZ bulb colors/modes/kelvin!)
static const AuraScene kAuraScenes[] = {
    {
        "deep-focus", "DEEP FOCUS", true, 80, 35,
        "#00f2fe", 95, "solid", 50, 50,
        25, "cct", "#ffffff", 4500,
        25, "cct", "#ffffff", 4500,
        rgb565(0, 242, 254), rgb565(245, 240, 226), rgb565(245, 240, 226)
    },
    {
        "warm-minimal", "WARM MINIMAL", true, 70, -10,
        "#f59e0b", 60, "breathe", 40, 50,
        75, "cct", "#f59e0b", 2400,
        75, "cct", "#f59e0b", 2400,
        rgb565(245, 158, 11), rgb565(255, 180, 102), rgb565(255, 180, 102)
    },
    {
        "cyberpunk", "CYBERPUNK", true, 85, 15,
        "#ec4899", 90, "cyberpulse", 65, 80,
        70, "rgb", "#1e40af", 4000,
        70, "rgb", "#1e40af", 4000,
        rgb565(236, 72, 153), rgb565(30, 64, 175), rgb565(30, 64, 175)
    },
    {
        "aurora", "AURORA DRIFT", true, 75, 0,
        "#10b981", 80, "aurora", 45, 70,
        65, "rgb", "#8b5cf6", 4000,
        65, "rgb", "#8b5cf6", 4000,
        rgb565(16, 185, 129), rgb565(139, 92, 246), rgb565(139, 92, 246)
    },
    {
        "sunset", "SUNSET", true, 85, 5,
        "#f43f5e", 85, "sunset-wave", 55, 85,
        80, "rgb", "#fb923c", 2700,
        80, "rgb", "#fb923c", 2700,
        rgb565(244, 63, 94), rgb565(251, 146, 60), rgb565(251, 146, 60)
    },
    {
        "cinema", "CINEMA", true, 30, 20,
        "#f59e0b", 35, "solid", 20, 30,
        15, "cct", "#ff8a12", 2000,
        15, "cct", "#ff8a12", 2000,
        rgb565(251, 146, 60), rgb565(255, 158, 72), rgb565(255, 158, 72)
    },
    {
        "zen-sanctuary", "KYOTO ZEN", true, 75, -5,
        "#fbcfe8", 75, "wave", 30, 45,
        60, "cct", "#ff8a12", 2000,
        60, "cct", "#ff8a12", 2000,
        rgb565(251, 207, 232), rgb565(255, 158, 72), rgb565(255, 158, 72)
    },
    {
        "grand-welcome", "WELCOME", true, 85, 10,
        "#ffc078", 85, "breathe", 35, 60,
        80, "cct", "#ffa757", 2700,
        80, "cct", "#ffa757", 2700,
        rgb565(255, 192, 120), rgb565(255, 202, 138), rgb565(255, 202, 138)
    },
    {
        "bio-spa", "BIO SPA", true, 70, -15,
        "#0d9488", 75, "shimmer", 25, 55,
        65, "cct", "#ff9b3d", 2400,
        65, "cct", "#ff9b3d", 2400,
        rgb565(13, 148, 136), rgb565(255, 180, 102), rgb565(255, 180, 102)
    },
    {
        "ocean-abyss", "OCEAN ABYSS", true, 80, 20,
        "#00f2fe", 90, "soap-bubble", 50, 85,
        70, "rgb", "#0b192c", 4000,
        70, "rgb", "#0b192c", 4000,
        rgb565(56, 189, 248), rgb565(18, 48, 86), rgb565(18, 48, 86)
    },
    {
        "nordic-twilight", "NORDIC DUSK", true, 80, 10,
        "#38bdf8", 85, "celestial-drift", 35, 65,
        50, "cct", "#ffffff", 4000,
        50, "rgb", "#1e1b4b", 4000,
        rgb565(56, 189, 248), rgb565(245, 240, 226), rgb565(62, 58, 142)
    },
    {
        "ember-candle", "EMBER HEARTH", true, 75, -5,
        "#f97316", 75, "ember-hearth", 40, 75,
        60, "cct", "#ff8a12", 1800,
        60, "cct", "#ff8a12", 2000,
        rgb565(249, 115, 22), rgb565(255, 134, 42), rgb565(255, 158, 72)
    },
    {
        "tokyo-dusk", "TOKYO DUSK", true, 85, 20,
        "#d946ef", 90, "spatial-flow", 50, 80,
        70, "rgb", "#00f2fe", 4000,
        70, "rgb", "#7c3aed", 4000,
        rgb565(217, 70, 239), rgb565(0, 242, 254), rgb565(124, 58, 237)
    },
    {
        "emerald-rainforest", "BAMBOO ZEN", true, 75, 0,
        "#10b981", 80, "wave", 30, 60,
        65, "cct", "#ff9b3d", 2400,
        65, "cct", "#ff8a12", 2200,
        rgb565(16, 185, 129), rgb565(255, 180, 102), rgb565(255, 158, 72)
    },
    {
        "maldives-biolum", "MALDIVES", true, 85, 25,
        "#14b8a6", 95, "bioluminescent-tide", 45, 85,
        65, "rgb", "#1e3a8a", 4000,
        65, "rgb", "#0f172a", 4000,
        rgb565(20, 184, 166), rgb565(30, 58, 138), rgb565(24, 42, 84)
    },
    {
        "solaris-golden", "SOLARIS 2700", true, 90, 0,
        "#fbbf24", 85, "breathe", 25, 40,
        80, "cct", "#ffa757", 2700,
        80, "cct", "#ffa757", 2700,
        rgb565(251, 191, 36), rgb565(255, 202, 138), rgb565(255, 202, 138)
    },
    {
        "supernova-core", "SUPERNOVA", true, 95, 20,
        "#f59e0b", 100, "supernova", 70, 90,
        80, "rgb", "#7c3aed", 3500,
        80, "rgb", "#ef4444", 3500,
        rgb565(245, 158, 11), rgb565(124, 58, 237), rgb565(239, 68, 68)
    },
    {
        "deep-nebula", "DEEP NEBULA", true, 85, 10,
        "#d946ef", 90, "nebula-drift", 50, 85,
        75, "rgb", "#06b6d4", 4000,
        75, "rgb", "#3b82f6", 4000,
        rgb565(217, 70, 239), rgb565(6, 182, 212), rgb565(59, 130, 246)
    },
    {
        "synthwave-80s", "SYNTHWAVE", true, 90, 15,
        "#ec4899", 95, "synthwave-grid", 65, 90,
        70, "rgb", "#00f2fe", 4000,
        70, "rgb", "#8b5cf6", 4000,
        rgb565(236, 72, 153), rgb565(0, 242, 254), rgb565(139, 92, 246)
    },
    {
        "rainy-lofi", "RAINY LO-FI", true, 65, -5,
        "#38bdf8", 70, "rain-ripples", 35, 75,
        60, "cct", "#ffa757", 2400,
        60, "cct", "#ffa757", 2400,
        rgb565(56, 189, 248), rgb565(255, 180, 102), rgb565(255, 180, 102)
    },
    {
        "off", "ROOM OFF", false, 0, 0,
        "#000000", 0, "solid", 0, 0,
        0, "cct", "#000000", 2700,
        0, "cct", "#000000", 2700,
        rgb565(100, 116, 139), rgb565(60, 70, 86), rgb565(60, 70, 86)
    }
};

static constexpr int kNumScenes = sizeof(kAuraScenes) / sizeof(kAuraScenes[0]);

int getNumAuraScenes() { return kNumScenes; }

const AuraScene& getAuraScene(int idx) {
    return kAuraScenes[((idx % kNumScenes) + kNumScenes) % kNumScenes];
}

int findAuraSceneById(const char* id) {
    if (!id || !id[0]) return -1;
    for (int i = 0; i < kNumScenes; i++) {
        if (strcmp(kAuraScenes[i].id, id) == 0) return i;
    }
    return -1;
}

int auraFocusSceneIdx() { return 0; }   // deep-focus
int auraBreakSceneIdx() { return 1; }   // warm-minimal
int auraNightSceneIdx() { return 5; }   // cinema
int auraRainSceneIdx()  { return 19; }  // rainy-lofi

static void drawSubViewTabs(AuraSubView active, uint16_t accent, uint16_t muted) {
    int count = static_cast<int>(AuraSubView::VIEW_COUNT);
    Gfx::statusDots(SCREEN_CX, 28, count, static_cast<int>(active), 11, accent, muted);
}

static void drawMiniRoomPreview(
    int cy,
    bool masterOn,
    uint16_t leftBulbC,
    uint16_t rightBulbC,
    const uint16_t* stripStops,
    int stopCount,
    uint16_t deskFallback,
    const ColorTheme& th
) {
    // Mini spatial room map matching The Aura Studio hardware layout:
    // Left WiZ bulb [index 0 edge] --- WS2812B Desk Strip --- Right WiZ bulb [index 59 edge]
    Gfx::miniBulbOrb(SCREEN_CX - 62, cy - 6, 14, masterOn, leftBulbC, th.bg, th.muted);
    Gfx::miniBulbOrb(SCREEN_CX + 62, cy - 6, 14, masterOn, rightBulbC, th.bg, th.muted);

    // Desk strip bar underneath spanning between the two corner lamps
    if (masterOn) {
        Gfx::canvas()->fillRoundRect(SCREEN_CX - 54, cy + 16, 108, 12, 6, lerp565Int(th.bg, deskFallback, 60));
        Gfx::gradientBar(SCREEN_CX - 50, cy + 18, 100, 8, 4, stripStops, stopCount, deskFallback);
    } else {
        Gfx::canvas()->drawRoundRect(SCREEN_CX - 50, cy + 18, 100, 8, 4, th.muted);
    }
}

static void drawScenesPage(int selectedIdx, const AuraState& auraSnap, uint32_t nowMs, bool wifiConnected, const ColorTheme& th) {
    int normIdx = ((selectedIdx % kNumScenes) + kNumScenes) % kNumScenes;
    const AuraScene& sc = getAuraScene(normIdx);
    uint16_t scColor = sc.masterOn ? sc.swatch565 : th.muted;
    float pulse = 0.5f + 0.5f * fastSin(nowMs * 0.0028f);

    // Bezel carousel progress arc showing position across all 21 scenes
    float frac = static_cast<float>(normIdx + 1) / static_cast<float>(kNumScenes);
    Gfx::bezelProgress(frac, 119, 111, lerp565Int(scColor, th.highlight, static_cast<uint8_t>(pulse * 45)), th.track);

    drawSubViewTabs(AuraSubView::SCENES, scColor, th.muted);
    Gfx::textC("AURA SCENES", SCREEN_CX, 46, 2, th.accent);

    // Miniature room lighting layout preview!
    uint16_t stops[3] = {sc.wlSwatch565, sc.swatch565, sc.wrSwatch565};
    drawMiniRoomPreview(98, sc.masterOn, sc.wlSwatch565, sc.wrSwatch565, stops, 3, sc.swatch565, th);

    // Scene label badge + effect/brightness meta line
    Gfx::pillBadge(sc.label, SCREEN_CX, 148, 2, th.surface, sc.masterOn ? scColor : th.muted, scColor);

    char meta[44];
    if (sc.masterOn) {
        snprintf(meta, sizeof(meta), "%.14s %u%% %d/%d", sc.deskEffect, sc.masterBri, normIdx + 1, kNumScenes);
    } else {
        snprintf(meta, sizeof(meta), "ALL LIGHTS OFF  %d/%d", normIdx + 1, kNumScenes);
    }
    Gfx::textC(meta, SCREEN_CX, 174, 1, th.muted);

    if (!AppState.cfg.auraEnabled) {
        Gfx::textC("SYNC OFF", SCREEN_CX, 192, 1, th.muted);
    } else if (!wifiConnected) {
        Gfx::textC("WiFi offline", SCREEN_CX, 192, 1, th.muted);
    } else if (!auraSnap.online) {
        Gfx::textC("hub unreachable", SCREEN_CX, 192, 1, th.accent2);
    } else if (auraSnap.wsConnected) {
        Gfx::textC("WS LIVE  2x: views", SCREEN_CX, 192, 1, th.green);
    } else {
        Gfx::textC("HTTP SYNC  2x: views", SCREEN_CX, 192, 1, th.accent);
    }
    Gfx::textC("tap: scene  3s: power", SCREEN_CX, 208, 1, th.muted);
}

static void drawBrightnessPage(const AuraState& auraSnap, const ColorTheme& th) {
    uint8_t bri = auraSnap.masterOn ? auraSnap.masterBri : 0;
    uint16_t deskC = auraSnap.hasDeskColor ? auraSnap.deskColor565 : th.accent;
    uint16_t fg = auraSnap.masterOn ? deskC : th.muted;

    Gfx::bezelProgress(static_cast<float>(bri) / 100.0f, 119, 108, fg, th.track);
    drawSubViewTabs(AuraSubView::BRIGHTNESS, th.accent, th.muted);
    Gfx::textC("BRIGHTNESS", SCREEN_CX, 50, 2, th.accent);

    // Big bold master percentage display
    char pct[12];
    snprintf(pct, sizeof(pct), "%u%%", bri);
    Gfx::textC(auraSnap.masterOn ? pct : "OFF", SCREEN_CX, 108, 4, auraSnap.masterOn ? th.ink : th.muted);

    // Visual strip dimmer bar
    int bx = SCREEN_CX - 64;
    Gfx::canvas()->fillRoundRect(bx, 146, 128, 12, 6, th.track);
    int fw = (128 * bri) / 100;
    if (fw > 4) Gfx::canvas()->fillRoundRect(bx, 146, fw, 12, 6, fg);

    Gfx::textC(auraSnap.activePreset[0] ? auraSnap.activePreset : "custom", SCREEN_CX, 174, 1, th.accent2);
    Gfx::textC("tap: +15%  2x: views", SCREEN_CX, 194, 1, th.muted);
    Gfx::textC("3s: master power", SCREEN_CX, 208, 1, th.muted);
}

static void drawContrastPage(const AuraState& auraSnap, const ColorTheme& th) {
    int8_t c = auraSnap.contrastRatio;
    if (c < -50) c = -50;
    if (c > 50) c = 50;
    uint16_t deskC = auraSnap.hasDeskColor ? auraSnap.deskColor565 : th.accent;

    Gfx::ring(0, 360, 119, 112, th.track);
    drawSubViewTabs(AuraSubView::CONTRAST, th.accent, th.muted);
    Gfx::textC("BALANCE", SCREEN_CX, 48, 2, th.accent);

    // Corner bulbs vs desk bias indicator preview
    uint8_t bulbVis = static_cast<uint8_t>(c < 0 ? 255 : (255 - c * 3));
    uint16_t wlC = lerp565Int(th.bg, auraSnap.wizLeft.color565, bulbVis);
    uint16_t wrC = lerp565Int(th.bg, auraSnap.wizRight.color565, bulbVis);
    uint16_t stops[2] = {deskC, deskC};
    drawMiniRoomPreview(92, auraSnap.masterOn, wlC, wrC, stops, 2, deskC, th);

    char val[16];
    snprintf(val, sizeof(val), "%+d", static_cast<int>(c));
    Gfx::textC(val, SCREEN_CX, 138, 3, th.ink);

    Gfx::bipolarBar(SCREEN_CX, 166, 132, 10, c, -50, 50, th.accent2, th.accent, th.track, th.highlight);
    Gfx::textC("BULBS        DESK", SCREEN_CX, 184, 1, th.muted);
    Gfx::textC("tap: step  2x: views", SCREEN_CX, 202, 1, th.muted);
}

static void drawLiveRoomPage(const AuraState& auraSnap, uint32_t nowMs, bool wifiConnected, const ColorTheme& th) {
    uint16_t deskC = auraSnap.hasDeskColor ? auraSnap.deskColor565 : th.accent;
    uint16_t ringC = (!AppState.cfg.auraEnabled || !wifiConnected || !auraSnap.online)
        ? th.muted
        : (auraSnap.masterOn ? deskC : th.muted);

    Gfx::ring(0, 360, 119, 113, ringC);
    drawSubViewTabs(AuraSubView::LIVE_ROOM, th.accent, th.muted);
    Gfx::textC("LIVE ROOM", SCREEN_CX, 44, 2, th.accent);

    // Master status line
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "%s  %u%%  C:%+d",
             auraSnap.masterOn ? "ON" : "OFF",
             auraSnap.masterBri,
             static_cast<int>(auraSnap.contrastRatio));
    Gfx::pillBadge(hdr, SCREEN_CX, 68, 1, th.surface, auraSnap.masterOn ? th.green : th.muted, ringC);

    // Desk strip card
    uint16_t fallbackStops[3] = {deskC, deskC, deskC};
    Gfx::gradientBar(SCREEN_CX - 66, 86, 132, 10, 5,
                     auraSnap.hasGradient ? auraSnap.gradientStops : fallbackStops,
                     auraSnap.hasGradient ? 4 : 3,
                     auraSnap.deskPower && auraSnap.masterOn ? deskC : th.track);
    char deskLine[40];
    snprintf(deskLine, sizeof(deskLine), "DESK %u%% %.16s", auraSnap.deskBri, auraSnap.deskEffect);
    Gfx::textC(deskLine, SCREEN_CX, 106, 1, th.ink);

    // Left & Right WiZ bulbs side by side!
    Gfx::miniBulbOrb(SCREEN_CX - 54, 134, 10, auraSnap.masterOn && auraSnap.wizLeft.power,
                     auraSnap.wizLeft.color565, th.bg, th.muted);
    Gfx::miniBulbOrb(SCREEN_CX + 54, 134, 10, auraSnap.masterOn && auraSnap.wizRight.power,
                     auraSnap.wizRight.color565, th.bg, th.muted);

    char wlLbl[16], wrLbl[16];
    if (strcmp(auraSnap.wizLeft.mode, "cct") == 0) snprintf(wlLbl, sizeof(wlLbl), "L %uK", auraSnap.wizLeft.kelvin);
    else snprintf(wlLbl, sizeof(wlLbl), "L %u%%", auraSnap.wizLeft.brightness);
    if (strcmp(auraSnap.wizRight.mode, "cct") == 0) snprintf(wrLbl, sizeof(wrLbl), "R %uK", auraSnap.wizRight.kelvin);
    else snprintf(wrLbl, sizeof(wrLbl), "R %u%%", auraSnap.wizRight.brightness);
    Gfx::textC(wlLbl, SCREEN_CX - 54, 158, 1, th.muted);
    Gfx::textC(wrLbl, SCREEN_CX + 54, 158, 1, th.muted);

    // Sync telemetry footer
    char foot[40];
    if (!AppState.cfg.auraEnabled) {
        snprintf(foot, sizeof(foot), "SYNC OFF (3s: enable)");
    } else if (!auraSnap.online) {
        snprintf(foot, sizeof(foot), "HUB OFFLINE");
    } else {
        uint32_t ageS = elapsedMs(nowMs, auraSnap.lastSyncMs) / 1000UL;
        snprintf(foot, sizeof(foot), "%s %uFPS %lus",
                 auraSnap.wsConnected ? "WS" : "HTTP",
                 auraSnap.hubFps, static_cast<unsigned long>(ageS));
    }
    Gfx::textC(foot, SCREEN_CX, 180, 1, auraSnap.wsConnected ? th.green : (auraSnap.online ? th.accent : th.accent2));
    Gfx::textC(AppState.cfg.auraMirrorTheme ? "MIRROR: ON" : "tap: mirror  3s: sync", SCREEN_CX, 200, 1, th.accent);
}

void drawAuraScreen(
    int selectedIdx,
    AuraSubView subView,
    const AuraState& auraSnap,
    uint32_t nowMs,
    bool wifiConnected,
    const ColorTheme& th
) {
    Gfx::tf.reset();
    switch (subView) {
        case AuraSubView::BRIGHTNESS:
            drawBrightnessPage(auraSnap, th);
            break;
        case AuraSubView::CONTRAST:
            drawContrastPage(auraSnap, th);
            break;
        case AuraSubView::LIVE_ROOM:
            drawLiveRoomPage(auraSnap, nowMs, wifiConnected, th);
            break;
        case AuraSubView::SCENES:
        default:
            drawScenesPage(selectedIdx, auraSnap, nowMs, wifiConnected, th);
            break;
    }
}

void drawThemeScreen(uint32_t nowMs, uint32_t switchedAtMs, const EyePhysics& eyes, const ColorTheme& th) {
    float ts = (nowMs - switchedAtMs) / 1000.0f;
    float pop = 1.0f - expf(-8.0f * ts) * fastCos(14.0f * ts);
    Gfx::tf.reset();
    Gfx::tf.scale = 0.72f + 0.28f * pop; // gentle visible bounce, never shrinks to a dot!
    Gfx::tf.scaleX = eyes.scaleX();
    Gfx::tf.scaleY = eyes.scaleY();
    Gfx::tf.setTiltRad(eyes.headTiltRad() * 0.6f);
    Gfx::tf.cy = SCREEN_CY + eyes.bobY() * 0.6f;
    drawExpression(ExprId::CHILL, nowMs / 1000.0f, eyes, th, false, 0, nullptr, false, false);

    Gfx::tf.reset();
    int count = static_cast<int>(ThemeId::THEME_COUNT);
    float frac = static_cast<float>(AppState.cfg.themeIndex + 1) / static_cast<float>(count);
    Gfx::bezelProgress(frac, 119, 113, th.accent, th.track);

    Gfx::textC("THEME", SCREEN_CX, 24, 2, th.accent);
    if (AppState.cfg.auraMirrorTheme) {
        Gfx::textC("AURA MIRROR", SCREEN_CX, 44, 1, th.green);
    } else if (AppState.cfg.nightEnabled) {
        Gfx::textC("NIGHT AUTO", SCREEN_CX, 44, 1, th.accent2);
    }

    char label[24];
    snprintf(label, sizeof(label), "%s", th.name);
    Gfx::pillBadge(label, SCREEN_CX, 188, 2, th.surface, th.ink, th.accent);
    char idxLine[36];
    snprintf(idxLine, sizeof(idxLine), "%u/%d  2x:mirror  3s:night",
             AppState.cfg.themeIndex + 1, count);
    Gfx::textC(idxLine, SCREEN_CX, 210, 1, th.muted);
}
