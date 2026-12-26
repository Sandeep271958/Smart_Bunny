#pragma once

#include "../types.h"

struct CliCallbacks {
    void (*setMode)(AppMode m);
    void (*setExpr)(int idx, bool save);
    void (*setTheme)(int idx, bool save);
    void (*pushAuraScene)(int sceneIdx);
    void (*triggerPet)();
    void (*triggerBoop)();
    void (*triggerYawn)();
    void (*triggerHug)();
    void (*enterSetupPortal)();
    void (*enterWebOta)();
};

void pollSerialCli(const CliCallbacks& cb, AppMode currentMode);
