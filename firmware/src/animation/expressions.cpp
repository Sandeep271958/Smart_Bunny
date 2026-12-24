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
    "DEEP FOCUS", "LATE NIGHT", "CAFFEINE", "VICTORY", "CARROT"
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
    return id != ExprId::SLEEPY && id != ExprId::SHY &&
           id != ExprId::DEEP_FOCUS && id != ExprId::SAD;
}

// ---------- Hybrid Bunny-Bot Parts ----------

static void drawForeheadPips(const ColorTheme& th, uint16_t accentC) {
    // Sleek minimal studio diamond pips on dark themes; classic dots on pastel
    if (th.darkBg) {
        Gfx::twinkle(0, -68, 5.0f, accentC);
        Gfx::canvas()->fillCircle(Gfx::tf.X(-12), Gfx::tf.Y(-64), Gfx::tf.L(2.0f), th.muted);
        Gfx::canvas()->fillCircle(Gfx::tf.X(12),  Gfx::tf.Y(-64), Gfx::tf.L(2.0f), th.muted);
    } else {
        const float d[5][2] = {{0, -60}, {-7, -70}, {7, -70}, {-4, -80}, {4, -80}};
        for (const auto& p : d) {
            Gfx::canvas()->fillCircle(Gfx::tf.X(p[0]), Gfx::tf.Y(p[1]), Gfx::tf.L(2.8f), th.highlight);
        }
    }
}

static void drawBlush(const ColorTheme& th, float k, uint16_t c) {
    if (th.darkBg) {
        uint16_t soft = lerp565(th.bg, c, 0.36f);
        Gfx::canvas()->fillEllipse(Gfx::tf.X(-72), Gfx::tf.Y(16), Gfx::tf.L(16 * k), Gfx::tf.L(7 * k), soft);
        Gfx::canvas()->fillEllipse(Gfx::tf.X(72),  Gfx::tf.Y(16), Gfx::tf.L(16 * k), Gfx::tf.L(7 * k), soft);
    } else {
        Gfx::canvas()->fillEllipse(Gfx::tf.X(-72), Gfx::tf.Y(15), Gfx::tf.L(16 * k), Gfx::tf.L(9 * k), c);
        Gfx::canvas()->fillEllipse(Gfx::tf.X(72),  Gfx::tf.Y(15), Gfx::tf.L(16 * k), Gfx::tf.L(9 * k), c);
    }
}

static void drawWhiskers(const ColorTheme& th, float twitch, float spread = 0.0f, float wig = 0.0f) {
    uint16_t wc = th.darkBg ? lerp565(th.bg, th.muted, 0.70f) : th.ink;
    float thk = th.darkBg ? 2.0f : 2.3f;
    // Sleek 2-whisker minimalist set on dark mode, 3 on classic pastel
    if (th.darkBg) {
        for (int i = 0; i < 2; i++) {
            float off = (i == 0) ? -5.0f : 6.0f;
            float y0 = NY + 4 + off;
            float y1 = NY + 1 + off * 1.9f + (i == 0 ? -spread : spread) * 0.5f + wig + twitch;
            Gfx::thickLine(-74, y0, -98, y1, thk, wc);
            Gfx::thickLine( 74, y0,  98, y1, thk, wc);
        }
    } else {
        for (int i = -1; i <= 1; i++) {
            float y0 = NY + 6 + i * 8;
            float y1 = NY + 2 + i * (15 + spread) + wig + twitch;
            Gfx::thickLine(-64, y0, -102, y1, thk, wc);
            Gfx::thickLine( 64, y0,  102, y1, thk, wc);
        }
    }
}

static void drawNose(const ColorTheme& th, float twitch, float extraY = 0.0f) {
    Gfx::heart(0, NY + twitch + extraY, 13.5f, th.nose);
    Gfx::canvas()->fillCircle(Gfx::tf.X(-2.5f), Gfx::tf.Y(NY - 2.5f + twitch + extraY), Gfx::tf.L(1.7f), th.highlight);
}

