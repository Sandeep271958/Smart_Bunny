#pragma once

#include "../types.h"
#include "../animation/eye_physics.h"

int getNumAuraScenes();
const AuraScene& getAuraScene(int idx);
int findAuraSceneById(const char* id);

// Returns exact scene index for Deep Focus / Warm Rest / Midnight Cinema
int auraFocusSceneIdx();
int auraBreakSceneIdx();
int auraNightSceneIdx();

void drawAuraScreen(int selectedIdx, uint32_t nowMs, bool wifiConnected, const ColorTheme& th);
void drawThemeScreen(uint32_t nowMs, uint32_t switchedAtMs, const EyePhysics& eyes, const ColorTheme& th);
