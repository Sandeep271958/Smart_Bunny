#pragma once

#include "../types.h"

const ColorTheme& getTheme(uint8_t index);
uint16_t lerp565(uint16_t a, uint16_t b, float k);
bool parseHexColor565(const char* hex, uint16_t& out);
