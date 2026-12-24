#pragma once

#include "../types.h"
#include "../app_state.h"
#include "../animation/eye_physics.h"

int getNumAuraScenes();
const AuraScene& getAuraScene(int idx);
int findAuraSceneById(const char* id);

// Exact preset indices for automatic Pomodoro chronobiology & night sync
int auraFocusSceneIdx();
int auraBreakSceneIdx();
int auraNightSceneIdx();
int auraRainSceneIdx();

void drawAuraScreen(
    int selectedIdx,
    AuraSubView subView,
    const AuraState& auraSnap,
    uint32_t nowMs,
    bool wifiConnected,
    const ColorTheme& th
);

void drawThemeScreen(
    uint32_t nowMs,
    uint32_t switchedAtMs,
    const EyePhysics& eyes,
    const ColorTheme& th
);
