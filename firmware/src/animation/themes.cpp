#include "themes.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

static constexpr ColorTheme kThemes[static_cast<int>(ThemeId::THEME_COUNT)] = {
    // 0: OBSIDIAN (Default - matte obsidian studio matching The Aura Studio)
    {
        "OBSIDIAN", true,
        rgb565(7, 9, 14),      // bg (#07090e)
        rgb565(240, 248, 255), // eye (crisp studio white)
        rgb565(10, 16, 26),    // eyeCore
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
        rgb565(255, 255, 255), // highlight
        rgb565(0, 168, 214),   // irisLo
        rgb565(120, 252, 255), // irisHi
        rgb565(0, 110, 135)    // glow
    },
    // 1: AMBER (Warm espresso study desk + 2400K tungsten)
    {
        "AMBER", true,
        rgb565(18, 12, 8),
        rgb565(254, 243, 199),
        rgb565(28, 16, 8),
        rgb565(251, 146, 60),
        rgb565(245, 158, 11),
        rgb565(254, 243, 199),
        rgb565(152, 116, 84),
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
        rgb565(255, 251, 235),
        rgb565(214, 108, 30),
        rgb565(254, 215, 120),
        rgb565(120, 62, 18)
    },
    // 2: CYBER (Synthwave neon magenta + electric cyan)
    {
        "CYBER", true,
        rgb565(5, 6, 12),
        rgb565(236, 250, 255),
        rgb565(14, 8, 28),
        rgb565(236, 72, 153),
        rgb565(0, 242, 254),
        rgb565(248, 250, 252),
        rgb565(124, 110, 168),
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
        rgb565(255, 255, 255),
        rgb565(180, 32, 122),
        rgb565(250, 150, 218),
        rgb565(110, 24, 96)
    },
    // 3: PINK (Soft pastel rose bunny palette)
    {
        "PINK", false,
        rgb565(242, 150, 190),
        rgb565(30, 25, 35),
        rgb565(30, 25, 35),
        rgb565(190, 30, 90),
        rgb565(120, 25, 45),
        rgb565(30, 25, 35),
        rgb565(115, 72, 92),
        rgb565(216, 134, 170),
        rgb565(190, 30, 90),
        rgb565(250, 100, 145),
        rgb565(215, 15, 65),
        rgb565(255, 180, 0),
        rgb565(0, 165, 75),
        rgb565(220, 45, 55),
        rgb565(70, 165, 245),
        rgb565(255, 130, 20),
        rgb565(210, 90, 0),
        rgb565(50, 165, 65),
        rgb565(255, 232, 242),
        rgb565(255, 255, 255),
        rgb565(160, 24, 78),
        rgb565(235, 90, 145),
        rgb565(225, 118, 162)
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
        rgb565(106, 92, 128),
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
        rgb565(255, 255, 255),
        rgb565(98, 42, 200),
        rgb565(180, 132, 248),
        rgb565(188, 166, 220)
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
        rgb565(68, 110, 96),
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
        rgb565(255, 255, 255),
        rgb565(10, 120, 108),
        rgb565(80, 210, 188),
        rgb565(138, 208, 182)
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
        rgb565(72, 102, 134),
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
        rgb565(255, 255, 255),
        rgb565(26, 76, 198),
        rgb565(112, 168, 252),
        rgb565(142, 186, 230)
    },
    // 7: MONO (Pure OLED crisp black & white)
    {
        "MONO", true,
        rgb565(0, 0, 0),
        rgb565(255, 255, 255),
        rgb565(16, 16, 16),
        rgb565(255, 255, 255),
        rgb565(170, 170, 170),
        rgb565(255, 255, 255),
        rgb565(128, 128, 128),
        rgb565(38, 38, 38),
        rgb565(255, 255, 255),
        rgb565(110, 110, 110),
        rgb565(255, 255, 255),
        rgb565(235, 235, 235),
        rgb565(255, 255, 255),
        rgb565(205, 205, 205),
        rgb565(210, 210, 210),
        rgb565(225, 225, 225),
        rgb565(140, 140, 140),
        rgb565(180, 180, 180),
        rgb565(28, 28, 28),
        rgb565(255, 255, 255),
        rgb565(145, 145, 145),
        rgb565(255, 255, 255),
        rgb565(75, 75, 75)
    },
    // 8: AURORA (Deep pine + northern emerald + soft violet)
    {
        "AURORA", true,
        rgb565(6, 17, 16),
        rgb565(236, 253, 245),
        rgb565(8, 22, 20),
        rgb565(16, 185, 129),
        rgb565(168, 85, 247),
        rgb565(236, 253, 245),
        rgb565(94, 134, 124),
        rgb565(18, 42, 38),
        rgb565(244, 114, 182),
        rgb565(168, 85, 247),
        rgb565(244, 63, 94),
        rgb565(167, 243, 208),
        rgb565(52, 211, 153),
        rgb565(248, 113, 113),
        rgb565(56, 189, 248),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(110, 231, 183),
        rgb565(14, 34, 32),
        rgb565(255, 255, 255),
        rgb565(10, 128, 92),
        rgb565(110, 238, 192),
        rgb565(12, 86, 66)
    },
    // 9: SAKURA (Velvet plum + Kyoto cherry blossom + warm rose)
    {
        "SAKURA", true,
        rgb565(22, 10, 18),
        rgb565(255, 241, 247),
        rgb565(28, 12, 24),
        rgb565(249, 168, 212),
        rgb565(244, 114, 182),
        rgb565(255, 241, 247),
        rgb565(156, 112, 138),
        rgb565(50, 26, 42),
        rgb565(251, 113, 133),
        rgb565(244, 114, 182),
        rgb565(244, 63, 94),
        rgb565(253, 224, 71),
        rgb565(110, 231, 183),
        rgb565(251, 113, 133),
        rgb565(125, 211, 252),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(134, 239, 172),
        rgb565(40, 20, 34),
        rgb565(255, 255, 255),
        rgb565(214, 96, 152),
        rgb565(254, 215, 234),
        rgb565(122, 46, 86)
    },
    // 10: OCEAN (Abyssal navy + bioluminescent teal + sky)
    {
        "OCEAN", true,
        rgb565(5, 12, 24),
        rgb565(224, 247, 250),
        rgb565(8, 18, 36),
        rgb565(45, 212, 191),
        rgb565(56, 189, 248),
        rgb565(224, 242, 254),
        rgb565(94, 126, 158),
        rgb565(18, 34, 58),
        rgb565(251, 113, 133),
        rgb565(56, 189, 248),
        rgb565(244, 63, 94),
        rgb565(125, 211, 252),
        rgb565(45, 212, 191),
        rgb565(248, 113, 113),
        rgb565(125, 211, 252),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(45, 212, 191),
        rgb565(14, 26, 46),
        rgb565(255, 255, 255),
        rgb565(16, 138, 156),
        rgb565(140, 244, 238),
        rgb565(16, 78, 108)
    },
    // 11: SUNSET (Dusk wine + horizon coral + warm apricot)
    {
        "SUNSET", true,
        rgb565(22, 8, 14),
        rgb565(255, 245, 238),
        rgb565(30, 12, 18),
        rgb565(244, 63, 94),
        rgb565(251, 146, 60),
        rgb565(255, 241, 232),
        rgb565(164, 106, 118),
        rgb565(54, 22, 32),
        rgb565(251, 113, 133),
        rgb565(251, 146, 60),
        rgb565(244, 63, 94),
        rgb565(253, 186, 116),
        rgb565(74, 222, 128),
        rgb565(251, 113, 133),
        rgb565(125, 211, 252),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(74, 222, 128),
        rgb565(44, 18, 28),
        rgb565(255, 251, 245),
        rgb565(190, 38, 72),
        rgb565(254, 168, 138),
        rgb565(124, 34, 52)
    },
    // 12: MATCHA (Dark forest sage + creamy matcha + warm oat)
    {
        "MATCHA", true,
        rgb565(12, 20, 16),
        rgb565(245, 249, 238),
        rgb565(16, 26, 20),
        rgb565(167, 243, 208),
        rgb565(253, 230, 138),
        rgb565(245, 249, 238),
        rgb565(116, 138, 124),
        rgb565(28, 44, 36),
        rgb565(244, 114, 128),
        rgb565(251, 146, 120),
        rgb565(244, 63, 94),
        rgb565(253, 230, 138),
        rgb565(134, 239, 172),
        rgb565(248, 113, 113),
        rgb565(125, 211, 252),
        rgb565(251, 146, 60),
        rgb565(194, 65, 12),
        rgb565(134, 239, 172),
        rgb565(24, 38, 30),
        rgb565(255, 255, 248),
        rgb565(94, 178, 136),
        rgb565(220, 252, 231),
        rgb565(56, 98, 76)
    }
};

