#include "expressions.h"
#include "themes.h"
#include "../display/gfx_primitives.h"
#include <cmath>

static constexpr float EX = 48.0f;
static constexpr float EY = -12.0f;
static constexpr float NY = 24.0f;
static constexpr float MY = 36.0f;

static const char* kExprNames[static_cast<int>(ExprId::EXPR_COUNT)] = {
    "CHILL", "HAPPY", "LAUGH", "LOVE", "WINK",
    "CURIOUS", "SURPRISED", "STARSTRUCK", "SLEEPY", "SHY",
    "ANGRY", "DIZZY", "SUSPICIOUS", "SAD",
    "DEEP FOCUS", "LATE NIGHT", "CAFFEINE", "VICTORY", "CARROT",
    "YAWN", "BOOP!", "COZY", "RAINY", "VIBING"
};

const char* exprName(ExprId id) {
    int i = static_cast<int>(id);
    if (i < 0 || i >= static_cast<int>(ExprId::EXPR_COUNT)) return "CHILL";
    return kExprNames[i];
}

bool exprUsesCaffeinePhysics(ExprId id) {
    return id == ExprId::CAFFEINE;
}

bool exprAllowsSaccades(ExprId id) {
    return getMoodProfile(id).allowSaccades;
}

// ---------- Organic Hybrid Bunny-Bot Facial Parts ----------

static void drawForeheadCrown(const ColorTheme& th, const EyePhysics& eyes, uint16_t accentC, bool auraOnline, bool hasWifi) {
    float ox = eyes.crownLagX();
    float oy = eyes.crownLagY();
    if (th.darkBg) {
        // Minimal luminous studio status gem on forehead with subtle lag inertia
        uint16_t gemC = auraOnline ? accentC : (hasWifi ? th.accent : th.muted);
        Gfx::twinkle(ox, -68.0f + oy, 5.5f, gemC);
        int lx, ly, rx, ry;
        Gfx::tf.map(-13.0f + ox * 0.6f, -63.0f + oy * 0.7f, lx, ly);
        Gfx::tf.map( 13.0f + ox * 0.6f, -63.0f + oy * 0.7f, rx, ry);
        Gfx::canvas()->fillCircle(lx, ly, Gfx::tf.L(2.1f), hasWifi ? lerp565Int(th.muted, accentC, 90) : th.muted);
        Gfx::canvas()->fillCircle(rx, ry, Gfx::tf.L(2.1f), auraOnline ? lerp565Int(th.muted, accentC, 120) : th.muted);
    } else {
        const float d[5][2] = {{0, -60}, {-7, -70}, {7, -70}, {-4, -80}, {4, -80}};
        for (const auto& p : d) {
            int px, py;
            Gfx::tf.map(p[0] + ox * 0.5f, p[1] + oy * 0.5f, px, py);
            Gfx::canvas()->fillCircle(px, py, Gfx::tf.L(2.8f), th.highlight);
        }
    }
}

static void drawBlush(const ColorTheme& th, float k, uint16_t c, bool showLines = false) {
    if (k < 0.1f) return;
    int lx, ly, rx, ry;
    Gfx::tf.map(-70.0f, 16.0f, lx, ly);
    Gfx::tf.map( 70.0f, 16.0f, rx, ry);
    if (th.darkBg) {
        // Soft dual-layer warm cheek glow (outer whisper + inner bloom)
        uint16_t outer = lerp565Int(th.bg, c, 54);
        uint16_t inner = lerp565Int(th.bg, c, 108);
        Gfx::canvas()->fillEllipse(lx, ly, Gfx::tf.LX(20.0f * k), Gfx::tf.LY(9.5f * k), outer);
        Gfx::canvas()->fillEllipse(rx, ry, Gfx::tf.LX(20.0f * k), Gfx::tf.LY(9.5f * k), outer);
        Gfx::canvas()->fillEllipse(lx, ly, Gfx::tf.LX(12.5f * k), Gfx::tf.LY(5.5f * k), inner);
        Gfx::canvas()->fillEllipse(rx, ry, Gfx::tf.LX(12.5f * k), Gfx::tf.LY(5.5f * k), inner);
    } else {
        Gfx::canvas()->fillEllipse(lx, ly, Gfx::tf.LX(17.0f * k), Gfx::tf.LY(9.0f * k), c);
        Gfx::canvas()->fillEllipse(rx, ry, Gfx::tf.LX(17.0f * k), Gfx::tf.LY(9.0f * k), c);
    }
    if (showLines || k > 1.24f) {
        uint16_t lc = th.darkBg ? lerp565Int(th.bg, th.highlight, 120) : th.highlight;
        for (int i = -1; i <= 1; i++) {
            float dx = i * 6.0f;
            Gfx::thickLine(-70.0f + dx, 13.0f, -73.0f + dx, 20.0f, 1.8f, lc);
            Gfx::thickLine( 70.0f + dx, 13.0f,  67.0f + dx, 20.0f, 1.8f, lc);
        }
    }
}

static void drawWhiskers(const ColorTheme& th, const EyePhysics& eyes, float extraSpread = 0.0f, float wig = 0.0f) {
    uint16_t wc = th.darkBg ? lerp565Int(th.bg, th.muted, 175) : th.ink;
    float thk = th.darkBg ? 1.9f : 2.3f;
    float spread = eyes.whiskerSpread() + extraSpread;
    float lagY = eyes.whiskerLagY();
    float tw = eyes.noseTwitch();

    if (th.darkBg) {
        // Organic curved 2-whisker minimalist bunny silhouette with slight upward/downward arch!
        for (int i = 0; i < 2; i++) {
            float off = (i == 0) ? -5.0f : 6.0f;
            float y0 = NY + 4.0f + off;
            float yMid = y0 + (i == 0 ? -3.0f : 1.0f) + lagY * 0.5f + tw * 0.4f;
            float y1 = NY + 1.0f + off * 1.95f + (i == 0 ? -spread : spread) * 0.55f + wig + tw + lagY;
            Gfx::bezierQuad(-74.0f, y0, -86.0f, yMid, -100.0f, y1, thk, wc, 4);
            Gfx::bezierQuad( 74.0f, y0,  86.0f, yMid,  100.0f, y1, thk, wc, 4);
        }
    } else {
        for (int i = -1; i <= 1; i++) {
            float y0 = NY + 6.0f + i * 8.0f;
            float y1 = NY + 2.0f + i * (15.0f + spread * 0.6f) + wig + tw + lagY;
            float yMid = 0.5f * (y0 + y1) - 1.5f;
            Gfx::bezierQuad(-64.0f, y0, -84.0f, yMid, -102.0f, y1, thk, wc, 4);
            Gfx::bezierQuad( 64.0f, y0,  84.0f, yMid,  102.0f, y1, thk, wc, 4);
        }
    }
}

