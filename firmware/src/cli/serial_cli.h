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
    void (*enterSetupPortal)();
};

void pollSerialCli(const CliCallbacks& cb, AppMode currentMode);