static void drawBase(const ColorTheme& th, const EyePhysics& eyes, uint16_t accentC,
                     float blushK = 1.0f, float spread = 0.0f, float wig = 0.0f) {
    drawForeheadPips(th, accentC);
    drawBlush(th, blushK, th.blush);
    drawWhiskers(th, eyes.noseTwitch(), spread, wig);
    drawNose(th, eyes.noseTwitch());
}

static void drawMouthW(const ColorTheme& th, float twitch, float y = MY) {
    uint16_t mc = th.darkBg ? lerp565(th.eye, th.muted, 0.25f) : th.ink;
    Gfx::thickLine(0, NY + 5 + twitch, 0, y, 2.2f, mc);
    Gfx::arcR(-6.5f, y, 6.5f, 2.3f, 0, 180, mc);
    Gfx::arcR( 6.5f, y, 6.5f, 2.3f, 0, 180, mc);
}

static void drawMouthOpen(const ColorTheme& th, float twitch, float r, float y = MY) {
    uint16_t mc = th.darkBg ? th.eye : th.ink;
    uint16_t inside = th.darkBg ? rgb565(120, 28, 52) : rgb565(120, 25, 45);
    uint16_t tongue = th.darkBg ? th.blush : rgb565(255, 185, 205);
    Gfx::thickLine(0, NY + 5 + twitch, 0, y, 2.2f, mc);
    Gfx::arcR(0, y, r, r, 0, 180, inside);
    Gfx::canvas()->fillEllipse(Gfx::tf.X(0), Gfx::tf.Y(y + r * 0.62f), Gfx::tf.L(r * 0.48f), Gfx::tf.L(r * 0.28f), tongue);
}

static void drawMouthFrown(const ColorTheme& th, float y = MY + 8.0f) {
    uint16_t mc = th.darkBg ? th.ink : th.ink;
    Gfx::arcR(0, y + 10.0f, 12.0f, 3.0f, 210, 330, mc);
}

static void drawBrows(const ColorTheme& th, float tilt, float y = -50.0f, uint16_t c = 0, bool useCustom = false) {
    uint16_t bc = useCustom ? c : th.ink;
    Gfx::thickLine(-EX - 18, y - tilt, -EX + 16, y + tilt, 4.0f, bc);
    Gfx::thickLine( EX + 18, y - tilt,  EX - 16, y + tilt, 4.0f, bc);
}

// Hybrid Physics Eye (glowing studio iris + pupil on dark themes, glossy kawaii eye on pastel)
static void drawPhysicsEye(
    float dx, float dy, float side,
    const EyePhysics& eyes, const ColorTheme& th,
    uint16_t irisColor,
    float rx = 24.0f, float ry = 30.0f,
    bool showIris = true, float forcedSquint = 0.0f
) {
    float open = eyes.eyelidOpen() * (1.0f - forcedSquint);
    float h = ry * open;
    if (h < 5.5f) {
        Gfx::arcR(dx, dy - 10, 19, 5, 20, 160, th.eye);
        return;
    }

    float gx = eyes.gazeX();
    float gy = eyes.gazeY();

    if (th.darkBg) {
        // Sclera / glowing rounded eye pod (inspired by Barki)
        Gfx::canvas()->fillEllipse(Gfx::tf.X(dx), Gfx::tf.Y(dy), Gfx::tf.L(rx), Gfx::tf.L(h), th.eye);
        if (showIris && h > ry * 0.42f) {
            float px = dx + gx * 0.65f;
            float py = dy + gy * 0.55f;
            float pr = 13.5f * eyes.dilation();
            if (pr > rx - 3.5f) pr = rx - 3.5f;
            if (pr > h - 3.0f) pr = h - 3.0f;
            Gfx::canvas()->fillCircle(Gfx::tf.X(px), Gfx::tf.Y(py), Gfx::tf.L(pr), irisColor);
            float coreR = pr * 0.68f;
            Gfx::canvas()->fillCircle(Gfx::tf.X(px), Gfx::tf.Y(py), Gfx::tf.L(coreR), th.eyeCore);
            // Specular highlights offset opposite to gaze for subtle 3D depth
            Gfx::canvas()->fillCircle(Gfx::tf.X(px - 4.5f - gx * 0.15f), Gfx::tf.Y(py - 5.5f - gy * 0.15f),
                                      Gfx::tf.L(5.2f), th.highlight);
            Gfx::canvas()->fillCircle(Gfx::tf.X(px + 5.0f - gx * 0.12f), Gfx::tf.Y(py + 4.5f - gy * 0.12f),
                                      Gfx::tf.L(2.4f), th.highlight);
        }
    } else {
        // Classic Bunny glossy ink eye with cute outer lashes
        float ex = dx + gx * 0.7f;
        float ey = dy + gy * 0.6f;
        float erx = rx * 0.86f;
        Gfx::canvas()->fillEllipse(Gfx::tf.X(ex), Gfx::tf.Y(ey), Gfx::tf.L(erx), Gfx::tf.L(h * 0.84f), th.eye);
        if (h > ry * 0.45f) {
            Gfx::canvas()->fillCircle(Gfx::tf.X(ex + erx * 0.30f), Gfx::tf.Y(ey - h * 0.26f), Gfx::tf.L(erx * 0.36f), th.highlight);
            Gfx::canvas()->fillCircle(Gfx::tf.X(ex - erx * 0.38f), Gfx::tf.Y(ey + h * 0.32f), Gfx::tf.L(erx * 0.16f), th.highlight);
        }
        float lx = ex + side * erx * 0.72f;
        float ly = ey - h * 0.56f;
        Gfx::thickLine(lx, ly, lx + side * 9, ly - 6, 3.0f, th.ink);
        Gfx::thickLine(lx + side * 4, ly + 6, lx + side * 12, ly + 2, 3.0f, th.ink);
    }
}

