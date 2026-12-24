#include "aura_ui.h"
#include "../app_state.h"
#include "../display/gfx_primitives.h"
#include "../animation/expressions.h"
#include "../animation/themes.h"
#include <cstring>
#include <cmath>

// Scene catalog matching The_Aura_Studio dashboard/app.js presets verbatim!
static const AuraScene kAuraScenes[] = {
    {
        "deep-focus", "DEEP FOCUS", true, 80, 35,
        "#00f2fe", 95, "solid", 50, 50,
        25, "cct", "#ffffff", 4500,
        rgb565(0, 242, 254)
    },
    {
        "warm-minimal", "WARM MINIMAL", true, 70, -10,
        "#f59e0b", 60, "breathe", 40, 50,
        75, "cct", "#f59e0b", 2400,
        rgb565(245, 158, 11)
    },
    {
        "cyberpunk", "CYBERPUNK", true, 85, 15,
        "#ec4899", 90, "cyberpulse", 65, 80,
        70, "rgb", "#1e40af", 4000,
        rgb565(236, 72, 153)
    },
    {
        "aurora", "AURORA DRIFT", true, 75, 0,
        "#10b981", 80, "aurora", 45, 70,
        65, "rgb", "#8b5cf6", 4000,
        rgb565(16, 185, 129)
    },
    {
        "sunset", "SUNSET", true, 85, 5,
        "#f43f5e", 85, "sunset-wave", 55, 85,
        80, "rgb", "#fb923c", 2700,
        rgb565(244, 63, 94)
    },
    {
        "cinema", "CINEMA", true, 30, 20,
        "#f59e0b", 35, "solid", 20, 30,
        15, "cct", "#ff8a12", 2000,
        rgb565(251, 146, 60)
    },
    {
        "zen-sanctuary", "KYOTO ZEN", true, 75, -5,
        "#fbcfe8", 75, "wave", 30, 45,
        60, "cct", "#ff8a12", 2000,
        rgb565(251, 207, 232)
    },
    {
        "ocean-abyss", "OCEAN ABYSS", true, 80, 20,
        "#00f2fe", 90, "soap-bubble", 50, 85,
        70, "rgb", "#0b192c", 4000,
        rgb565(56, 189, 248)
    },
    {
        "off", "ROOM OFF", false, 0, 0,
        "#000000", 0, "solid", 0, 0,
        0, "cct", "#000000", 2700,
        rgb565(100, 116, 139)
    }
};

static constexpr int kNumScenes = sizeof(kAuraScenes) / sizeof(kAuraScenes[0]);

int getNumAuraScenes() { return kNumScenes; }

const AuraScene& getAuraScene(int idx) {
    int n = kNumScenes;
    return kAuraScenes[((idx % n) + n) % n];
}

int findAuraSceneById(const char* id) {
    if (!id || !id[0]) return -1;
    for (int i = 0; i < kNumScenes; i++) {
        if (strcmp(kAuraScenes[i].id, id) == 0) return i;
    }
    return -1;
}

int auraFocusSceneIdx() { return 0; } // deep-focus
int auraBreakSceneIdx() { return 1; } // warm-minimal
int auraNightSceneIdx() { return 5; } // cinema

void drawAuraScreen(int selectedIdx, uint32_t nowMs, bool wifiConnected, const ColorTheme& th) {
    const AuraScene& sc = getAuraScene(selectedIdx);
    uint16_t scColor = sc.masterOn ? sc.swatch565 : th.muted;
    float pulse = 0.5f + 0.5f * sinf(nowMs / 500.0f);

    // Outer ambient ring colored like the selected room preset
    Gfx::ring(0, 360, 119, 110, th.track);
    if (AppState.cfg.auraEnabled) {
        Gfx::ring(270, 270 + 360.0f * (sc.masterOn ? 1.0f : 0.25f), 119, 110,
                  lerp565(scColor, th.highlight, pulse * 0.2f));
    }

    Gfx::textC("AURA STUDIO", SCREEN_CX, 46, 2, th.accent);

    // Central luminous orb previewing the room lighting scene
    int r = sc.masterOn ? static_cast<int>(30 + 4 * pulse) : 26;
    if (sc.masterOn) {
        Gfx::canvas()->fillCircle(SCREEN_CX, 108, r + 10, lerp565(th.bg, scColor, 0.25f));
        Gfx::canvas()->fillCircle(SCREEN_CX, 108, r, scColor);
        Gfx::canvas()->fillCircle(SCREEN_CX - 9, 99, 8, lerp565(scColor, th.highlight, 0.65f));
    } else {
        Gfx::canvas()->drawCircle(SCREEN_CX, 108, r, th.muted);
        Gfx::canvas()->drawCircle(SCREEN_CX, 108, r - 2, th.muted);
        Gfx::textC("OFF", SCREEN_CX, 108, 2, th.muted);
    }

    // Scene pill label
    Gfx::pillBadge(sc.label, SCREEN_CX, 160, 2, th.surface, sc.masterOn ? scColor : th.muted, scColor);

    // Sync status indicator
    if (!AppState.cfg.auraEnabled) {
        Gfx::textC("SYNC OFF (3s: enable)", SCREEN_CX, 188, 1, th.muted);
    } else if (!wifiConnected) {
        Gfx::textC("WiFi offline", SCREEN_CX, 188, 1, th.muted);
    } else if (!AppState.aura.online) {
        Gfx::textC("hub unreachable", SCREEN_CX, 188, 1, th.accent2);
    } else {
        Gfx::textC("HUB LINKED", SCREEN_CX, 188, 1, th.green);
    }

    Gfx::statusDots(SCREEN_CX, 206, kNumScenes, ((selectedIdx % kNumScenes) + kNumScenes) % kNumScenes, 11, scColor, th.muted);
}

void drawThemeScreen(uint32_t nowMs, uint32_t switchedAtMs, const EyePhysics& eyes, const ColorTheme& th) {
    float ts = (nowMs - switchedAtMs) / 1000.0f;
    Gfx::tf.scale = 1.0f - expf(-8.0f * ts) * cosf(14.0f * ts);
    Gfx::tf.cx = SCREEN_CX;
    Gfx::tf.cy = SCREEN_CY + sinf(nowMs / 500.0f) * 2.0f;
    if (Gfx::tf.scale > 0.05f) {
        drawExpression(ExprId::CHILL, nowMs / 1000.0f, eyes, th, false, 0);
    }

    Gfx::textC("THEME", SCREEN_CX, 24, 2, th.accent);
    Gfx::pillBadge(th.name, SCREEN_CX, 190, 2, th.surface, th.ink, th.accent);
    Gfx::statusDots(SCREEN_CX, 214, static_cast<int>(ThemeId::THEME_COUNT), AppState.cfg.themeIndex, 12, th.accent, th.muted);
    if (AppState.cfg.nightEnabled) {
        Gfx::textC("NIGHT AUTO", SCREEN_CX, 42, 1, th.accent2);
    }
}