static void drawNose(const ColorTheme& th, const EyePhysics& eyes, float extraY = 0.0f) {
    float tw = eyes.noseTwitch();
    float flare = 1.0f + eyes.noseFlare();
    float ny = NY + tw + extraY;
    // Soft shadow under nose on dark themes
    Gfx::heartFlare(0.0f, ny, 14.0f, flare, th.nose);
    int sx, sy;
    Gfx::tf.map(-2.8f, ny - 2.6f, sx, sy);
    Gfx::canvas()->fillCircle(sx, sy, Gfx::tf.L(1.8f), th.highlight);
}

static void drawBase(
    const ColorTheme& th, const EyePhysics& eyes, uint16_t accentC,
    bool auraOnline, bool hasWifi,
    float blushMult = 1.0f, float spread = 0.0f, float wig = 0.0f, bool blushLines = false
) {
    drawForeheadCrown(th, eyes, accentC, auraOnline, hasWifi);
    drawBlush(th, eyes.blushLevel() * blushMult, th.blush, blushLines);
    drawWhiskers(th, eyes, spread, wig);
    drawNose(th, eyes);
}

static void drawBunnyTeeth(const ColorTheme& th, float y, float h = 4.8f) {
    // Signature tiny innocent rabbit front teeth!
    Gfx::fillRoundBox(-2.8f, y + h * 0.5f, 4.6f, h, 1.4f, th.highlight);
    Gfx::fillRoundBox( 2.8f, y + h * 0.5f, 4.6f, h, 1.4f, th.highlight);
}

static void drawMouthW(const ColorTheme& th, float twitch, float y = MY) {
    uint16_t mc = th.darkBg ? lerp565Int(th.eye, th.muted, 65) : th.ink;
    Gfx::thickLine(0, NY + 5.0f + twitch, 0, y, 2.2f, mc);
    Gfx::arcR(-6.8f, y, 6.8f, 2.3f, 0, 180, mc);
    Gfx::arcR( 6.8f, y, 6.8f, 2.3f, 0, 180, mc);
}

static void drawMouthOpen(const ColorTheme& th, float twitch, float r, bool showTeeth = true, float y = MY) {
    uint16_t mc = th.darkBg ? th.eye : th.ink;
    uint16_t inside = th.darkBg ? rgb565(120, 26, 52) : rgb565(120, 25, 45);
    uint16_t tongue = th.darkBg ? th.blush : rgb565(255, 185, 205);
    Gfx::thickLine(0, NY + 5.0f + twitch, 0, y, 2.2f, mc);
    Gfx::arcR(0, y, r, r, 0, 180, inside);
    int tx, ty;
    Gfx::tf.map(0, y + r * 0.62f, tx, ty);
    Gfx::canvas()->fillEllipse(tx, ty, Gfx::tf.LX(r * 0.50f), Gfx::tf.LY(r * 0.28f), tongue);
    if (showTeeth) drawBunnyTeeth(th, y + 0.5f, r * 0.34f);
}

static void drawMouthYawn(const ColorTheme& th, float twitch, float open01) {
    float r = 4.5f + open01 * 11.5f;
    uint16_t mc = th.darkBg ? th.eye : th.ink;
    uint16_t inside = rgb565(105, 24, 48);
    Gfx::thickLine(0, NY + 5.0f + twitch, 0, MY - 1.0f, 2.0f, mc);
    int ox, oy, tx, ty;
    Gfx::tf.map(0, MY + 8.0f, ox, oy);
    Gfx::canvas()->fillEllipse(ox, oy, Gfx::tf.LX(r * 0.85f), Gfx::tf.LY(r * 1.15f), inside);
    Gfx::tf.map(0, MY + 8.0f + r * 0.55f, tx, ty);
    Gfx::canvas()->fillEllipse(tx, ty, Gfx::tf.LX(r * 0.52f), Gfx::tf.LY(r * 0.26f), th.blush);
}

static void drawMouthFrown(const ColorTheme& th, float y = MY + 8.0f) {
    Gfx::arcR(0, y + 10.0f, 12.0f, 3.0f, 210, 330, th.ink);
}

static void drawBrows(const ColorTheme& th, float tilt, float y = -50.0f, uint16_t c = 0, bool useCustom = false) {
    uint16_t bc = useCustom ? c : th.ink;
    Gfx::thickLine(-EX - 17, y - tilt, -EX + 15, y + tilt, 3.8f, bc);
    Gfx::thickLine( EX + 17, y - tilt,  EX - 15, y + tilt, 3.8f, bc);
}