static void drawHappyEye(float dx, float dy, float side, const ColorTheme& th, uint16_t c) {
    Gfx::arcR(dx, dy + 8, 19, 5.5f, 200, 340, c);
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
            float cs = cosf(a * 0.01745329f), sn = sinf(a * 0.01745329f);
            Gfx::thickLine(dx + cs * 19, dy - 10 + sn * 19, dx + cs * 26, dy - 10 + sn * 26, 2.8f, c);
        }
    }
}

static void drawSqueezeEye(float dx, float dy, float side, uint16_t c) {
    float o = -side * 12.0f;
    Gfx::thickLine(dx + side * 14, dy - 12, dx + o, dy, 6.0f, c);
    Gfx::thickLine(dx + o, dy, dx + side * 14, dy + 12, 6.0f, c);
}

// ---------- Main Dispatcher ----------

void drawExpression(
    ExprId id, float t, const EyePhysics& eyes,
    const ColorTheme& th, bool hasAuraAccent, uint16_t auraAccent565
) {
    uint16_t accentC = hasAuraAccent ? auraAccent565 : th.accent;
    uint16_t eyeStroke = th.darkBg ? th.eye : th.ink;
    float tw = eyes.noseTwitch();

    // Subtle outer ambient halo when synced to The Aura Studio
    if (hasAuraAccent && th.darkBg) {
        uint16_t halo = lerp565(th.bg, auraAccent565, 0.35f);
        Gfx::ring(0, 360, 119, 116, halo);
    }

    switch (id) {
        case ExprId::CHILL:
            drawBase(th, eyes, accentC);
            drawPhysicsEye(-EX, EY, -1, eyes, th, accentC);
            drawPhysicsEye( EX, EY,  1, eyes, th, accentC);
            drawMouthW(th, tw);
            break;

        case ExprId::HAPPY:
            Gfx::tf.cy += sinf(t * 6.5f) * 3.0f;
            drawBase(th, eyes, accentC, 1.25f);
            drawHappyEye(-EX, EY, -1, th, eyeStroke);
            drawHappyEye( EX, EY,  1, th, eyeStroke);
            drawMouthOpen(th, tw, 12.0f);
            break;

        case ExprId::LAUGH:
            Gfx::tf.cx += sinf(t * 42.0f) * 2.0f;
            Gfx::tf.cy += sinf(t * 9.0f) * 3.0f;
            drawBase(th, eyes, accentC, 1.2f, 4.0f, sinf(t * 18.0f) * 2.0f);
            drawSqueezeEye(-EX, EY, -1, eyeStroke);
            drawSqueezeEye( EX, EY,  1, eyeStroke);
            drawMouthOpen(th, tw, 16.0f);
            for (int k = 0; k < 2; k++) {
                float p = fmodf(t * 1.5f + k * 0.5f, 1.0f);
                Gfx::tear(-(68 + p * 28), -26 + p * p * 56, 7.5f - p * 3.0f, th.tear, th.highlight);
                Gfx::tear( (68 + p * 28), -26 + p * p * 56, 7.5f - p * 3.0f, th.tear, th.highlight);
            }
            break;

        case ExprId::LOVE: {
            drawBase(th, eyes, th.heart, 1.25f);
            float pl = 1.0f + 0.12f * sinf(t * 9.0f);
            for (int s = -1; s <= 1; s += 2) {
                Gfx::heart(s * EX, EY, 46.0f * pl, th.heart);
                Gfx::canvas()->fillCircle(Gfx::tf.X(s * EX + 7 * pl), Gfx::tf.Y(EY - 9 * pl), Gfx::tf.L(4 * pl), th.highlight);
            }
            drawMouthW(th, tw);
            for (int k = 0; k < 2; k++) {
                float p = fmodf(t * 0.38f + k * 0.5f, 1.0f);
                float side = k ? 1.0f : -1.0f;
                Gfx::heart(side * 82 + sinf(t * 3 + k) * 6, 48 - p * 145, 14 * (1 - p * 0.4f), th.heart);
            }
            break;
        }

        case ExprId::WINK: {
            drawBase(th, eyes, accentC);
            drawPhysicsEye(-EX, EY, -1, eyes, th, accentC);
            drawHappyEye(EX, EY, 1, th, eyeStroke);
            float w = sinf(t * 5.0f) * 2.0f;
            Gfx::canvas()->fillEllipse(Gfx::tf.X(w), Gfx::tf.Y(MY + 9), Gfx::tf.L(7.5f), Gfx::tf.L(9.5f), th.blush);
            Gfx::thickLine(w, MY + 4, w, MY + 13, 2.0f, th.heart);
            drawMouthW(th, tw);
            break;
        }

        case ExprId::CURIOUS: {
            Gfx::tf.cy += sinf(t * 2.2f) * 2.0f;
            drawBase(th, eyes, accentC, 0.9f);
            // Asymmetric inquiring eyes & slight raised brow
            drawPhysicsEye(-EX, EY + 2, -1, eyes, th, accentC, 21.0f, 25.0f);
            drawPhysicsEye( EX, EY - 2,  1, eyes, th, accentC, 26.0f, 33.0f);
            Gfx::arcR(EX, EY - 38, 15, 3.8f, 215, 325, accentC);
            Gfx::thickLine(-8, MY + 4, 10, MY + 2, 2.5f, eyeStroke);
            break;
        }

        case ExprId::SURPRISED: {
            drawBase(th, eyes, accentC, 0.8f, -5.0f);
            Gfx::arcR(-EX, EY - 36, 15, 4, 220, 320, accentC);
            Gfx::arcR( EX, EY - 36, 15, 4, 220, 320, accentC);
            drawPhysicsEye(-EX, EY, -1, eyes, th, accentC, 25, 33);
            drawPhysicsEye( EX, EY,  1, eyes, th, accentC, 25, 33);
            float o = sinf(t * 4.0f) * 1.5f;
            Gfx::thickLine(0, NY + 5 + tw, 0, MY - 2, 2.2f, eyeStroke);
            Gfx::canvas()->fillEllipse(Gfx::tf.X(0), Gfx::tf.Y(MY + 8), Gfx::tf.L(8 + o), Gfx::tf.L(10 + o), th.heart);
            break;
        }

        case ExprId::STARSTRUCK:
            drawBase(th, eyes, th.gold, 1.2f);
            Gfx::star(-EX, EY, 26 * (1 + 0.1f * sinf(t * 8)),  t * 1.5f, th.gold);
            Gfx::star( EX, EY, 26 * (1 + 0.1f * sinf(t * 8)), -t * 1.5f, th.gold);
            drawMouthOpen(th, tw, 13.0f);
            Gfx::twinkle(-84, -54, 12 * fabsf(sinf(t * 3.0f)), th.gold);
            Gfx::twinkle( 84, -54, 12 * fabsf(sinf(t * 3.0f + 2.0f)), accentC);
            Gfx::twinkle(-28, -88,  9 * fabsf(sinf(t * 3.0f + 4.0f)), accentC);
            Gfx::twinkle( 28, -88,  9 * fabsf(sinf(t * 3.0f + 1.0f)), th.gold);
            break;

        case ExprId::SLEEPY: {
            Gfx::tf.cy += sinf(t * 1.2f) * 3.0f;
            drawBase(th, eyes, th.muted, 0.75f);
            drawSleepEye(-EX, EY + 6, th, lerp565(th.bg, eyeStroke, 0.72f));
            drawSleepEye( EX, EY + 6, th, lerp565(th.bg, eyeStroke, 0.72f));
            drawMouthW(th, tw);
            float p = fmodf(t * 0.28f, 1.0f);
            if (p < 0.9f) {
                float r = 4 + p * 14;
                Gfx::canvas()->fillCircle(Gfx::tf.X(14 + r * 0.7f), Gfx::tf.Y(NY + 2 - r * 0.2f), Gfx::tf.L(r), th.tear);
                Gfx::canvas()->fillCircle(Gfx::tf.X(14 + r * 1.02f), Gfx::tf.Y(NY + 2 - r * 0.52f), Gfx::tf.L(r * 0.22f), th.highlight);
            }
            Gfx::canvas()->setTextColor(accentC);
            for (int k = 0; k < 3; k++) {
                float q = fmodf(t * 0.35f + k / 3.0f, 1.0f);
                int sz = static_cast<int>((1.4f + q * 2.3f) * Gfx::tf.scale);
                if (sz < 1) sz = 1;
                Gfx::canvas()->setTextSize(sz);
                Gfx::canvas()->setCursor(Gfx::tf.X(38 + q * 36), Gfx::tf.Y(-54 - q * 40));
                Gfx::canvas()->print('Z');
            }
            break;
        }

        case ExprId::SHY: {
            Gfx::tf.cy += sinf(t * 2.0f) * 2.0f;
            drawBase(th, eyes, th.blush, 1.35f + 0.14f * sinf(t * 4.0f));
            drawSleepEye(-EX, EY + 6, th, eyeStroke);
            drawSleepEye( EX, EY + 6, th, eyeStroke);
            drawMouthW(th, tw, MY - 2);
            float p = fmodf(t * 0.5f, 1.0f);
            Gfx::heart(78 + sinf(t * 4.0f) * 4, -40 - p * 44, 13 * (1 - p * 0.45f), th.heart);
            break;
        }

        case ExprId::ANGRY: {
            Gfx::tf.cx += sinf(t * 50.0f) * 1.8f;
            drawBase(th, eyes, th.danger, 1.25f, -4.0f, sinf(t * 26.0f) * 2.5f);
            drawBrows(th, 9.0f, -42.0f, th.danger, true);
            drawPhysicsEye(-EX, EY + 5, -1, eyes, th, th.danger, 20.0f, 20.0f);
            drawPhysicsEye( EX, EY + 5,  1, eyes, th, th.danger, 20.0f, 20.0f);
            drawMouthFrown(th);
            Gfx::vein(74, -64, 9 * (1 + 0.18f * sinf(t * 10)), th.danger);
            break;
        }

        case ExprId::DIZZY:
            Gfx::tf.cx += sinf(t * 2.4f) * 5.0f;
            Gfx::tf.cy += cosf(t * 2.4f) * 3.5f;
            drawBase(th, eyes, th.accent2, 0.9f, 0.0f, sinf(t * 5.0f) * 3.5f);
            Gfx::spiral(-EX, EY, 20,  t * 6.0f, eyeStroke);
            Gfx::spiral( EX, EY, 20, -t * 6.0f, eyeStroke);
            Gfx::thickLine(0, NY + 5 + tw, 0, MY, 2.2f, eyeStroke);
            for (int i = 0; i < 7; i++) {
                float x0 = -21 + i * 6, x1 = x0 + 6;
                Gfx::thickLine(x0, MY + 4 + sinf(x0 * 0.35f + t * 6) * 4,
                               x1, MY + 4 + sinf(x1 * 0.35f + t * 6) * 4, 2.8f, eyeStroke);
            }
            for (int k = 0; k < 3; k++) {
                float a = t * 3.0f + k * 2.094f;
                Gfx::star(cosf(a) * 48, -76 + sinf(a) * 10, 8.5f, t * 4.0f, th.gold);
            }
            break;

        case ExprId::SUSPICIOUS:
            drawBase(th, eyes, accentC, 0.7f);
            drawPhysicsEye(-EX, EY, -1, eyes, th, accentC, 22, 24);
            drawPhysicsEye( EX, EY,  1, eyes, th, accentC, 22, 24);
            Gfx::canvas()->fillRect(Gfx::tf.X(-EX - 32), Gfx::tf.Y(EY - 32), Gfx::tf.L(64), Gfx::tf.L(27), th.bg);
            Gfx::canvas()->fillRect(Gfx::tf.X( EX - 32), Gfx::tf.Y(EY - 32), Gfx::tf.L(64), Gfx::tf.L(21), th.bg);
            Gfx::thickLine(-EX - 24, EY - 5, -EX + 24, EY - 5, 4.0f, accentC);
            Gfx::thickLine( EX - 24, EY - 11, EX + 24, EY - 11, 4.0f, accentC);
            Gfx::thickLine(-10, MY + 4, 12, MY, 3.0f, eyeStroke);
            break;

        case ExprId::SAD: {
            drawBase(th, eyes, th.tear, 0.7f, 6.0f);
            drawBrows(th, -6.0f, -48.0f, th.tear, true);
            drawPhysicsEye(-EX, EY, -1, eyes, th, th.tear, 22, 26);
            drawPhysicsEye( EX, EY,  1, eyes, th, th.tear, 22, 26);
            drawMouthFrown(th);
            float p = fmodf(t * 0.45f, 1.0f);
            Gfx::tear(-EX - 10, EY + 20 + p * 68, 7.0f, th.tear, th.highlight);
            break;
        }

        // ---------- Custom Engineer / Sandy Character Moods ----------

        case ExprId::DEEP_FOCUS: {
            // Calm laser-locked visor mood: cyan focus ring + sharp brows + calm steady eyes
            float pulse = 0.5f + 0.5f * sinf(t * 2.0f);
            uint16_t fc = lerp565(th.accent, th.highlight, pulse * 0.25f);
            Gfx::ring(0, 360, 118, 114, lerp565(th.bg, th.accent, 0.55f));
            drawWhiskers(th, 0.0f);
            drawNose(th, 0.0f);
            // Focused visor eye bars
            Gfx::canvas()->fillRoundRect(Gfx::tf.X(-EX - 24), Gfx::tf.Y(EY - 10), Gfx::tf.L(48), Gfx::tf.L(22), Gfx::tf.L(10), fc);
            Gfx::canvas()->fillRoundRect(Gfx::tf.X( EX - 24), Gfx::tf.Y(EY - 10), Gfx::tf.L(48), Gfx::tf.L(22), Gfx::tf.L(10), fc);
            // Subtle inner pupil lock
            Gfx::canvas()->fillCircle(Gfx::tf.X(-EX + eyes.gazeX() * 0.25f), Gfx::tf.Y(EY + 1), Gfx::tf.L(5.5f), th.eyeCore);
            Gfx::canvas()->fillCircle(Gfx::tf.X( EX + eyes.gazeX() * 0.25f), Gfx::tf.Y(EY + 1), Gfx::tf.L(5.5f), th.eyeCore);
            Gfx::canvas()->fillCircle(Gfx::tf.X(-EX - 6), Gfx::tf.Y(EY - 3), Gfx::tf.L(2.2f), th.highlight);
            Gfx::canvas()->fillCircle(Gfx::tf.X( EX - 6), Gfx::tf.Y(EY - 3), Gfx::tf.L(2.2f), th.highlight);
            drawBrows(th, 4.5f, -34.0f, th.accent, true);
            Gfx::thickLine(-10, MY + 4, 10, MY + 4, 2.8f, th.ink);
            // Tiny scanning dot along bottom
            float sx = -32.0f + 64.0f * (0.5f + 0.5f * sinf(t * 2.4f));
            Gfx::canvas()->fillCircle(Gfx::tf.X(sx), Gfx::tf.Y(68), Gfx::tf.L(3.0f), th.accent);
            break;
        }

        case ExprId::LATE_NIGHT: {
            // Warm cozy amber late-night grind with tiny blinking terminal cursor & coffee cup
            Gfx::tf.cy += sinf(t * 1.6f) * 1.8f;
            drawWhiskers(th, tw);
            drawNose(th, tw);
            drawPhysicsEye(-EX, EY + 2, -1, eyes, th, th.accent2, 22, 24, true, 0.35f);
            drawPhysicsEye( EX, EY + 2,  1, eyes, th, th.accent2, 22, 24, true, 0.35f);
            // Half-lids
            Gfx::canvas()->fillRect(Gfx::tf.X(-EX - 28), Gfx::tf.Y(EY - 28), Gfx::tf.L(56), Gfx::tf.L(16), th.bg);
            Gfx::canvas()->fillRect(Gfx::tf.X( EX - 28), Gfx::tf.Y(EY - 28), Gfx::tf.L(56), Gfx::tf.L(16), th.bg);
            Gfx::thickLine(-EX - 20, EY - 12, -EX + 20, EY - 12, 3.0f, th.accent2);
            Gfx::thickLine( EX - 20, EY - 12,  EX + 20, EY - 12, 3.0f, th.accent2);
            drawMouthW(th, tw);
            // Tiny coffee mug + blinking `>_`
            Gfx::coffeeCup(70, 56, 17, t, th);
            if (((static_cast<int>(t * 2.0f)) % 2) == 0) {
                Gfx::textC(">_", 120 - 66, 174, 2, th.accent2);
            } else {
                Gfx::textC("> ", 120 - 66, 174, 2, th.accent2);
            }
            break;
        }

        case ExprId::CAFFEINE: {
            // Wired wide-eyed jittery energy!
            Gfx::tf.cx += sinf(t * 38.0f) * 1.6f;
            Gfx::tf.cy += cosf(t * 46.0f) * 1.2f;
            drawBase(th, eyes, th.gold, 1.1f);
            drawPhysicsEye(-EX, EY, -1, eyes, th, th.gold, 26, 32);
            drawPhysicsEye( EX, EY,  1, eyes, th, th.gold, 26, 32);
            // Rapid zig-zag grin
            for (int i = 0; i < 6; i++) {
                float x0 = -16 + i * 5.5f, x1 = x0 + 5.5f;
                Gfx::thickLine(x0, MY + 4 + ((i & 1) ? -3 : 3), x1, MY + 4 + ((i & 1) ? 3 : -3), 2.5f, eyeStroke);
            }
            // Electric sparks around head
            float s1 = 10 + 4 * fabsf(sinf(t * 14));
            Gfx::twinkle(-88, -50, s1, th.gold);
            Gfx::twinkle( 88, -50, s1 * 0.85f, th.accent);
            Gfx::coffeeCup(0, -68, 16, t * 2.0f, th);
            break;
        }

        case ExprId::VICTORY: {
            // Celebratory bounce + sparkling stars + floating confetti!
            Gfx::tf.cy -= fabsf(sinf(t * 7.0f)) * 7.0f;
            drawBase(th, eyes, th.green, 1.3f);
            drawHappyEye(-EX, EY, -1, th, th.green);
            drawHappyEye( EX, EY,  1, th, th.green);
            drawMouthOpen(th, tw, 15.0f);
            const uint16_t conf[4] = {th.accent, th.accent2, th.green, th.heart};
            for (int k = 0; k < 8; k++) {
                float p = fmodf(t * 0.7f + k * 0.125f, 1.0f);
                float cx = -84 + (k * 24);
                float cy = -95 + p * 175;
                Gfx::canvas()->fillCircle(Gfx::tf.X(cx + sinf(t * 5 + k) * 6), Gfx::tf.Y(cy), Gfx::tf.L(3.8f), conf[k & 3]);
            }
            Gfx::twinkle(-78, -58, 10 + 4 * sinf(t * 8), th.gold);
            Gfx::twinkle( 78, -58, 10 + 4 * cosf(t * 8), th.gold);
            break;
        }

        case ExprId::CARROT:
        default: {
            // Classic ESCLabs tribute: happily munching a carrot
            drawBase(th, eyes, th.carrot, 1.2f + 0.14f * fabsf(sinf(t * 8.0f)));
            drawHappyEye(-EX, EY, -1, th, eyeStroke);
            drawHappyEye( EX, EY,  1, th, eyeStroke);
            float p = fmodf(t * 0.25f, 1.0f);
            float len = 68.0f * (1.0f - p) + 8.0f;
            float chew = fabsf(sinf(t * 8.0f)) * 3.8f;
            float mx = 6.0f, my = MY + 6.0f;
            float ax = 0.82f, ay = 0.57f;
            float tx = mx + ax * len, ty = my + ay * len;
            float w = 9.0f;
            Gfx::canvas()->fillTriangle(
                Gfx::tf.X(mx - ay * w), Gfx::tf.Y(my + ax * w),
                Gfx::tf.X(mx + ay * w), Gfx::tf.Y(my - ax * w),
                Gfx::tf.X(tx), Gfx::tf.Y(ty), th.carrot
            );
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
            Gfx::canvas()->fillEllipse(Gfx::tf.X(0), Gfx::tf.Y(MY + 4), Gfx::tf.L(10), Gfx::tf.L(5 + chew), rgb565(120, 28, 52));
            Gfx::thickLine(0, NY + 5 + tw, 0, MY - 1, 2.2f, eyeStroke);
            for (int k = 0; k < 3; k++) {
                float q = fmodf(t * 1.5f + k * 0.33f, 1.0f);
                Gfx::canvas()->fillCircle(Gfx::tf.X(-10 + k * 9 + q * 6), Gfx::tf.Y(MY + 14 + q * 48), Gfx::tf.L(2.4f), th.carrot);
            }
            break;
        }
    }
}

