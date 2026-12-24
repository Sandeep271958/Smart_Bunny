#include "themes.h"
#include <cstdlib>
#include <cstring>

static constexpr ColorTheme kThemes[static_cast<int>(ThemeId::THEME_COUNT)] = {
    // 0: OBSIDIAN (Default - matte obsidian studio matching The Aura Studio)
    {
        "OBSIDIAN", true,
        rgb565(7, 9, 14),      // bg (#07090e)
        rgb565(240, 248, 255), // eye (crisp studio white)
        rgb565(12, 18, 28),    // eyeCore
        rgb565(0, 242, 254),   // accent (electric cyan #00f2fe)
        rgb565(245, 158, 11),  // accent2 (warm amber #f59e0b)
        rgb565(241, 245, 249), // ink
        rgb565(100, 116, 139), // muted
        rgb565(26, 33, 46),    // track
        rgb565(244, 63, 94),   // nose (coral #f43f5e)
        rgb565(236, 72, 153),  // blush (soft magenta #ec4899)
        rgb565(244, 63, 94),   // heart
        rgb565(251, 191, 36),  // gold
        rgb565(16, 185, 129),  // green (#10b981)
        rgb565(239, 68, 68),   // danger
        rgb565(56, 189, 248),  // tear
        rgb565(251, 146, 60),  // carrot
        rgb565(217, 119, 6),   // carrotDark
        rgb565(52, 211, 153),  // leaf
        rgb565(20, 25, 36),    // surface
        rgb565(255, 255, 255)  // highlight
    },
    // 1: AMBER (Warm study-desk espresso + amber glow)
    {
        "AMBER", true,
        rgb565(18, 12, 8),
        rgb565(254, 243, 199),
        rgb565(30, 18, 10),
        rgb565(251, 146, 60),
        rgb565(245, 158, 11),
        rgb565(254, 243, 199),
        rgb565(146, 112, 82),
        rgb565(46, 30, 20),
        rgb565(244, 114, 100),
        rgb565(234, 88, 12),
        rgb565(244, 63, 94),
        rgb565(252, 211, 77),
        rgb565(74, 222, 128),
        rgb565(248, 113, 113),
        rgb565(125, 211, 252),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(74, 222, 128),
        rgb565(36, 24, 16),
        rgb565(255, 251, 235)
    },
    // 2: CYBER (Synthwave neon magenta + electric cyan)
    {
        "CYBER", true,
        rgb565(5, 6, 12),
        rgb565(232, 250, 255),
        rgb565(15, 10, 30),
        rgb565(236, 72, 153),
        rgb565(0, 242, 254),
        rgb565(248, 250, 252),
        rgb565(118, 106, 158),
        rgb565(34, 22, 54),
        rgb565(236, 72, 153),
        rgb565(168, 85, 247),
        rgb565(244, 63, 94),
        rgb565(0, 242, 254),
        rgb565(52, 211, 153),
        rgb565(251, 113, 133),
        rgb565(56, 189, 248),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(52, 211, 153),
        rgb565(22, 14, 38),
        rgb565(255, 255, 255)
    },
    // 3: PINK (ESCLabs classic Bunny Buddy)
    {
        "PINK", false,
        rgb565(242, 150, 190),
        rgb565(30, 25, 35),
        rgb565(30, 25, 35),
        rgb565(190, 30, 90),
        rgb565(120, 25, 45),
        rgb565(30, 25, 35),
        rgb565(115, 78, 96),
        rgb565(216, 134, 170),
        rgb565(190, 30, 90),
        rgb565(250, 100, 145),
        rgb565(215, 15, 65),
        rgb565(255, 180, 0),
        rgb565(0, 175, 80),
        rgb565(220, 45, 55),
        rgb565(70, 165, 245),
        rgb565(255, 130, 20),
        rgb565(210, 90, 0),
        rgb565(50, 165, 65),
        rgb565(255, 232, 242),
        rgb565(255, 255, 255)
    },
    // 4: LILAC
    {
        "LILAC", false,
        rgb565(225, 210, 242),
        rgb565(34, 24, 48),
        rgb565(34, 24, 48),
        rgb565(124, 58, 237),
        rgb565(190, 30, 90),
        rgb565(34, 24, 48),
        rgb565(115, 102, 136),
        rgb565(198, 182, 218),
        rgb565(190, 30, 90),
        rgb565(244, 114, 182),
        rgb565(219, 39, 119),
        rgb565(245, 158, 11),
        rgb565(16, 165, 105),
        rgb565(225, 50, 65),
        rgb565(59, 130, 246),
        rgb565(249, 115, 22),
        rgb565(194, 65, 12),
        rgb565(34, 160, 80),
        rgb565(244, 238, 252),
        rgb565(255, 255, 255)
    },
    // 5: MINT
    {
        "MINT", false,
        rgb565(185, 235, 212),
        rgb565(18, 36, 30),
        rgb565(18, 36, 30),
        rgb565(13, 148, 136),
        rgb565(190, 30, 90),
        rgb565(18, 36, 30),
        rgb565(82, 122, 108),
        rgb565(160, 208, 186),
        rgb565(210, 55, 100),
        rgb565(245, 120, 155),
        rgb565(215, 25, 75),
        rgb565(245, 158, 11),
        rgb565(5, 150, 105),
        rgb565(225, 50, 55),
        rgb565(56, 160, 230),
        rgb565(249, 115, 22),
        rgb565(194, 65, 12),
        rgb565(22, 150, 65),
        rgb565(228, 250, 240),
        rgb565(255, 255, 255)
    },
    // 6: SKY
    {
        "SKY", false,
        rgb565(182, 218, 250),
        rgb565(20, 30, 48),
        rgb565(20, 30, 48),
        rgb565(37, 99, 235),
        rgb565(219, 39, 119),
        rgb565(20, 30, 48),
        rgb565(82, 112, 142),
        rgb565(156, 192, 226),
        rgb565(210, 55, 105),
        rgb565(248, 125, 160),
        rgb565(225, 29, 72),
        rgb565(245, 158, 11),
        rgb565(16, 165, 105),
        rgb565(225, 50, 65),
        rgb565(59, 130, 246),
        rgb565(249, 115, 22),
        rgb565(194, 65, 12),
        rgb565(22, 155, 70),
        rgb565(228, 242, 255),
        rgb565(255, 255, 255)
    },
    // 7: MONO (Crisp black & white studio monochrome)
    {
        "MONO", true,
        rgb565(0, 0, 0),
        rgb565(255, 255, 255),
        rgb565(16, 16, 16),
        rgb565(255, 255, 255),
        rgb565(160, 160, 160),
        rgb565(255, 255, 255),
        rgb565(120, 120, 120),
        rgb565(38, 38, 38),
        rgb565(255, 255, 255),
        rgb565(90, 90, 90),
        rgb565(255, 255, 255),
        rgb565(230, 230, 230),
        rgb565(255, 255, 255),
        rgb565(200, 200, 200),
        rgb565(200, 200, 200),
        rgb565(220, 220, 220),
        rgb565(130, 130, 130),
        rgb565(170, 170, 170),
        rgb565(28, 28, 28),
        rgb565(255, 255, 255)
    },
};

const ColorTheme& getTheme(uint8_t index) {
    constexpr int n = static_cast<int>(ThemeId::THEME_COUNT);
    return kThemes[index % n];
}

uint16_t lerp565(uint16_t a, uint16_t b, float k) {
    if (k <= 0.0f) return a;
    if (k >= 1.0f) return b;
    int ar = (a >> 11) & 0x1F;
    int ag = (a >> 5) & 0x3F;
    int ab = a & 0x1F;
    int br = (b >> 11) & 0x1F;
    int bg = (b >> 5) & 0x3F;
    int bb = b & 0x1F;
    return static_cast<uint16_t>(
        (static_cast<int>(ar + (br - ar) * k) << 11) |
        (static_cast<int>(ag + (bg - ag) * k) << 5) |
        static_cast<int>(ab + (bb - ab) * k)
    );
}

bool parseHexColor565(const char* hex, uint16_t& out) {
    if (!hex || hex[0] != '#' || strlen(hex) < 7) return false;
    char* end = nullptr;
    unsigned long v = strtoul(hex + 1, &end, 16);
    if (!end || end != hex + 7) return false;
    out = rgb565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
    return true;
}