// ---------- Jewel-Like Layered Bunny Physics Eye ----------
static void drawPhysicsEye(
    float dx, float dy, float side,
    const EyePhysics& eyes, const ColorTheme& th,
    uint16_t irisLo, uint16_t irisHi,
    float rx = 24.5f, float ry = 31.0f,
    bool showIris = true, float forcedSquint = 0.0f
) {
    float baseOpen = eyes.eyelidOpen() * (1.0f - forcedSquint);
    float droop = eyes.upperLidDroop();
    float open = baseOpen * (1.0f - droop * 0.65f);
    float h = ry * open;

    if (h < 5.5f) {
        Gfx::arcR(dx, dy - 10, 19, 5, 20, 160, th.eye);
        return;
    }

    // Subtle innocent cross-eye convergence during boop!
    float gx = eyes.gazeX() - side * eyes.crossEyeBias();
    float gy = eyes.gazeY();

    int cx, cy;
    Gfx::tf.map(dx, dy, cx, cy);
    int erx = Gfx::tf.LX(rx);
    int ery = Gfx::tf.LY(h);

    if (th.darkBg) {
        // 1. Subtle outer glow halo around eye pod
        Gfx::canvas()->fillEllipse(cx, cy, erx + 3, ery + 3, lerp565Int(th.bg, th.glow, 110));
        // 2. Soft luminous sclera pod
        Gfx::canvas()->fillEllipse(cx, cy, erx, ery, th.eye);

        if (showIris && h > ry * 0.36f) {
            float px = dx + gx * 0.62f;
            float py = dy + gy * 0.50f;
            float pr = 14.2f * eyes.dilation();
            if (pr > rx - 3.2f) pr = rx - 3.2f;
            if (pr > h - 2.6f) pr = h - 2.6f;

            int ipx, ipy;
            Gfx::tf.map(px, py, ipx, ipy);
            int lpr = Gfx::tf.L(pr);

            // 3. Dark limbal ring for jewel depth
            Gfx::canvas()->fillCircle(ipx, ipy, lpr + 1, lerp565Int(th.eyeCore, irisLo, 90));
            // 4. Primary iris body (rich upper shade)
            Gfx::canvas()->fillCircle(ipx, ipy, lpr, irisLo);
            // 5. Lower luminous subsurface crescent kept strictly inside the iris circle
            int glowX, glowY;
            Gfx::tf.map(px, py + pr * 0.28f, glowX, glowY);
            Gfx::canvas()->fillEllipse(glowX, glowY, Gfx::tf.LX(pr * 0.68f), Gfx::tf.LY(pr * 0.42f), irisHi);
            // 6. Velvet dilating pupil
            int coreR = Gfx::tf.L(pr * 0.62f);
            Gfx::canvas()->fillCircle(ipx, ipy, coreR, th.eyeCore);
            // 7. Dual angled glossy catchlights (offset opposite to gaze for 3D parallax!)
            int s1x, s1y, s2x, s2y;
            Gfx::tf.map(px - 4.8f - gx * 0.14f, py - 5.4f - gy * 0.14f, s1x, s1y);
            Gfx::tf.map(px + 4.8f - gx * 0.10f, py + 4.6f - gy * 0.10f, s2x, s2y);
            Gfx::canvas()->fillCircle(s1x, s1y, Gfx::tf.L(5.2f), th.highlight);
            Gfx::canvas()->fillCircle(s2x, s2y, Gfx::tf.L(2.3f), th.highlight);
            // 8. Tiny third pinprick starlight sparkle inside pupil on high dilation
            if (eyes.dilation() > 1.22f) {
                int s3x, s3y;
                Gfx::tf.map(px + 5.0f - gx * 0.1f, py - 6.0f - gy * 0.1f, s3x, s3y);
                Gfx::canvas()->fillCircle(s3x, s3y, Gfx::tf.L(1.3f), th.highlight);
            }
        }
        // Duchenne happy lower-lid cheek raise!
        float lift = eyes.lowerLidLift();
        if (lift > 0.16f && h > 10.0f) {
            int lcx, lcy;
            Gfx::tf.map(dx, dy + h + (1.0f - lift) * 14.0f, lcx, lcy);
            Gfx::canvas()->fillEllipse(lcx, lcy, Gfx::tf.LX(rx + 4.0f), Gfx::tf.LY(14.0f * lift + 6.0f), th.bg);
        }
    } else {
        // Classic Bunny glossy ink eye with curved organic lashes
        float ex = dx + gx * 0.65f;
        float ey = dy + gy * 0.55f;
        float erxF = rx * 0.86f;
        int eix, eiy;
        Gfx::tf.map(ex, ey, eix, eiy);
        Gfx::canvas()->fillEllipse(eix, eiy, Gfx::tf.LX(erxF), Gfx::tf.LY(h * 0.84f), th.eye);
        if (h > ry * 0.42f) {
            int s1x, s1y, s2x, s2y;
            Gfx::tf.map(ex + erxF * 0.28f, ey - h * 0.26f, s1x, s1y);
            Gfx::tf.map(ex - erxF * 0.36f, ey + h * 0.30f, s2x, s2y);
            Gfx::canvas()->fillCircle(s1x, s1y, Gfx::tf.L(erxF * 0.34f), th.highlight);
            Gfx::canvas()->fillCircle(s2x, s2y, Gfx::tf.L(erxF * 0.16f), th.highlight);
        }
        float lx = ex + side * erxF * 0.72f;
        float ly = ey - h * 0.56f;
        Gfx::bezierQuad(lx, ly, lx + side * 6, ly - 5, lx + side * 11, ly - 8, 2.8f, th.ink, 3);
        Gfx::bezierQuad(lx + side * 4, ly + 6, lx + side * 9, ly + 5, lx + side * 13, ly + 1, 2.4f, th.ink, 3);
    }
}

static void drawHappyEye(float dx, float dy, float side, const ColorTheme& th, uint16_t c) {
    Gfx::arcR(dx, dy + 8, 19.5f, 5.5f, 200, 340, c);
    if (!th.darkBg) {
        float px = dx + side * 17.5f, py = dy + 2.0f;
        Gfx::thickLine(px, py, px + side * 8, py + 2, 3.0f, c);
        Gfx::thickLine(px - side * 2, py - 4, px + side * 6, py - 9, 3.0f, c);
    }
}

static void drawSleepEye(float dx, float dy, const ColorTheme& th, uint16_t c) {
    Gfx::arcR(dx, dy - 10, 19, 5.0f, 20, 160, c);
    if (!th.darkBg) {
        for (int a = 55; a <= 125; a += 35) {
            float cs = fastCosDeg(static_cast<float>(a)), sn = fastSinDeg(static_cast<float>(a));
            Gfx::thickLine(dx + cs * 19, dy - 10 + sn * 19, dx + cs * 26, dy - 10 + sn * 26, 2.8f, c);
        }
    }
}