void drawMiniEyes(int cx, int cy, float t, const EyePhysics& eyes, const ColorTheme& th) {
    (void)t;
    int sep = 26;
    float open = eyes.eyelidOpen();
    int h = static_cast<int>(13.0f * open);
    if (h < 2) {
        Gfx::canvas()->drawLine(cx - sep - 10, cy, cx - sep + 10, cy, th.eye);
        Gfx::canvas()->drawLine(cx + sep - 10, cy, cx + sep + 10, cy, th.eye);
        return;
    }
    int lx = cx - sep;
    int rx = cx + sep;
    int gx = static_cast<int>(eyes.gazeX() * 0.3f);
    int gy = static_cast<int>(eyes.gazeY() * 0.25f);
    Gfx::canvas()->fillEllipse(lx, cy, 11, h, th.eye);
    Gfx::canvas()->fillEllipse(rx, cy, 11, h, th.eye);
    if (th.darkBg && h >= 6) {
        Gfx::canvas()->fillCircle(lx + gx, cy + gy, 5, th.accent);
        Gfx::canvas()->fillCircle(rx + gx, cy + gy, 5, th.accent);
        Gfx::canvas()->fillCircle(lx + gx, cy + gy, 3, th.eyeCore);
        Gfx::canvas()->fillCircle(rx + gx, cy + gy, 3, th.eyeCore);
    }
    // Tiny cute heart nose between mini eyes
    Gfx::canvas()->fillCircle(cx - 2, cy + 12, 2, th.nose);
    Gfx::canvas()->fillCircle(cx + 2, cy + 12, 2, th.nose);
    Gfx::canvas()->fillTriangle(cx - 4, cy + 13, cx + 4, cy + 13, cx, cy + 17, th.nose);
}