const ColorTheme& getTheme(uint8_t index) {
    constexpr int n = static_cast<int>(ThemeId::THEME_COUNT);
    return kThemes[index % n];
}

uint16_t lerp565(uint16_t a, uint16_t b, float k) {
    if (k <= 0.0f) return a;
    if (k >= 1.0f) return b;
    return lerp565Int(a, b, static_cast<uint8_t>(k * 255.0f + 0.5f));
}

bool parseHexColor565(const char* hex, uint16_t& out) {
    if (!hex || hex[0] != '#' || strlen(hex) < 7) return false;
    char* end = nullptr;
    unsigned long v = strtoul(hex + 1, &end, 16);
    if (!end || end != hex + 7) return false;
    out = rgb565((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF);
    return true;
}

ColorTheme lerpTheme(const ColorTheme& a, const ColorTheme& b, float k) {
    if (k <= 0.0f) return a;
    if (k >= 1.0f) return b;
    uint8_t alpha = static_cast<uint8_t>(k * 255.0f + 0.5f);
    ColorTheme out = (k < 0.5f) ? a : b;
    out.bg         = lerp565Int(a.bg, b.bg, alpha);
    out.eye        = lerp565Int(a.eye, b.eye, alpha);
    out.eyeCore    = lerp565Int(a.eyeCore, b.eyeCore, alpha);
    out.accent     = lerp565Int(a.accent, b.accent, alpha);
    out.accent2    = lerp565Int(a.accent2, b.accent2, alpha);
    out.ink        = lerp565Int(a.ink, b.ink, alpha);
    out.muted      = lerp565Int(a.muted, b.muted, alpha);
    out.track      = lerp565Int(a.track, b.track, alpha);
    out.nose       = lerp565Int(a.nose, b.nose, alpha);
    out.blush      = lerp565Int(a.blush, b.blush, alpha);
    out.heart      = lerp565Int(a.heart, b.heart, alpha);
    out.gold       = lerp565Int(a.gold, b.gold, alpha);
    out.green      = lerp565Int(a.green, b.green, alpha);
    out.danger     = lerp565Int(a.danger, b.danger, alpha);
    out.tear       = lerp565Int(a.tear, b.tear, alpha);
    out.carrot     = lerp565Int(a.carrot, b.carrot, alpha);
    out.carrotDark = lerp565Int(a.carrotDark, b.carrotDark, alpha);
    out.leaf       = lerp565Int(a.leaf, b.leaf, alpha);
    out.surface    = lerp565Int(a.surface, b.surface, alpha);
    out.highlight  = lerp565Int(a.highlight, b.highlight, alpha);
    out.irisLo     = lerp565Int(a.irisLo, b.irisLo, alpha);
    out.irisHi     = lerp565Int(a.irisHi, b.irisHi, alpha);
    out.glow       = lerp565Int(a.glow, b.glow, alpha);
    return out;
}

ColorTheme buildAuraMirrorTheme(
    const ColorTheme& base,
    uint16_t deskColor565,
    uint16_t bulbColor565,
    uint8_t masterBri,
    bool masterOn
) {
    ColorTheme out = base;
    if (!base.darkBg) return out; // Preserve authentic pastel themes untouched
    if (!masterOn || masterBri == 0) {
        out.accent = lerp565Int(base.muted, base.accent, 60);
        out.irisLo = lerp565Int(base.bg, base.accent, 110);
        out.irisHi = lerp565Int(base.muted, base.eye, 90);
        out.glow   = lerp565Int(base.bg, base.muted, 40);
        return out;
    }
    uint8_t strength = static_cast<uint8_t>(110 + (masterBri * 145) / 100);
    out.accent  = lerp565Int(base.accent, deskColor565, 220);
    out.accent2 = lerp565Int(base.accent2, bulbColor565, 190);
    out.irisLo  = lerp565Int(base.bg, deskColor565, 185);
    out.irisHi  = lerp565Int(deskColor565, base.highlight, 130);
    out.glow    = lerp565Int(base.bg, deskColor565, static_cast<uint8_t>(strength / 2));
    out.bg      = lerp565Int(base.bg, deskColor565, 12); // whisper of room ambient wash on bezel
    return out;
}

static float srgbToLinear(float c) {
    return (c <= 0.04045f) ? (c / 12.92f) : powf((c + 0.055f) / 1.055f, 2.4f);
}

static float relLuminance(uint16_t c) {
    uint8_t r, g, b;
    rgb565ToRgb8(c, r, g, b);
    return 0.2126f * srgbToLinear(r / 255.0f) +
           0.7152f * srgbToLinear(g / 255.0f) +
           0.0722f * srgbToLinear(b / 255.0f);
}

float computeContrastRatio(uint16_t fg, uint16_t bg) {
    float l1 = relLuminance(fg);
    float l2 = relLuminance(bg);
    if (l1 < l2) { float t = l1; l1 = l2; l2 = t; }
    return (l1 + 0.05f) / (l2 + 0.05f);
}