static void drawSqueezeEye(float dx, float dy, float side, uint16_t c) {
    float o = -side * 12.0f;
    Gfx::thickLine(dx + side * 14, dy - 12, dx + o, dy, 6.0f, c);
    Gfx::thickLine(dx + o, dy, dx + side * 14, dy + 12, 6.0f, c);
}

static void drawParticleLayer(const ParticleSystem* ps, bool foreground, const ColorTheme& th, float timeSec) {
    if (!ps) return;
    for (int i = 0; i < ParticleSystem::MAX_PARTICLES; i++) {
        const Particle& p = ps->at(i);
        if (p.active && p.foreground == foreground) {
            Gfx::particle(p, th, timeSec);
        }
    }
}

// ---------- Main Expression Renderer (24 Hybrid Bunny-Bot Moods!) ----------

void drawExpression(
    ExprId id, float t, const EyePhysics& eyes,
    const ColorTheme& th, bool hasAuraAccent, uint16_t auraAccent565,
    const ParticleSystem* particles, bool hasWifi, bool auraOnline
) {
    uint16_t accentC = hasAuraAccent ? auraAccent565 : th.accent;
    uint16_t irisLo  = hasAuraAccent ? lerp565Int(th.bg, auraAccent565, 190) : th.irisLo;
    uint16_t irisHi  = hasAuraAccent ? lerp565Int(auraAccent565, th.highlight, 130) : th.irisHi;
    uint16_t eyeStroke = th.darkBg ? th.eye : th.ink;
    float tw = eyes.noseTwitch();

    // Subtle soft ambient halo breathing softly with bunny respiration & Aura Studio!
    if (th.darkBg) {
        uint8_t baseGlow = hasAuraAccent ? 92 : 42;
        uint8_t breatheGlow = static_cast<uint8_t>(baseGlow + eyes.breathWave() * 14.0f);
        uint16_t glowC = hasAuraAccent ? auraAccent565 : th.glow;
        Gfx::glowHalo(119, 110, th.bg, glowC, breatheGlow);
    }

    // Background weather / firefly / sun-mote particles (rendered in untitled screen space behind face!)
    float savedSin = Gfx::tf.sinT, savedCos = Gfx::tf.cosT;
    float savedSX = Gfx::tf.scaleX, savedSY = Gfx::tf.scaleY;
    Gfx::tf.sinT = 0.0f; Gfx::tf.cosT = 1.0f; Gfx::tf.scaleX = 1.0f; Gfx::tf.scaleY = 1.0f;
    drawParticleLayer(particles, false, th, t);
    Gfx::tf.sinT = savedSin; Gfx::tf.cosT = savedCos; Gfx::tf.scaleX = savedSX; Gfx::tf.scaleY = savedSY;

    // Live yawn override overlays softly on top of Chill/Sleepy/Cozy
    if (eyes.yawnAmount() > 0.12f && id != ExprId::YAWN) {
        id = ExprId::YAWN;
    }

    switch (id) {
        case ExprId::CHILL:
            drawBase(th, eyes, accentC, auraOnline, hasWifi);
            drawPhysicsEye(-EX, EY, -1, eyes, th, irisLo, irisHi);
            drawPhysicsEye( EX, EY,  1, eyes, th, irisLo, irisHi);
            drawMouthW(th, tw);
            break;

        case ExprId::HAPPY:
            Gfx::tf.cy += fastSin(t * 6.0f) * 2.5f;
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 1.15f);
            drawHappyEye(-EX, EY, -1, th, eyeStroke);
            drawHappyEye( EX, EY,  1, th, eyeStroke);
            drawMouthOpen(th, tw, 12.5f, true);
            break;

        case ExprId::LAUGH:
            Gfx::tf.cx += fastSin(t * 42.0f) * 1.8f;
            Gfx::tf.cy += fastSin(t * 9.0f) * 3.0f;
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 1.2f, 4.0f, fastSin(t * 18.0f) * 2.0f, true);
            drawSqueezeEye(-EX, EY, -1, eyeStroke);
            drawSqueezeEye( EX, EY,  1, eyeStroke);
            drawMouthOpen(th, tw, 16.5f, true);
            for (int k = 0; k < 2; k++) {
                float p = fmodf(t * 1.45f + k * 0.5f, 1.0f);
                Gfx::tear(-(68 + p * 28), -26 + p * p * 54, 7.2f - p * 3.0f, th.tear, th.highlight);
                Gfx::tear( (68 + p * 28), -26 + p * p * 54, 7.2f - p * 3.0f, th.tear, th.highlight);
            }
            break;

        case ExprId::LOVE: {
            drawBase(th, eyes, th.heart, auraOnline, hasWifi, 1.25f, 0.0f, 0.0f, true);
            float pl = 1.0f + 0.11f * fastSin(t * 8.5f);
            for (int s = -1; s <= 1; s += 2) {
                Gfx::heart(s * EX, EY, 46.0f * pl, th.heart);
                int hx, hy;
                Gfx::tf.map(s * EX + 7 * pl, EY - 9 * pl, hx, hy);
                Gfx::canvas()->fillCircle(hx, hy, Gfx::tf.L(4.2f * pl), th.highlight);
            }
            drawMouthW(th, tw);
            for (int k = 0; k < 2; k++) {
                float p = fmodf(t * 0.42f + k * 0.5f, 1.0f);
                float side = k ? 1.0f : -1.0f;
                Gfx::heart(side * 82 + fastSin(t * 3 + k) * 6, 48 - p * 145, 13.5f * (1 - p * 0.35f), th.heart);
            }
            break;
        }

        case ExprId::WINK: {
            drawBase(th, eyes, accentC, auraOnline, hasWifi);
            drawPhysicsEye(-EX, EY, -1, eyes, th, irisLo, irisHi);
            drawHappyEye(EX, EY, 1, th, eyeStroke);
            float w = fastSin(t * 4.8f) * 1.8f;
            int bx, by;
            Gfx::tf.map(w, MY + 9.0f, bx, by);
            Gfx::canvas()->fillEllipse(bx, by, Gfx::tf.LX(7.2f), Gfx::tf.LY(9.2f), th.blush);
            Gfx::thickLine(w, MY + 4.0f, w, MY + 13.0f, 2.0f, th.heart);
            drawMouthW(th, tw);
            break;
        }

        case ExprId::CURIOUS: {
            Gfx::tf.cy += fastSin(t * 2.2f) * 2.0f;
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 0.9f);
            drawPhysicsEye(-EX, EY + 2.0f, -1, eyes, th, irisLo, irisHi, 21.0f, 25.0f);
            drawPhysicsEye( EX, EY - 2.0f,  1, eyes, th, irisLo, irisHi, 26.5f, 34.0f);
            Gfx::arcR(EX, EY - 39, 15, 3.8f, 215, 325, accentC);
            Gfx::thickLine(-8, MY + 4, 10, MY + 2, 2.5f, eyeStroke);
            break;
        }

        case ExprId::SURPRISED: {
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 0.8f, -5.0f);
            Gfx::arcR(-EX, EY - 37, 15, 4, 220, 320, accentC);
            Gfx::arcR( EX, EY - 37, 15, 4, 220, 320, accentC);
            drawPhysicsEye(-EX, EY, -1, eyes, th, irisLo, irisHi, 25.5f, 33.5f);
            drawPhysicsEye( EX, EY,  1, eyes, th, irisLo, irisHi, 25.5f, 33.5f);
            float o = fastSin(t * 4.0f) * 1.4f;
            Gfx::thickLine(0, NY + 5.0f + tw, 0, MY - 2.0f, 2.2f, eyeStroke);
            int mx, my;
            Gfx::tf.map(0, MY + 8.0f, mx, my);
            Gfx::canvas()->fillEllipse(mx, my, Gfx::tf.LX(8.0f + o), Gfx::tf.LY(10.0f + o), th.heart);
            break;
        }

        case ExprId::STARSTRUCK:
            drawBase(th, eyes, th.gold, auraOnline, hasWifi, 1.15f);
            Gfx::star(-EX, EY, 26 * (1 + 0.1f * fastSin(t * 8)),  t * 1.5f, th.gold);
            Gfx::star( EX, EY, 26 * (1 + 0.1f * fastSin(t * 8)), -t * 1.5f, th.gold);
            drawMouthOpen(th, tw, 13.0f, true);
            Gfx::twinkle(-84, -54, 12 * fabsf(fastSin(t * 3.0f)), th.gold);
            Gfx::twinkle( 84, -54, 12 * fabsf(fastSin(t * 3.0f + 2.0f)), accentC);
            Gfx::twinkle(-28, -88,  9 * fabsf(fastSin(t * 3.0f + 4.0f)), accentC);
            Gfx::twinkle( 28, -88,  9 * fabsf(fastSin(t * 3.0f + 1.0f)), th.gold);
            break;

        case ExprId::SLEEPY: {
            drawBase(th, eyes, th.muted, auraOnline, hasWifi, 0.85f);
            drawSleepEye(-EX, EY + 6, th, lerp565Int(th.bg, eyeStroke, 185));
            drawSleepEye( EX, EY + 6, th, lerp565Int(th.bg, eyeStroke, 185));
            drawMouthW(th, tw);
            float p = fmodf(t * 0.28f, 1.0f);
            if (p < 0.9f) {
                float r = 4.0f + p * 14.0f;
                int bx, by, hx, hy;
                Gfx::tf.map(14 + r * 0.7f, NY + 2 - r * 0.2f, bx, by);
                Gfx::tf.map(14 + r * 1.02f, NY + 2 - r * 0.52f, hx, hy);
                Gfx::canvas()->fillCircle(bx, by, Gfx::tf.L(r), th.tear);
                Gfx::canvas()->fillCircle(hx, hy, Gfx::tf.L(r * 0.22f), th.highlight);
            }
            Gfx::canvas()->setTextColor(accentC);
            for (int k = 0; k < 3; k++) {
                float q = fmodf(t * 0.35f + k / 3.0f, 1.0f);
                int sz = static_cast<int>(1.4f + q * 2.2f);
                if (sz < 1) sz = 1;
                int zx, zy;
                Gfx::tf.map(38 + q * 36, -54 - q * 40, zx, zy);
                Gfx::canvas()->setTextSize(sz);
                Gfx::canvas()->setCursor(zx, zy);
                Gfx::canvas()->print('Z');
            }
            break;
        }

        case ExprId::SHY: {
            drawBase(th, eyes, th.blush, auraOnline, hasWifi, 1.25f + 0.1f * fastSin(t * 3.5f), 0.0f, 0.0f, true);
            drawSleepEye(-EX, EY + 6, th, eyeStroke);
            drawSleepEye( EX, EY + 6, th, eyeStroke);
            drawMouthW(th, tw, MY - 2.0f);
            float p = fmodf(t * 0.48f, 1.0f);
            Gfx::heart(78 + fastSin(t * 4.0f) * 4, -40 - p * 44, 13 * (1 - p * 0.45f), th.heart);
            break;
        }

        case ExprId::ANGRY: {
            Gfx::tf.cx += fastSin(t * 48.0f) * 1.6f;
            drawBase(th, eyes, th.danger, auraOnline, hasWifi, 1.15f, -4.0f, fastSin(t * 24.0f) * 2.2f);
            drawBrows(th, 9.5f, -42.0f, th.danger, true);
            drawPhysicsEye(-EX, EY + 5, -1, eyes, th, th.danger, th.accent2, 20.5f, 21.0f);
            drawPhysicsEye( EX, EY + 5,  1, eyes, th, th.danger, th.accent2, 20.5f, 21.0f);
            drawMouthFrown(th);
            Gfx::vein(74, -64, 9 * (1 + 0.18f * fastSin(t * 10)), th.danger);
            break;
        }

        case ExprId::DIZZY:
            Gfx::tf.cx += fastSin(t * 2.4f) * 4.5f;
            Gfx::tf.cy += fastCos(t * 2.4f) * 3.2f;
            drawBase(th, eyes, th.accent2, auraOnline, hasWifi, 0.9f, 0.0f, fastSin(t * 5.0f) * 3.0f);
            Gfx::spiral(-EX, EY, 19.5f,  t * 5.8f, eyeStroke);
            Gfx::spiral( EX, EY, 19.5f, -t * 5.8f, eyeStroke);
            Gfx::thickLine(0, NY + 5.0f + tw, 0, MY, 2.2f, eyeStroke);
            for (int i = 0; i < 6; i++) {
                float x0 = -18 + i * 6, x1 = x0 + 6;
                Gfx::thickLine(x0, MY + 4 + fastSin(x0 * 0.35f + t * 6) * 4,
                               x1, MY + 4 + fastSin(x1 * 0.35f + t * 6) * 4, 2.8f, eyeStroke);
            }
            for (int k = 0; k < 3; k++) {
                float a = t * 3.0f + k * 2.094f;
                Gfx::star(fastCos(a) * 48, -76 + fastSin(a) * 10, 8.5f, t * 4.0f, th.gold);
            }
            break;

        case ExprId::SUSPICIOUS:
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 0.7f);
            drawPhysicsEye(-EX, EY, -1, eyes, th, irisLo, irisHi, 22, 24);
            drawPhysicsEye( EX, EY,  1, eyes, th, irisLo, irisHi, 22, 24);
            Gfx::fillRoundBox(-EX, EY - 19, 62, 26, 4, th.bg);
            Gfx::fillRoundBox( EX, EY - 22, 62, 21, 4, th.bg);
            Gfx::thickLine(-EX - 24, EY - 5, -EX + 24, EY - 5, 4.0f, accentC);
            Gfx::thickLine( EX - 24, EY - 11, EX + 24, EY - 11, 4.0f, accentC);
            Gfx::thickLine(-10, MY + 4, 12, MY, 3.0f, eyeStroke);
            break;

        case ExprId::SAD: {
            drawBase(th, eyes, th.tear, auraOnline, hasWifi, 0.7f, 6.0f);
            drawBrows(th, -6.5f, -48.0f, th.tear, true);
            drawPhysicsEye(-EX, EY, -1, eyes, th, th.tear, th.highlight, 22.5f, 26.5f);
            drawPhysicsEye( EX, EY,  1, eyes, th, th.tear, th.highlight, 22.5f, 26.5f);
            drawMouthFrown(th);
            float p = fmodf(t * 0.45f, 1.0f);
            Gfx::tear(-EX - 10, EY + 20 + p * 68, 7.0f, th.tear, th.highlight);
            break;
        }

        // ---------- Engineer / Studio Moods ----------

        case ExprId::DEEP_FOCUS: {
            float pulse = 0.5f + 0.5f * fastSin(t * 2.0f);
            uint16_t fc = lerp565Int(accentC, th.highlight, static_cast<uint8_t>(pulse * 64.0f));
            Gfx::ring(0, 360, 118, 114, lerp565Int(th.bg, accentC, 140));
            drawWhiskers(th, eyes);
            drawNose(th, eyes);
            Gfx::fillRoundBox(-EX, EY + 1, 48, 22, 10, fc);
            Gfx::fillRoundBox( EX, EY + 1, 48, 22, 10, fc);
            int p0x, p0y, p1x, p1y, s0x, s0y, s1x, s1y;
            Gfx::tf.map(-EX + eyes.gazeX() * 0.25f, EY + 1, p0x, p0y);
            Gfx::tf.map( EX + eyes.gazeX() * 0.25f, EY + 1, p1x, p1y);
            Gfx::tf.map(-EX - 6, EY - 3, s0x, s0y);
            Gfx::tf.map( EX - 6, EY - 3, s1x, s1y);
            Gfx::canvas()->fillCircle(p0x, p0y, Gfx::tf.L(5.5f), th.eyeCore);
            Gfx::canvas()->fillCircle(p1x, p1y, Gfx::tf.L(5.5f), th.eyeCore);
            Gfx::canvas()->fillCircle(s0x, s0y, Gfx::tf.L(2.2f), th.highlight);
            Gfx::canvas()->fillCircle(s1x, s1y, Gfx::tf.L(2.2f), th.highlight);
            drawBrows(th, 4.5f, -34.0f, accentC, true);
            Gfx::thickLine(-10, MY + 4, 10, MY + 4, 2.8f, th.ink);
            float sx = -32.0f + 64.0f * (0.5f + 0.5f * fastSin(t * 2.4f));
            int dotX, dotY;
            Gfx::tf.map(sx, 68.0f, dotX, dotY);
            Gfx::canvas()->fillCircle(dotX, dotY, Gfx::tf.L(3.0f), accentC);
            break;
        }

        case ExprId::LATE_NIGHT: {
            drawWhiskers(th, eyes);
            drawNose(th, eyes);
            drawPhysicsEye(-EX, EY + 2, -1, eyes, th, th.accent2, th.gold, 22, 25, true, 0.25f);
            drawPhysicsEye( EX, EY + 2,  1, eyes, th, th.accent2, th.gold, 22, 25, true, 0.25f);
            Gfx::fillRoundBox(-EX, EY - 19, 56, 16, 3, th.bg);
            Gfx::fillRoundBox( EX, EY - 19, 56, 16, 3, th.bg);
            Gfx::thickLine(-EX - 20, EY - 11, -EX + 20, EY - 11, 3.0f, th.accent2);
            Gfx::thickLine( EX - 20, EY - 11,  EX + 20, EY - 11, 3.0f, th.accent2);
            drawMouthW(th, tw);
            Gfx::coffeeCup(70, 56, 17, t, th);
            int cxT, cyT;
            Gfx::tf.map(-62.0f, 56.0f, cxT, cyT);
            Gfx::textC((((static_cast<int>(t * 2.0f)) % 2) == 0) ? ">_" : "> ", cxT, cyT, 2, th.accent2);
            break;
        }

        case ExprId::CAFFEINE: {
            Gfx::tf.cx += fastSin(t * 38.0f) * 1.5f;
            Gfx::tf.cy += fastCos(t * 46.0f) * 1.2f;
            // Draw coffee cup cleanly ABOVE forehead instead of overlapping pips!
            drawBlush(th, eyes.blushLevel(), th.blush);
            drawWhiskers(th, eyes, 4.0f);
            drawNose(th, eyes);
            drawPhysicsEye(-EX, EY, -1, eyes, th, th.gold, th.highlight, 26, 32);
            drawPhysicsEye( EX, EY,  1, eyes, th, th.gold, th.highlight, 26, 32);
            for (int i = 0; i < 6; i++) {
                float x0 = -16 + i * 5.5f, x1 = x0 + 5.5f;
                Gfx::thickLine(x0, MY + 4 + ((i & 1) ? -3 : 3), x1, MY + 4 + ((i & 1) ? 3 : -3), 2.5f, eyeStroke);
            }
            float s1 = 10 + 4 * fabsf(fastSin(t * 14));
            Gfx::twinkle(-88, -50, s1, th.gold);
            Gfx::twinkle( 88, -50, s1 * 0.85f, accentC);
            Gfx::coffeeCup(0, -68, 16, t * 2.0f, th);
            break;
        }

        case ExprId::VICTORY: {
            Gfx::tf.cy -= fabsf(fastSin(t * 7.0f)) * 7.0f;
            drawBase(th, eyes, th.green, auraOnline, hasWifi, 1.2f, 4.0f, 0.0f, true);
            drawHappyEye(-EX, EY, -1, th, th.green);
            drawHappyEye( EX, EY,  1, th, th.green);
            drawMouthOpen(th, tw, 15.0f, true);
            const uint16_t conf[4] = {accentC, th.accent2, th.green, th.heart};
            for (int k = 0; k < 8; k++) {
                float p = fmodf(t * 0.7f + k * 0.125f, 1.0f);
                float cx = -84 + (k * 24) + fastSin(t * 5 + k) * 6;
                float cy = -95 + p * 175;
                int ox, oy;
                Gfx::tf.map(cx, cy, ox, oy);
                Gfx::canvas()->fillCircle(ox, oy, Gfx::tf.L(3.6f), conf[k & 3]);
            }
            Gfx::twinkle(-78, -58, 10 + 4 * fastSin(t * 8), th.gold);
            Gfx::twinkle( 78, -58, 10 + 4 * fastCos(t * 8), th.gold);
            break;
        }

        case ExprId::CARROT: {
            drawBase(th, eyes, th.carrot, auraOnline, hasWifi, 1.15f + 0.1f * fabsf(fastSin(t * 8.0f)));
            drawHappyEye(-EX, EY, -1, th, eyeStroke);
            drawHappyEye( EX, EY,  1, th, eyeStroke);
            float p = fmodf(t * 0.25f, 1.0f);
            float len = 68.0f * (1.0f - p) + 8.0f;
            float chew = fabsf(fastSin(t * 8.0f)) * 3.8f;
            float mx = 6.0f, my = MY + 6.0f;
            float ax = 0.82f, ay = 0.57f;
            float tx = mx + ax * len, ty = my + ay * len;
            float w = 9.0f;
            int p0x, p0y, p1x, p1y, p2x, p2y;
            Gfx::tf.map(mx - ay * w, my + ax * w, p0x, p0y);
            Gfx::tf.map(mx + ay * w, my - ax * w, p1x, p1y);
            Gfx::tf.map(tx, ty, p2x, p2y);
            Gfx::canvas()->fillTriangle(p0x, p0y, p1x, p1y, p2x, p2y, th.carrot);
            for (int i = 1; i < 4; i++) {
                float q = len * i / 4.0f;
                float ww = w * (1.0f - i / 4.0f) * 0.8f;
                Gfx::thickLine(mx + ax * q - ay * ww, my + ay * q + ax * ww,
                               mx + ax * q - ay * ww * 0.2f, my + ay * q + ax * ww * 0.2f, 2.0f, th.carrotDark);
            }
            if (p < 0.08f) {
                Gfx::thickLine(mx, my, mx - 14, my - 10, 4, th.leaf);
                Gfx::thickLine(mx, my, mx - 16, my + 2, 4, th.leaf);
            }
            int cxM, cyM;
            Gfx::tf.map(0, MY + 4, cxM, cyM);
            Gfx::canvas()->fillEllipse(cxM, cyM, Gfx::tf.LX(10), Gfx::tf.LY(5 + chew), rgb565(120, 28, 52));
            drawBunnyTeeth(th, MY + 0.5f, 3.8f);
            Gfx::thickLine(0, NY + 5.0f + tw, 0, MY - 1.0f, 2.2f, eyeStroke);
            for (int k = 0; k < 3; k++) {
                float q = fmodf(t * 1.5f + k * 0.33f, 1.0f);
                int kx, ky;
                Gfx::tf.map(-10 + k * 9 + q * 6, MY + 14 + q * 48, kx, ky);
                Gfx::canvas()->fillCircle(kx, ky, Gfx::tf.L(2.4f), th.carrot);
            }
            break;
        }

        // ---------- v2.0 New Cute & Natural Bunny Moods ----------

        case ExprId::YAWN: {
            float yo = (eyes.yawnAmount() > 0.05f)
                           ? eyes.yawnAmount()
                           : (0.45f + 0.55f * fabsf(fastSin(t * 1.6f)));
            drawBase(th, eyes, th.muted, auraOnline, hasWifi, 0.95f);
            drawSqueezeEye(-EX, EY + 4, -1, eyeStroke);
            drawSqueezeEye( EX, EY + 4,  1, eyeStroke);
            drawMouthYawn(th, tw, yo);
            Gfx::twinkle(-78, -46, 5.5f * yo, th.tear);
            Gfx::twinkle( 78, -46, 5.5f * yo, th.tear);
            break;
        }

        case ExprId::BOOP: {
            // Adorable cross-eyed nose-boop surprise with big sparkles & blush!
            drawBase(th, eyes, th.blush, auraOnline, hasWifi, 1.32f, 6.0f, fastSin(t * 22.0f) * 2.0f, true);
            drawPhysicsEye(-EX + 4.0f, EY, -1, eyes, th, th.blush, th.highlight, 25.0f, 32.0f);
            drawPhysicsEye( EX - 4.0f, EY,  1, eyes, th, th.blush, th.highlight, 25.0f, 32.0f);
            // Tiny surprise "o" mouth + bouncing sparkle right on nose tip
            int mx, my;
            Gfx::tf.map(0, MY + 6.0f, mx, my);
            Gfx::canvas()->fillCircle(mx, my, Gfx::tf.L(5.5f), th.heart);
            Gfx::twinkle(0, NY - 12.0f + tw, 10.0f + 4.0f * fabsf(fastSin(t * 10.0f)), th.gold);
            break;
        }

        case ExprId::COZY: {
            // Warm peaceful glow wrapped in blanket energy
            uint16_t warm = hasAuraAccent ? auraAccent565 : th.accent2;
            Gfx::glowHalo(118, 108, th.bg, warm, static_cast<uint8_t>(68 + eyes.breathWave() * 14));
            drawBase(th, eyes, warm, auraOnline, hasWifi, 1.25f, 1.5f);
            drawHappyEye(-EX, EY + 4, -1, th, th.eye);
            drawHappyEye( EX, EY + 4,  1, th, th.eye);
            drawMouthW(th, tw);
            float p = fmodf(t * 0.36f, 1.0f);
            Gfx::heart(74 + fastSin(t * 2.5f) * 5, 42 - p * 82, 10.0f * (1 - p * 0.3f), warm);
            break;
        }

        case ExprId::RAINY: {
            // Serene contemplative bunny watching gentle raindrops
            drawBase(th, eyes, th.tear, auraOnline, hasWifi, 0.85f);
            drawPhysicsEye(-EX, EY + 2, -1, eyes, th, th.tear, th.accent, 23.0f, 27.0f);
            drawPhysicsEye( EX, EY + 2,  1, eyes, th, th.tear, th.accent, 23.0f, 27.0f);
            drawMouthW(th, tw, MY + 2.0f);
            // Tiny glass-pane rain streaks near bezel
            for (int k = 0; k < 3; k++) {
                float p = fmodf(t * (0.45f + k * 0.1f) + k * 0.33f, 1.0f);
                float rx = (k == 0) ? -92.0f : ((k == 1) ? 88.0f : 72.0f);
                float ry = -70.0f + p * 140.0f;
                Gfx::tear(rx, ry, 4.2f, lerp565Int(th.bg, th.tear, 175), th.highlight);
            }
            break;
        }

        case ExprId::MUSIC:
        default: {
            // Rhythmic happy bunny bobbing to lo-fi beats with bezel equalizer arc!
            float beat = fabsf(fastSin(t * 6.283f * 1.65f));
            Gfx::tf.cy -= beat * 6.0f;
            drawBase(th, eyes, accentC, auraOnline, hasWifi, 1.15f, 3.0f);
            drawHappyEye(-EX, EY, -1, th, eyeStroke);
            drawHappyEye( EX, EY,  1, th, eyeStroke);
            drawMouthOpen(th, tw, 9.0f + beat * 4.0f, true);
            // Minimal equalizer bars at bottom chin area
            for (int i = -3; i <= 3; i++) {
                float barH = 5.0f + 12.0f * fabsf(fastSin(t * 9.0f + i * 0.9f));
                uint16_t bc = (i & 1) ? th.accent2 : accentC;
                Gfx::fillRoundBox(i * 10.0f, 76.0f - barH * 0.5f, 5.0f, barH, 2.0f, bc);
            }
            break;
        }
    }

    // Foreground reaction particles (hearts, sparkles, confetti, crumbs, music notes!)
    drawParticleLayer(particles, true, th, t);
}

