#pragma once

#include "../types.h"
#include "../app_state.h"
#include "../animation/eye_physics.h"

void drawClockScreen(
    uint32_t nowMs,
    const struct tm& t,
    bool timeValid,
    bool wifiConnected,
    const EyePhysics& eyes,
    const ColorTheme& th
);