void drawMiniEyes(int cx, int cy, float t, const EyePhysics& eyes, const ColorTheme& th) {
    (void)t;
    int sep = 26;
    float open = eyes.eyelidOpen() * (1.0f - eyes.upperLidDroop() * 0.45f);
    int h = static_cast<int>(13.5f * open);
    int lx = cx - sep;
    int rx = cx + sep;
    int tiltDy = static_cast<int>(eyes.headTiltDeg() * 0.22f);

    if (h < 2) {
        Gfx::canvas()->drawLine(lx - 10, cy + tiltDy, lx + 10, cy + tiltDy, th.eye);
        Gfx::canvas()->drawLine(rx - 10, cy - tiltDy, rx + 10, cy - tiltDy, th.eye);
        return;
    }
    int gx = static_cast<int>(eyes.gazeX() * 0.30f);
    int gy = static_cast<int>(eyes.gazeY() * 0.22f);
    Gfx::canvas()->fillEllipse(lx, cy + tiltDy, 11, h, th.eye);
    Gfx::canvas()->fillEllipse(rx, cy - tiltDy, 11, h, th.eye);
    if (th.darkBg && h >= 6) {
        int pr = static_cast<int>(5.2f * eyes.dilation());
        if (pr > 8) pr = 8;
        Gfx::canvas()->fillCircle(lx + gx, cy + tiltDy + gy, pr, th.irisLo);
        Gfx::canvas()->fillCircle(rx + gx, cy - tiltDy + gy, pr, th.irisLo);
        if (pr > 2) {
            Gfx::canvas()->fillCircle(lx + gx, cy + tiltDy + gy, pr - 2, th.eyeCore);
            Gfx::canvas()->fillCircle(rx + gx, cy - tiltDy + gy, pr - 2, th.eyeCore);
        }
        Gfx::canvas()->fillCircle(lx + gx - 2, cy + tiltDy + gy - 2, 1, th.highlight);
        Gfx::canvas()->fillCircle(rx + gx - 2, cy - tiltDy + gy - 2, 1, th.highlight);
    }
    // Tiny sniffing cute heart nose between mini eyes
    int ny = cy + 12 + static_cast<int>(eyes.noseTwitch() * 0.5f);
    Gfx::canvas()->fillCircle(cx - 2, ny, 2, th.nose);
    Gfx::canvas()->fillCircle(cx + 2, ny, 2, th.nose);
    Gfx::canvas()->fillTriangle(cx - 4, ny + 1, cx + 4, ny + 1, cx, ny + 5, th.nose);
}
