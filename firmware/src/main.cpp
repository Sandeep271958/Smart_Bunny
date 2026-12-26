/*
  SMART BUNNY v2.1 — Organic Leporine Companion, Focus Instrument & Aura Studio Controller
  Hardware: ESP32-C3 SuperMini + GC9A01 1.28" 240x240 Round TFT
            + Tactile head button (GPIO 0) + Optional TTP223 touch pad (GPIO 7)

  Highlights:
    - Persistent two-way RFC 6455 WebSocket link to The Aura Studio (aura-hub.local)
      with auto-cached IP, HTTP fallback, Ping/Pong keepalive, and exponential backoff
    - Default Weather: Hyderabad (Aparna Zenon, 17.4102N, 78.3586E) via Open-Meteo
    - Smooth zero-extra-RAM mode transitions, top bezel breadcrumb arc, & live hold
      guidance pills so you never have to memorize button combos
    - Optional behind-the-case capacitive touch sensor for petting, double/triple pat
      combos, soothing cuddle holds (closed eyes + blush + purr halo!), & stuck guard
    - Multi-spring bunny physics, 24 moods, 13 cross-fading themes, 24-slot VFX pool

  Mode cycle (Hold button ~0.65s and release):
    FACES -> CLOCK -> FOCUS -> AURA -> TIMER -> STOPWATCH -> BREATHE -> THEME -> FACES
*/

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <esp_system.h>
#include <time.h>

#include "config.h"
#include "types.h"
#include "app_state.h"
#include "animation/themes.h"
#include "animation/eye_physics.h"
#include "animation/expressions.h"
#include "animation/particles.h"
#include "display/gfx_primitives.h"
#include "modes/clock_weather.h"
#include "modes/productivity.h"
#include "modes/aura_ui.h"
#include "net/net_manager.h"
#include "net/ota_manager.h"
#include "net/setup_portal.h"
#include "cli/serial_cli.h"

// Defer ESP-IDF OTA rollback verification until setup() & display init succeed!
extern "C" bool verifyRollbackLater() {
    return true;
}

// ---------- Display (240x236 canvas fits cleanly alongside WiFi on ESP32-C3!) ----------
static Arduino_DataBus* bus = new Arduino_HWSPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, GFX_NOT_DEFINED);
static Arduino_GFX* panel   = new Arduino_GC9A01(bus, TFT_RST, 0, true);
static Arduino_Canvas* cv   = new Arduino_Canvas(LCD_W, CANVAS_H, panel, 0, CANVAS_Y);

// ---------- Subsystems & Runtime State ----------
static EyePhysics eyes;
static ParticleSystem particles;
static ButtonFsm btnFsm;
static TouchFsm touchFsm;
static TouchFsm touchFsm2;
static DualTouchCoordinator dualTouch;
static PageTransition pageTrans;
static PomodoroState pomo;
static TimerState timerSt;
static StopwatchState sw;
static BreatheState breathe;

static AppMode mode = AppMode::FACES;
static AuraSubView auraSubView = AuraSubView::SCENES;
static int auraSelectedIdx = 0;

static uint32_t lastActivityMs = 0;
static uint32_t switchedAtMs = 0;
static uint32_t faceBadgeUntilMs = 0;
static uint32_t modeHudUntilMs = 0;
static uint32_t confirmRingUntilMs = 0;
static uint16_t confirmRingColor = 0;
static uint32_t modeAtMs = 0;
static uint32_t lastFrameMs = 0;
static uint32_t nextIdleEventMs = 0;
static uint32_t nextHydrateMs = 0;
static uint32_t hydrateToastUntilMs = 0;
static bool hydrateIsStretch = false;
static bool sleepingByIdle = false;

// Touch peek toast (Weather + Aura room status) & soothing cuddle / cheek-hug state
static uint32_t peekToastUntilMs = 0;
static uint8_t peekMode = 0; // 0=both, 1=weather only, 2=aura only
static bool cuddling = false;
static bool hugging = false;
static uint32_t lastCuddleHeartMs = 0;

// Deferred OTA rollback verification (marks valid once setup + frames + Net.start survive!)
static bool otaBootVerified = false;
static uint32_t bootCompleteMs = 0;
static uint32_t framesRendered = 0;

// Smooth theme cross-fade state
static ColorTheme themeFrom;
static ColorTheme themeTo;
static ColorTheme activeRenderTheme;
static uint32_t themeFadeStartMs = 0;
static uint16_t lastBorderBg = 0;

// Smooth gamma-curved backlight ramp state
static float blCurrent = 0.0f;
static uint8_t blLastPwm = 255;

// Live Aura reactivity change tracker
static bool prevAuraKnown = false;
static bool prevAuraMasterOn = true;
static char prevAuraPreset[28] = "";

// Contrast preset steps for AURA Balance sub-view
static constexpr int8_t kContrastSteps[] = {-30, -10, 0, 15, 35, 50};
static constexpr int kNumContrastSteps = sizeof(kContrastSteps) / sizeof(kContrastSteps[0]);

static bool isActiveWindow(uint32_t now, uint32_t untilMs) {
    return untilMs != 0 && static_cast<int32_t>(untilMs - now) > 0;
}

static void applyBacklightRamp(uint8_t targetLinear, float dtSec) {
    float alpha = (dtSec * 3.5f > 1.0f) ? 1.0f : (dtSec * 3.5f);
    blCurrent += (static_cast<float>(targetLinear) - blCurrent) * alpha;
    uint8_t pwm = gammaPwm(static_cast<uint8_t>(blCurrent + 0.5f));
    if (pwm != blLastPwm) {
        blLastPwm = pwm;
        analogWrite(TFT_BL, pwm);
    }
}

static void fillBorderRows(uint16_t bg) {
    if (bg == lastBorderBg) return;
    lastBorderBg = bg;
    panel->fillRect(0, 0, LCD_W, CANVAS_Y, bg);
    panel->fillRect(0, CANVAS_Y + CANVAS_H, LCD_W, LCD_H - CANVAS_Y - CANVAS_H, bg);
}

static void flashConfirmRing(uint16_t c, uint32_t ms = 750) {
    confirmRingColor = c;
    confirmRingUntilMs = millis() + ms;
}

static void setExpr(int idx, bool save, bool instant = false) {
    int n = static_cast<int>(ExprId::EXPR_COUNT);
    uint8_t clamped = static_cast<uint8_t>(((idx % n) + n) % n);
    AppState.cfg.exprIndex = clamped;
    ExprId target = static_cast<ExprId>(clamped);
    uint32_t now = millis();
    switchedAtMs = now;
    faceBadgeUntilMs = now + FACE_BADGE_MS;

    if (instant) {
        eyes.forceDisplayMood(target);
        eyes.triggerHop(0.6f);
    } else {
        eyes.requestMoodTransition(target, now);
    }

    if (target == ExprId::VICTORY || target == ExprId::STARSTRUCK) {
        particles.burstSparkles(0, -10, 8);
    } else if (target == ExprId::LOVE) {
        particles.burstHearts(0, 10, 6);
    } else if (target == ExprId::CARROT) {
        particles.burstCrumbs(8, 36, 4);
    } else if (target == ExprId::BOOP) {
        eyes.triggerBoop(now);
        particles.burstBoop(0, 16);
    } else if (target == ExprId::YAWN) {
        eyes.triggerYawn(now);
    }

    Serial.printf("[EXPR] %u: %s\n", clamped, exprName(target));
    if (save) AppState.saveUi();
}

static void setExprCli(int idx, bool save) {
    setExpr(idx, save, false);
}

static void setThemeIdx(int idx, bool save) {
    int n = static_cast<int>(ThemeId::THEME_COUNT);
    themeFrom = activeRenderTheme;
    AppState.cfg.themeIndex = static_cast<uint8_t>(((idx % n) + n) % n);
    themeTo = getTheme(AppState.cfg.themeIndex);
    themeFadeStartMs = millis();
    switchedAtMs = themeFadeStartMs;
    eyes.triggerBlink(themeFadeStartMs, false, false);
    Serial.printf("[THEME] %u: %s\n", AppState.cfg.themeIndex, themeTo.name);
    if (save) AppState.saveUi();
}

static void recordPetBond() {
    AppState.cfg.totalPets++;
    if (AppState.cfg.happiness < 100) AppState.cfg.happiness++;
    if ((AppState.cfg.totalPets % 5) == 0) AppState.saveStats();
}

static void triggerPetReaction() {
    uint32_t now = millis();
    sleepingByIdle = false;
    lastActivityMs = now;
    eyes.triggerPet(now);
    recordPetBond();

    if (eyes.petCombo() >= 3) {
        setExpr(static_cast<int>(ExprId::LOVE), false, false);
        particles.burstHearts(0, 0, 8);
        flashConfirmRing(activeRenderTheme.heart, 700);
    } else {
        setExpr(static_cast<int>(ExprId::BOOP), false, true);
        flashConfirmRing(activeRenderTheme.blush, 550);
    }
    Serial.printf("[BUNNY] Pet! combo=%u total=%lu happiness=%u%%\n",
                  eyes.petCombo(), static_cast<unsigned long>(AppState.cfg.totalPets), AppState.cfg.happiness);
}

static void triggerBoopReaction() {
    uint32_t now = millis();
    sleepingByIdle = false;
    lastActivityMs = now;
    setExpr(static_cast<int>(ExprId::BOOP), false, true);
}

static void triggerYawnReaction() {
    uint32_t now = millis();
    lastActivityMs = now;
    eyes.triggerYawn(now);
    faceBadgeUntilMs = now + 1800;
}

static void triggerHugReaction() {
    uint32_t now = millis();
    sleepingByIdle = false;
    lastActivityMs = now;
    recordPetBond();
    eyes.triggerPet(now);
    eyes.triggerSquash(0.14f);
    setExpr(static_cast<int>(ExprId::LOVE), false, false);
    particles.burstHearts(0, -4, 10);
    flashConfirmRing(activeRenderTheme.heart, 900);
}

static void stepAuraBrightness(int delta, const AuraState& auraSnap, const ColorTheme& th) {
    int next = (auraSnap.masterOn ? static_cast<int>(auraSnap.masterBri) : 0) + delta;
    if (next < 0) next = 0;
    if (next > 100) next = 100;
    Net.requestAuraBrightness(static_cast<uint8_t>(next));
    flashConfirmRing(next > 0 ? th.accent : th.muted, 420);
}

static void stepAuraContrast(int delta, const AuraState& auraSnap, const ColorTheme& th) {
    int next = static_cast<int>(auraSnap.contrastRatio) + delta;
    if (next < -50) next = -50;
    if (next > 50) next = 50;
    Net.requestAuraContrast(static_cast<int8_t>(next));
    flashConfirmRing(th.accent2, 420);
}

// Side-aware affectionate reaction: side = -1 (Left GPIO 7), +1 (Right GPIO 20), 0 (Single/Center)
static void triggerSidePat(int side, uint32_t now) {
    sleepingByIdle = false;
    lastActivityMs = now;
    if (side != 0) {
        eyes.setTargetGaze(static_cast<float>(side) * 11.5f, -1.5f);
        eyes.triggerTilt(static_cast<float>(side) * 9.5f, static_cast<float>(side) * 0.6f);
        eyes.triggerSniffBurst(now, 3, 1.2f);
        eyes.triggerBlink(now, true, false);
        eyes.triggerSquash(0.08f);
        particles.burstSparkles(static_cast<float>(side) * 44.0f, 8.0f, 5);
        recordPetBond();
    } else {
        triggerPetReaction();
    }
}

static void pushAuraScene(int idx);
static void toggleAuraMasterPower(const AuraState& auraSnap);
static void setMode(AppMode m);

static void handleStereoTouchEvent(StereoTouchEvent sev, uint32_t now, const AuraState& auraSnap, const ColorTheme& th) {
    if (sev == StereoTouchEvent::NONE) return;
    lastActivityMs = now;

    if (sleepingByIdle && mode == AppMode::FACES) {
        sleepingByIdle = false;
        setExpr(static_cast<int>(ExprId::HAPPY), false, false);
        eyes.triggerSniffBurst(now, 3, 1.25f);
        return;
    }

    switch (sev) {
        case StereoTouchEvent::STROKE_LR:
        case StereoTouchEvent::STROKE_RL: {
            int dir = (sev == StereoTouchEvent::STROKE_LR) ? 1 : -1;
            if (mode == AppMode::FACES) {
                recordPetBond();
                eyes.triggerTilt(static_cast<float>(dir) * 8.0f, static_cast<float>(dir) * 0.5f);
                eyes.triggerBlink(now, true, false);
                eyes.triggerHop(0.75f);
                particles.burstSparkles(static_cast<float>(dir) * 20.0f, -24.0f, 7);
                particles.burstHearts(0, -10, 3);
                flashConfirmRing(th.blush, 500);
            } else if (mode == AppMode::AURA || mode == AppMode::CLOCK) {
                pushAuraScene(auraSelectedIdx + dir);
            } else if (mode == AppMode::THEME) {
                setThemeIdx(AppState.cfg.themeIndex + dir, true);
            } else if (mode == AppMode::FOCUS) {
                particles.burstSparkles(0, -28, 6);
            }
            break;
        }
        case StereoTouchEvent::BOTH_TAP:
            if (mode == AppMode::FACES) triggerHugReaction();
            else if (mode == AppMode::AURA || mode == AppMode::CLOCK) toggleAuraMasterPower(auraSnap);
            else if (mode == AppMode::TIMER_DONE) setMode(AppMode::FACES);
            break;
        case StereoTouchEvent::BOTH_HOLD_START:
            cuddling = true;
            hugging = true;
            lastCuddleHeartMs = now;
            eyes.triggerSquash(0.14f);
            eyes.triggerBlink(now, true, false);
            recordPetBond();
            break;
        case StereoTouchEvent::BOTH_HOLD_LONG:
            cuddling = false;
            hugging = false;
            if (mode == AppMode::FACES) {
                sleepingByIdle = true;
                switchedAtMs = now;
                eyes.triggerYawn(now);
                flashConfirmRing(th.muted, 700);
            } else if (mode == AppMode::AURA || mode == AppMode::CLOCK) {
                toggleAuraMasterPower(auraSnap);
            }
            break;
        case StereoTouchEvent::BOTH_HOLD_END:
            hugging = false;
            cuddling = (touchFsm.isHolding() || touchFsm2.isHolding());
            if (!cuddling && !sleepingByIdle) eyes.triggerBlink(now, true, true);
            break;
        default:
            break;
    }
}

static void pushAuraScene(int idx) {
    int n = getNumAuraScenes();
    auraSelectedIdx = ((idx % n) + n) % n;
    if (AppState.cfg.auraEnabled) {
        Net.requestAuraScene(auraSelectedIdx);
        flashConfirmRing(getAuraScene(auraSelectedIdx).swatch565, 700);
    }
}

static void toggleAuraMasterPower(const AuraState& auraSnap) {
    if (!AppState.cfg.auraEnabled) return;
    bool next = !auraSnap.masterOn;
    Net.requestAuraMasterPower(next);
    flashConfirmRing(next ? activeRenderTheme.green : activeRenderTheme.muted, 700);
    eyes.triggerBlink(millis(), true, false);
}

static void setMode(AppMode m) {
    uint32_t now = millis();
    int oldIdx = modePageIndex(mode);
    int newIdx = modePageIndex(m);
    int8_t dir = (newIdx >= oldIdx) ? 1 : -1;
    if (mode != m) {
        pageTrans.trigger(now, PAGE_TRANSITION_MS, dir);
    }

    mode = m;
    modeAtMs = now;
    modeHudUntilMs = now + MODE_HUD_MS;
    sleepingByIdle = false;
    cuddling = false;
    hugging = false;
    eyes.setBreathOverride(-1.0f);

    if (m == AppMode::FACES) {
        switchedAtMs = now;
        faceBadgeUntilMs = now + FACE_BADGE_MS;
    } else if (m == AppMode::TIMER_SET) {
        timerSt.lastSetTapMs = now;
    } else if (m == AppMode::TIMER_DONE) {
        setExpr(static_cast<int>(ExprId::VICTORY), false, true);
        particles.burstConfetti(16);
    } else if (m == AppMode::AURA) {
        AuraState a = AppState.snapshotAura();
        int cur = findAuraSceneById(a.activePreset);
        if (cur >= 0) auraSelectedIdx = cur;
        auraSubView = AuraSubView::SCENES;
    } else if (m == AppMode::BREATHE && breathe.startMs == 0) {
        breathe.startMs = now;
        breathe.running = true;
    } else if (m == AppMode::THEME) {
        switchedAtMs = now;
    }
    Serial.printf("[MODE] %s\n", modeShortName(m));
}

static bool isBtnRawPressed() {
    return digitalRead(FACE_BTN) == LOW || digitalRead(BOOT_BTN) == LOW;
}

static const char* resetReasonStr() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON:  return "power on";
        case ESP_RST_SW:       return "software reset";
        case ESP_RST_PANIC:    return "panic";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT:      return "watchdog";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_USB:      return "USB reset";
        default:               return "other";
    }
}

static void handleTouchEvent(TouchEvent tev, int side, uint32_t now, const AuraState& auraSnap, const ColorTheme& th) {
    if (tev == TouchEvent::NONE) return;
    if (tev == TouchEvent::STUCK_RESET) {
        cuddling = false;
        hugging = false;
        Serial.printf("[TOUCH%d] Sensor held >15s — stuck guard tripped until released.\n", side == 1 ? 2 : 1);
        return;
    }

    lastActivityMs = now;

    if (sleepingByIdle && mode == AppMode::FACES &&
        (tev == TouchEvent::TAP || tev == TouchEvent::DOUBLE_TAP || tev == TouchEvent::HOLD_START)) {
        sleepingByIdle = false;
        setExpr(static_cast<int>(ExprId::HAPPY), false, false);
        eyes.triggerSniffBurst(now, 3, 1.25f);
        particles.burstSparkles(0, -14, 5);
        return;
    }

    if (isActiveWindow(now, hydrateToastUntilMs) && tev == TouchEvent::TAP) {
        hydrateToastUntilMs = 0;
        particles.burstSparkles(0, -40, 5);
        return;
    }

    if (tev == TouchEvent::HOLD_START) {
        cuddling = true;
        lastCuddleHeartMs = now;
        eyes.triggerBlink(now, true, false);
        eyes.triggerSniffBurst(now, 2, 0.9f);
        if (side != 0) eyes.triggerTilt(static_cast<float>(side) * 7.5f, 0.0f);
        if (mode == AppMode::FACES) recordPetBond();
        return;
    }
    if (tev == TouchEvent::HOLD_END) {
        if (cuddling && !hugging) {
            cuddling = false;
            eyes.triggerBlink(now, true, true);
        }
        return;
    }
    if (tev == TouchEvent::HOLD_LONG) {
        cuddling = false;
        hugging = false;
        if (mode == AppMode::FACES) {
            sleepingByIdle = true;
            switchedAtMs = now;
            eyes.triggerYawn(now);
            flashConfirmRing(th.muted, 650);
        } else if (mode == AppMode::CLOCK) {
            setMode(AppMode::BREATHE);
        } else if (mode == AppMode::AURA) {
            toggleAuraMasterPower(auraSnap);
        }
        return;
    }

    switch (mode) {
        case AppMode::FACES:
            if (tev == TouchEvent::TAP) {
                triggerSidePat(side, now);
            } else if (tev == TouchEvent::DOUBLE_TAP) {
                recordPetBond();
                setExpr(static_cast<int>(ExprId::LOVE), false, false);
                particles.burstHearts(static_cast<float>(side) * 18.0f, -4, 9);
                flashConfirmRing(th.heart, 700);
            } else if (tev == TouchEvent::TRIPLE_TAP) {
                recordPetBond();
                setExpr(static_cast<int>(ExprId::LAUGH), false, true);
                particles.burstConfetti(14);
                eyes.triggerCelebrate(now);
                flashConfirmRing(th.gold, 800);
            }
            break;

        case AppMode::CLOCK:
            if (tev == TouchEvent::TAP) {
                peekMode = (side == -1) ? 1 : ((side == 1) ? 2 : 0);
                peekToastUntilMs = now + TOUCH_PEEK_MS;
                eyes.triggerBlink(now, false, false);
            } else if (tev == TouchEvent::DOUBLE_TAP) {
                toggleAuraMasterPower(auraSnap);
            }
            break;

        case AppMode::FOCUS:
            if (tev == TouchEvent::TAP || tev == TouchEvent::DOUBLE_TAP) {
                particles.burstSparkles(static_cast<float>(side) * 28.0f, -28, 6);
                flashConfirmRing(th.accent, 400);
            }
            break;

        case AppMode::AURA:
            if (side != 0 && tev == TouchEvent::TAP) {
                if (auraSubView == AuraSubView::SCENES) pushAuraScene(auraSelectedIdx + side);
                else if (auraSubView == AuraSubView::BRIGHTNESS) stepAuraBrightness(side * 10, auraSnap, th);
                else if (auraSubView == AuraSubView::CONTRAST) stepAuraContrast(side * 10, auraSnap, th);
                else toggleAuraMasterPower(auraSnap);
            } else if (tev == TouchEvent::TAP || tev == TouchEvent::DOUBLE_TAP) {
                toggleAuraMasterPower(auraSnap);
            }
            break;

        case AppMode::TIMER_SET:
            if (side != 0 && tev == TouchEvent::TAP) {
                int opt = static_cast<int>(AppState.cfg.timerOptIdx) + side;
                AppState.cfg.timerOptIdx = static_cast<uint8_t>(((opt % NUM_TIMER_OPTIONS) + NUM_TIMER_OPTIONS) % NUM_TIMER_OPTIONS);
                timerSt.lastSetTapMs = now;
                AppState.saveUi();
            }
            break;

        case AppMode::THEME:
            if (side != 0 && tev == TouchEvent::TAP) {
                setThemeIdx(AppState.cfg.themeIndex + side, true);
            } else if (tev == TouchEvent::TAP) {
                eyes.triggerBlink(now, true, false);
                flashConfirmRing(th.blush, 350);
            }
            break;

        case AppMode::TIMER_DONE:
            setMode(AppMode::FACES);
            break;

        default:
            if (tev == TouchEvent::TAP) {
                eyes.triggerBlink(now, true, false);
                flashConfirmRing(th.blush, 350);
            }
            break;
    }
}

static void handleButtonEvent(BtnEvent ev, uint32_t now, const AuraState& auraSnap, const ColorTheme& th) {
    if (ev == BtnEvent::NONE) return;
    lastActivityMs = now;

    if (isActiveWindow(now, hydrateToastUntilMs) && ev == BtnEvent::SHORT) {
        hydrateToastUntilMs = 0;
        return;
    }

    if (sleepingByIdle && mode == AppMode::FACES && (ev == BtnEvent::SHORT || ev == BtnEvent::DOUBLE)) {
        sleepingByIdle = false;
        setExpr(static_cast<int>(ExprId::HAPPY), false, false);
        eyes.triggerSniffBurst(now, 3, 1.2f);
        return;
    }

    switch (mode) {
        case AppMode::FACES:
            if (ev == BtnEvent::SHORT) setExpr(AppState.cfg.exprIndex + 1, true, false);
            else if (ev == BtnEvent::DOUBLE) triggerPetReaction();
            else if (ev == BtnEvent::LONG) setMode(AppMode::CLOCK);
            else if (ev == BtnEvent::VLONG) {
                AppState.cfg.autoCycle = !AppState.cfg.autoCycle;
                AppState.saveUi();
                flashConfirmRing(AppState.cfg.autoCycle ? th.green : th.muted);
                Serial.printf("[FACES] Auto cycle %s\n", AppState.cfg.autoCycle ? "ON" : "OFF");
            }
            break;

        case AppMode::CLOCK:
            if (ev == BtnEvent::SHORT) {
                AppState.cfg.clockView = (AppState.cfg.clockView + 1) % static_cast<uint8_t>(ClockView::VIEW_COUNT);
                AppState.saveUi();
            } else if (ev == BtnEvent::DOUBLE) {
                toggleAuraMasterPower(auraSnap);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::FOCUS);
            } else if (ev == BtnEvent::VLONG) {
                AppState.cfg.clock24h = !AppState.cfg.clock24h;
                AppState.saveTz();
                flashConfirmRing(th.accent);
            }
            break;

        case AppMode::FOCUS:
            if (ev == BtnEvent::SHORT) {
                bool wasIdle = (pomo.phase == PomoPhase::IDLE);
                pomoToggle(pomo, now);
                if (wasIdle && AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) {
                    pushAuraScene(auraFocusSceneIdx());
                }
            } else if (ev == BtnEvent::DOUBLE && pomo.phase != PomoPhase::IDLE) {
                uint8_t idx = AppState.cfg.pomoPreset & 1;
                if (pomo.phase == PomoPhase::FOCUS) {
                    pomo.phase = PomoPhase::BREAK;
                    pomo.totalSec = static_cast<uint32_t>(POMO_BREAK_MIN[idx]) * 60UL;
                    if (AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) pushAuraScene(auraBreakSceneIdx());
                } else {
                    pomo.phase = PomoPhase::FOCUS;
                    pomo.totalSec = static_cast<uint32_t>(POMO_FOCUS_MIN[idx]) * 60UL;
                    if (AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) pushAuraScene(auraFocusSceneIdx());
                }
                pomo.remainingSec = pomo.totalSec;
                pomo.running = true;
                pomo.lastTickMs = now;
                flashConfirmRing(pomo.phase == PomoPhase::BREAK ? th.accent2 : th.accent);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::AURA);
            } else if (ev == BtnEvent::VLONG) {
                if (pomo.phase == PomoPhase::IDLE) {
                    AppState.cfg.pomoPreset = (AppState.cfg.pomoPreset + 1) & 1;
                    AppState.saveUi();
                    pomoApplyPreset(pomo, AppState.cfg.pomoPreset);
                    flashConfirmRing(th.accent);
                } else {
                    pomoReset(pomo);
                    flashConfirmRing(th.muted);
                }
            }
            break;

        case AppMode::AURA:
            if (ev == BtnEvent::LONG) {
                setMode(AppMode::TIMER_SET);
            } else if (ev == BtnEvent::DOUBLE) {
                auraSubView = static_cast<AuraSubView>(
                    (static_cast<uint8_t>(auraSubView) + 1) % static_cast<uint8_t>(AuraSubView::VIEW_COUNT)
                );
                pageTrans.trigger(now, 210, 1);
            } else if (ev == BtnEvent::SHORT) {
                if (auraSubView == AuraSubView::SCENES) {
                    pushAuraScene(auraSelectedIdx + 1);
                } else if (auraSubView == AuraSubView::BRIGHTNESS) {
                    uint8_t nextBri = auraSnap.masterOn ? static_cast<uint8_t>(auraSnap.masterBri + 15) : 25;
                    if (nextBri > 100) nextBri = 10;
                    Net.requestAuraBrightness(nextBri);
                    flashConfirmRing(th.accent, 450);
                } else if (auraSubView == AuraSubView::CONTRAST) {
                    int curIdx = 2;
                    int bestDiff = 999;
                    for (int i = 0; i < kNumContrastSteps; i++) {
                        int d = abs(static_cast<int>(auraSnap.contrastRatio) - static_cast<int>(kContrastSteps[i]));
                        if (d < bestDiff) { bestDiff = d; curIdx = i; }
                    }
                    int8_t nextC = kContrastSteps[(curIdx + 1) % kNumContrastSteps];
                    Net.requestAuraContrast(nextC);
                    flashConfirmRing(th.accent2, 450);
                } else if (auraSubView == AuraSubView::LIVE_ROOM) {
                    AppState.cfg.auraMirrorTheme = !AppState.cfg.auraMirrorTheme;
                    AppState.saveAura();
                    flashConfirmRing(AppState.cfg.auraMirrorTheme ? th.green : th.muted, 600);
                }
            } else if (ev == BtnEvent::VLONG) {
                if (auraSubView == AuraSubView::LIVE_ROOM) {
                    AppState.cfg.auraEnabled = !AppState.cfg.auraEnabled;
                    AppState.saveAura();
                    flashConfirmRing(AppState.cfg.auraEnabled ? th.green : th.muted);
                } else {
                    toggleAuraMasterPower(auraSnap);
                }
            }
            break;

        case AppMode::TIMER_SET:
            if (ev == BtnEvent::SHORT) {
                AppState.cfg.timerOptIdx = (AppState.cfg.timerOptIdx + 1) % NUM_TIMER_OPTIONS;
                timerSt.lastSetTapMs = now;
                AppState.saveUi();
            } else if (ev == BtnEvent::DOUBLE) {
                timerStart(timerSt, AppState.cfg.timerOptIdx, now);
                setMode(AppMode::TIMER_RUN);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::STOPWATCH);
            }
            break;

        case AppMode::TIMER_RUN:
            if (ev == BtnEvent::SHORT) {
                if (timerSt.paused) {
                    timerSt.endMs = now + timerSt.leftAtPauseMs;
                    timerSt.paused = false;
                } else {
                    timerSt.leftAtPauseMs = timerLeftMs(timerSt, now);
                    timerSt.paused = true;
                }
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::TIMER_SET);
            }
            break;

        case AppMode::TIMER_DONE:
            if (ev == BtnEvent::SHORT || ev == BtnEvent::DOUBLE || ev == BtnEvent::LONG) {
                setMode(AppMode::FACES);
            }
            break;

        case AppMode::STOPWATCH:
            if (ev == BtnEvent::SHORT) {
                if (sw.running) { sw.accumMs += elapsedMs(now, sw.startMs); sw.running = false; }
                else { sw.startMs = now; sw.running = true; }
            } else if (ev == BtnEvent::DOUBLE && sw.running) {
                swRecordLap(sw, now);
                flashConfirmRing(th.green, 350);
            } else if (ev == BtnEvent::VLONG && !sw.running) {
                swReset(sw);
                flashConfirmRing(th.accent);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::BREATHE);
            }
            break;

        case AppMode::BREATHE:
            if (ev == BtnEvent::SHORT) {
                if (breathe.running) {
                    breathe.pauseElapsedMs = elapsedMs(now, breathe.startMs);
                    breathe.running = false;
                } else {
                    breathe.startMs = now - breathe.pauseElapsedMs;
                    breathe.running = true;
                }
            } else if (ev == BtnEvent::DOUBLE) {
                AppState.cfg.breatheProto = static_cast<uint8_t>(
                    (AppState.cfg.breatheProto + 1) % static_cast<uint8_t>(BreatheProtocol::PROTO_COUNT)
                );
                AppState.saveUi();
                breathe.startMs = now;
                breathe.pauseElapsedMs = 0;
                breathe.running = true;
                flashConfirmRing(th.accent, 500);
            } else if (ev == BtnEvent::VLONG) {
                breathe.startMs = now;
                breathe.pauseElapsedMs = 0;
                breathe.running = true;
                flashConfirmRing(th.green);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::THEME);
            }
            break;

        case AppMode::THEME:
            if (ev == BtnEvent::SHORT) {
                setThemeIdx(AppState.cfg.themeIndex + 1, true);
            } else if (ev == BtnEvent::DOUBLE) {
                AppState.cfg.auraMirrorTheme = !AppState.cfg.auraMirrorTheme;
                AppState.saveAura();
                flashConfirmRing(AppState.cfg.auraMirrorTheme ? th.green : th.muted, 600);
            } else if (ev == BtnEvent::VLONG) {
                AppState.cfg.nightEnabled = !AppState.cfg.nightEnabled;
                AppState.saveNight();
                flashConfirmRing(AppState.cfg.nightEnabled ? th.accent2 : th.muted);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::FACES);
            }
            break;

        default:
            setMode(AppMode::FACES);
            break;
    }
}

static void stepAutonomousLife(uint32_t now, ExprId activeExpr, bool isNight, const WeatherState& wx, const AuraState& auraSnap) {
    // 1. Live instant reaction when The Aura Studio changes from phone/laptop!
    if (AppState.cfg.auraEnabled && auraSnap.online) {
        if (prevAuraKnown) {
            if (prevAuraMasterOn && !auraSnap.masterOn) {
                eyes.triggerYawn(now);
                eyes.setTargetDilation(1.42f);
            } else if (!prevAuraMasterOn && auraSnap.masterOn) {
                eyes.triggerHop(0.75f);
                eyes.triggerSniffBurst(now, 3, 1.1f);
                particles.burstSparkles(0, -18, 5);
            } else if (auraSnap.activePreset[0] && strcmp(prevAuraPreset, auraSnap.activePreset) != 0) {
                eyes.triggerBlink(now, false, false);
                eyes.triggerSniffBurst(now, 2, 0.9f);
            }
        }
        prevAuraKnown = true;
        prevAuraMasterOn = auraSnap.masterOn;
        strncpy(prevAuraPreset, auraSnap.activePreset, sizeof(prevAuraPreset) - 1);
        prevAuraPreset[sizeof(prevAuraPreset) - 1] = '\0';
    }

    // Continuous cozy heart stream while user cuddles or cups both cheeks!
    if (cuddling && elapsedMs(now, lastCuddleHeartMs) >= (hugging ? 360u : 520u)) {
        lastCuddleHeartMs = now;
        particles.burstHearts(0, 8, hugging ? 3 : 2);
        eyes.triggerSniffBurst(now, hugging ? 3 : 2, 0.72f);
    }

    // 3. Autonomous idle micro-events (yawn / sniff / curious head-tilt / thunder startle)
    if (mode == AppMode::FACES && !cuddling && timeReached(now, nextIdleEventMs)) {
        uint32_t roll = esp_random() % 100;
        if (sleepingByIdle || isNight || activeExpr == ExprId::SLEEPY || activeExpr == ExprId::COZY) {
            if (roll < 42) eyes.triggerYawn(now);
            else eyes.triggerSniffBurst(now, 2, 0.7f);
            nextIdleEventMs = now + 26000UL + (esp_random() % 28000UL);
        } else if (activeExpr == ExprId::CHILL || activeExpr == ExprId::CURIOUS) {
            if (roll < 22) eyes.triggerYawn(now);
            else if (roll < 60) {
                float dir = (esp_random() & 1) ? 9.5f : -9.5f;
                eyes.triggerTilt(dir, dir * 0.15f);
                eyes.triggerSniffBurst(now, 3, 1.15f);
            } else {
                eyes.triggerHop(0.45f);
            }
            nextIdleEventMs = now + 14000UL + (esp_random() % 18000UL);
        } else if (activeExpr == ExprId::RAINY || (wx.valid && wx.wmoCode >= 95 && roll < 20)) {
            eyes.triggerStartle(now);
            nextIdleEventMs = now + 18000UL + (esp_random() % 16000UL);
        } else {
            nextIdleEventMs = now + 16000UL + (esp_random() % 18000UL);
        }
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(FACE_BTN, INPUT_PULLUP);
    pinMode(BOOT_BTN, INPUT_PULLUP);
    pinMode(TFT_BL, OUTPUT);
    analogWrite(TFT_BL, 0);
    delay(1200);

    Serial.println("\n=== SMART BUNNY v" SMART_BUNNY_VERSION " ===");
    Serial.printf("Reset: %s | Heap: %lu bytes (max block %lu, canvas needs %u)\n",
                  resetReasonStr(),
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getMaxAllocHeap()),
                  static_cast<unsigned>(LCD_W * CANVAS_H * 2));

    if (!cv->begin(40000000)) {
        while (true) {
            Serial.printf("Display init FAILED (largest block %lu)\n",
                          static_cast<unsigned long>(ESP.getMaxAllocHeap()));
            delay(2000);
        }
    }
    Gfx::bind(cv);
    AppState.load();

    // Configure optional behind-case capacitive touch pad safely (non-strapping GPIO 7!)
    if (AppState.cfg.touchEnabled) {
        pinMode(AppState.cfg.touchPin, AppState.cfg.touchActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
        Serial.printf("[TOUCH1] Enabled on GPIO %u (%s)\n",
                      AppState.cfg.touchPin,
                      AppState.cfg.touchActiveHigh ? "active-HIGH" : "active-LOW");
    }
    if (AppState.cfg.touch2Enabled) {
        pinMode(AppState.cfg.touch2Pin, AppState.cfg.touch2ActiveHigh ? INPUT_PULLDOWN : INPUT_PULLUP);
        Serial.printf("[TOUCH2] Stereo pad enabled on GPIO %u (%s)\n",
                      AppState.cfg.touch2Pin,
                      AppState.cfg.touch2ActiveHigh ? "active-HIGH" : "active-LOW");
    }

    themeFrom = getTheme(AppState.cfg.themeIndex);
    themeTo = themeFrom;
    activeRenderTheme = themeFrom;
    fillBorderRows(activeRenderTheme.bg);

    if (isBtnRawPressed()) {
        analogWrite(TFT_BL, gammaPwm(BL_NORMAL));
        runSetupPortalBlocking();
    }

    uint32_t now = millis();
    eyes.reset(now);
    eyes.forceDisplayMood(static_cast<ExprId>(AppState.cfg.exprIndex));
    eyes.triggerBlink(now, true, false);
    eyes.triggerSniffBurst(now + 450, 3, 1.15f);
    btnFsm.reset();
    touchFsm.reset();
    touchFsm2.reset();
    dualTouch.reset();
    pageTrans.trigger(now, PAGE_TRANSITION_MS, 1);
    pomoApplyPreset(pomo, AppState.cfg.pomoPreset);

    lastActivityMs = now;
    switchedAtMs = now;
    faceBadgeUntilMs = now + FACE_BADGE_MS;
    modeHudUntilMs = now + MODE_HUD_MS;
    nextHydrateMs = now + HYDRATE_NUDGE_MS;
    nextIdleEventMs = now + 12000UL;
    blCurrent = 40.0f;

    Serial.printf("[WX] Default city: %s (%.4f, %.4f)\n",
                  AppState.cfg.cityName, AppState.cfg.weatherLat, AppState.cfg.weatherLon);
    Serial.printf("[OTA] Running partition: %s (dual-OTA rollback protection active)\n",
                  Ota.activePartitionLabel());
    Serial.println("Type 'help' for CLI commands (pet, touch, ota, otaweb, Aura Studio).");
    bootCompleteMs = now;
}

void loop() {
    uint32_t now = millis();
    if (!Net.isStarted() && now > WIFI_START_DELAY_MS) {
        Net.start();
    }

    // Start ArduinoOTA once Wi-Fi connects; service it on main thread so display progress is race-free
    if (Net.isConnected() && !Ota.isActive()) {
        Ota.begin();
    }
    if (Ota.isActive()) {
        Ota.handle();
        if (Ota.isUpdating()) {
            delay(1);
            return;
        }
    }

    WeatherState wxSnap = AppState.snapshotWeather();
    AuraState auraSnap = AppState.snapshotAura();

    // 1. Multi-gesture button + optional behind-case capacitive touch pad!
    BtnEvent ev = btnFsm.update(isBtnRawPressed(), now);
    eyes.setPressAnticipation(btnFsm.isPressed() || cuddling);
    handleButtonEvent(ev, now, auraSnap, activeRenderTheme);

    if (AppState.cfg.touchEnabled || AppState.cfg.touch2Enabled) {
        bool raw1 = AppState.cfg.touchEnabled ? (digitalRead(AppState.cfg.touchPin) == HIGH) : false;
        bool raw2 = AppState.cfg.touch2Enabled ? (digitalRead(AppState.cfg.touch2Pin) == HIGH) : false;
        TouchEvent tev1 = AppState.cfg.touchEnabled
            ? touchFsm.update(raw1, AppState.cfg.touchActiveHigh, now) : TouchEvent::NONE;
        TouchEvent tev2 = AppState.cfg.touch2Enabled
            ? touchFsm2.update(raw2, AppState.cfg.touch2ActiveHigh, now) : TouchEvent::NONE;

        if (AppState.cfg.touchEnabled && AppState.cfg.touch2Enabled) {
            StereoTouchEvent sev = dualTouch.update(touchFsm.isTouched(), touchFsm2.isTouched(), now);
            if (sev != StereoTouchEvent::NONE) {
                touchFsm.clearPendingTaps();
                touchFsm2.clearPendingTaps();
                handleStereoTouchEvent(sev, now, auraSnap, activeRenderTheme);
            }
            if (!dualTouch.shouldSuppressSingleTap(now) ||
                tev1 == TouchEvent::STUCK_RESET || tev2 == TouchEvent::STUCK_RESET) {
                handleTouchEvent(tev1, -1, now, auraSnap, activeRenderTheme);
                handleTouchEvent(tev2,  1, now, auraSnap, activeRenderTheme);
            }
        } else if (AppState.cfg.touchEnabled) {
            handleTouchEvent(tev1, 0, now, auraSnap, activeRenderTheme);
        } else {
            handleTouchEvent(tev2, 0, now, auraSnap, activeRenderTheme);
        }
    }

    CliCallbacks cb = {
        setMode,
        setExprCli,
        setThemeIdx,
        pushAuraScene,
        triggerPetReaction,
        triggerBoopReaction,
        triggerYawnReaction,
        triggerHugReaction,
        runSetupPortalBlocking,
        runWebOtaBlocking
    };
    pollSerialCli(cb, mode);

    // 2. Time & circadian snapshot
    struct tm localTime = {};
    bool timeValid = AppState.cfg.wifiSsid[0] && getLocalTime(&localTime, 0);
    bool isNight = AppState.isNightNow(&localTime, timeValid);

    // 3. Background timers (Pomodoro, Quick Timer, Hydration nudge)
    bool enteredFocus = false, enteredBreak = false;
    if (pomoUpdate(pomo, now, localTime, timeValid, enteredFocus, enteredBreak)) {
        flashConfirmRing(activeRenderTheme.green, 2500);
        particles.burstConfetti(18);
        eyes.triggerCelebrate(now);
        if (AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) {
            pushAuraScene(auraBreakSceneIdx());
        }
        hydrateToastUntilMs = now + 9000;
        hydrateIsStretch = true;
    } else if (enteredFocus && AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) {
        pushAuraScene(auraFocusSceneIdx());
    }

    if (mode == AppMode::TIMER_SET && !btnFsm.isPressed() && elapsedMs(now, timerSt.lastSetTapMs) >= TIMER_START_DELAY_MS) {
        timerStart(timerSt, AppState.cfg.timerOptIdx, now);
        setMode(AppMode::TIMER_RUN);
    } else if (mode == AppMode::TIMER_RUN && timerLeftMs(timerSt, now) == 0) {
        setMode(AppMode::TIMER_DONE);
    } else if (mode == AppMode::TIMER_DONE && elapsedMs(now, modeAtMs) > 60000UL) {
        setMode(AppMode::FACES);
    }

    if (AppState.cfg.hydrateEnabled && !isNight && pomo.phase != PomoPhase::FOCUS && timeReached(now, nextHydrateMs)) {
        nextHydrateMs = now + HYDRATE_NUDGE_MS;
        hydrateToastUntilMs = now + HYDRATE_SHOW_MS;
        hydrateIsStretch = !hydrateIsStretch;
        eyes.triggerBlink(now, false, true);
    }

    // 4. Smart auto-cycle & idle sleep
    if (mode == AppMode::FACES && !cuddling) {
        if (!sleepingByIdle && elapsedMs(now, lastActivityMs) > AppState.cfg.idleSleepMs) {
            sleepingByIdle = true;
            switchedAtMs = now;
            eyes.triggerYawn(now);
        } else if (!sleepingByIdle && AppState.cfg.autoCycle && elapsedMs(now, switchedAtMs) > AUTO_CYCLE_MS) {
            int n = static_cast<int>(ExprId::EXPR_COUNT);
            int pick = esp_random() % (n - 1);
            if (pick >= AppState.cfg.exprIndex) pick++;
            if (timeValid && circadianFromHour(localTime.tm_hour) == CircadianPeriod::NIGHT && (esp_random() % 100) < 45) {
                pick = (esp_random() & 1) ? static_cast<int>(ExprId::LATE_NIGHT) : static_cast<int>(ExprId::COZY);
            } else if (wxSnap.valid && isRainWmo(wxSnap.wmoCode) && (esp_random() % 100) < 35) {
                pick = static_cast<int>(ExprId::RAINY);
            }
            setExpr(pick, false, false);
        }
    }

    // 5. Frame-paced render loop
    if (elapsedMs(now, lastFrameMs) < FRAME_INTERVAL_MS) {
        vTaskDelay(pdMS_TO_TICKS(2));
        return;
    }
    uint32_t dtMs = elapsedMs(now, lastFrameMs);
    lastFrameMs = now;
    float dtFrames = static_cast<float>(dtMs) / 16.666f;
    float dtSec = (dtMs > 100) ? 0.1f : (static_cast<float>(dtMs) * 0.001f);

    bool dimMode = isNight || sleepingByIdle ||
                   (mode == AppMode::FACES && static_cast<ExprId>(AppState.cfg.exprIndex) == ExprId::SLEEPY);
    applyBacklightRamp(isNight ? BL_DIM_NIGHT : (dimMode ? BL_DIM_SLEEPY : BL_NORMAL), dtSec);

    // Smooth theme cross-fade + optional Aura Mirror live room tint!
    float fadeT = static_cast<float>(elapsedMs(now, themeFadeStartMs)) / static_cast<float>(THEME_FADE_MS);
    ColorTheme baseTheme = (fadeT >= 1.0f) ? themeTo : lerpTheme(themeFrom, themeTo, fadeT);
    bool hasAuraAccent = AppState.cfg.auraEnabled && auraSnap.online && auraSnap.masterOn && auraSnap.hasDeskColor;
    if (AppState.cfg.auraMirrorTheme && AppState.cfg.auraEnabled && auraSnap.online) {
        uint16_t bulbC = auraSnap.wizLeft.power ? auraSnap.wizLeft.color565 : auraSnap.deskColor565;
        activeRenderTheme = buildAuraMirrorTheme(baseTheme, auraSnap.deskColor565, bulbC,
                                                 auraSnap.masterBri, auraSnap.masterOn);
    } else {
        activeRenderTheme = baseTheme;
    }
    fillBorderRows(activeRenderTheme.bg);

    // Ambient light pupil reflex
    float ambient = isNight ? 0.18f : (auraSnap.online ? (auraSnap.masterOn ? (0.25f + 0.75f * auraSnap.masterBri / 100.0f) : 0.12f) : 0.72f);
    eyes.setAmbientLight(ambient);

    ExprId targetExpr = cuddling
        ? ExprId::SHY
        : (sleepingByIdle ? ExprId::SLEEPY : static_cast<ExprId>(AppState.cfg.exprIndex));
    stepAutonomousLife(now, targetExpr, isNight, wxSnap, auraSnap);
    eyes.updateForMood(now, dtFrames, targetExpr);

    if (mode == AppMode::FACES || mode == AppMode::CLOCK || mode == AppMode::TIMER_DONE) {
        particles.emitWeatherAmbient(wxSnap.valid ? wxSnap.wmoCode : 3,
                                     wxSnap.valid ? wxSnap.isDay : !isNight,
                                     isNight, dtSec, AppState.cfg.weatherFx);
        if (mode == AppMode::FACES && eyes.activeDisplayMood() == ExprId::MUSIC) {
            particles.emitMusicNotes(dtSec);
        }
    }
    particles.update(dtSec);

    float transSlideY = pageTrans.slideOffsetY(now);
    float transSweep = pageTrans.ringSweep(now);

    cv->fillScreen(activeRenderTheme.bg);

    if (mode == AppMode::FACES || mode == AppMode::TIMER_DONE) {
        Gfx::tf.reset();
        Gfx::tf.scaleX = eyes.scaleX();
        Gfx::tf.scaleY = eyes.scaleY();
        Gfx::tf.setTiltRad(eyes.headTiltRad());
        Gfx::tf.cx = SCREEN_CX;
        Gfx::tf.cy = SCREEN_CY + eyes.bobY() + transSlideY;

        drawExpression(
            eyes.activeDisplayMood(), now * 0.001f, eyes, activeRenderTheme,
            hasAuraAccent, auraSnap.deskColor565,
            &particles, Net.isConnected(), auraSnap.online
        );

        Gfx::tf.reset();
        if (cuddling) {
            float purr = 0.5f + 0.5f * fastSin(static_cast<float>(now) * 0.008f);
            Gfx::glowHalo(119, 108, activeRenderTheme.bg, activeRenderTheme.heart,
                          static_cast<uint8_t>(65 + purr * 65));
        }
        if (mode == AppMode::TIMER_DONE) {
            drawTimerDoneOverlay(now, activeRenderTheme);
        } else if (isActiveWindow(now, faceBadgeUntilMs) && !sleepingByIdle && !cuddling) {
            Gfx::pillBadge(exprName(targetExpr), SCREEN_CX, 200, 1,
                           activeRenderTheme.surface, activeRenderTheme.ink, activeRenderTheme.accent);
        }
    } else if (mode == AppMode::CLOCK) {
        drawClockScreen(now, localTime, timeValid, Net.isConnected(), wxSnap, auraSnap, eyes, &particles, activeRenderTheme);
    } else if (mode == AppMode::FOCUS) {
        drawPomodoroScreen(pomo, auraSnap, now, activeRenderTheme);
    } else if (mode == AppMode::AURA) {
        drawAuraScreen(auraSelectedIdx, auraSubView, auraSnap, now, Net.isConnected(), activeRenderTheme);
    } else if (mode == AppMode::TIMER_SET) {
        drawTimerSetScreen(timerSt, AppState.cfg.timerOptIdx, btnFsm.isPressed(), now, activeRenderTheme);
    } else if (mode == AppMode::TIMER_RUN) {
        drawTimerRunScreen(timerSt, AppState.cfg.timerOptIdx, now, activeRenderTheme);
    } else if (mode == AppMode::STOPWATCH) {
        drawStopwatchScreen(sw, now, activeRenderTheme);
    } else if (mode == AppMode::BREATHE) {
        drawBreatheScreen(breathe, static_cast<BreatheProtocol>(AppState.cfg.breatheProto), now, activeRenderTheme);
    } else if (mode == AppMode::THEME) {
        drawThemeScreen(now, switchedAtMs, eyes, activeRenderTheme);
    }

    // Smooth radial iris accent sweep during mode transition (zero extra framebuffer!)
    if (transSweep < 0.99f) {
        Gfx::ring(270.0f - 180.0f * transSweep, 270.0f + 180.0f * transSweep,
                  119, 113, activeRenderTheme.accent);
    }

    // Brief curved 8-segment mode breadcrumb arc + mode pill after switching pages
    uint32_t holdMs = btnFsm.holdMs();
    if (holdMs >= 180 || isActiveWindow(now, modeHudUntilMs)) {
        Gfx::modeBreadcrumbArc(modePageIndex(mode), 8, activeRenderTheme.accent, activeRenderTheme.track);
    }

    // Touch peek overlay on Clock (compact so it stays safely inside round 240x240 bezel!)
    if (isActiveWindow(now, peekToastUntilMs)) {
        char peek[32];
        bool wantWx = (peekMode == 0 || peekMode == 1);
        bool wantAura = (peekMode == 0 || peekMode == 2);
        if (wantWx && wantAura && wxSnap.valid && auraSnap.online) {
            snprintf(peek, sizeof(peek), "%dC %.6s | %s %u%%",
                     static_cast<int>(lroundf(wxSnap.tempC)),
                     wxSnap.label[0] ? wxSnap.label : "",
                     auraSnap.masterOn ? "ON" : "OFF",
                     auraSnap.masterBri);
        } else if (wantWx && wxSnap.valid) {
            snprintf(peek, sizeof(peek), "%.9s %dC %.6s",
                     AppState.cfg.cityName, static_cast<int>(lroundf(wxSnap.tempC)), wxSnap.label);
        } else if (wantAura && auraSnap.online) {
            snprintf(peek, sizeof(peek), "AURA %s %u%%",
                     auraSnap.masterOn ? "ON" : "OFF", auraSnap.masterBri);
        } else if (wantAura && !wantWx) {
            snprintf(peek, sizeof(peek), "AURA OFFLINE");
        } else {
            snprintf(peek, sizeof(peek), "%.9s | OFFLINE", AppState.cfg.cityName);
        }
        Gfx::pillBadge(peek, SCREEN_CX, 46, 1,
                       activeRenderTheme.surface, activeRenderTheme.ink, activeRenderTheme.accent);
    }

    // Hydration / stretch nudge overlay pill
    if (isActiveWindow(now, hydrateToastUntilMs)) {
        Gfx::pillBadge(hydrateIsStretch ? "STRETCH!" : "SIP WATER!",
                       SCREEN_CX, 28, 1,
                       activeRenderTheme.surface, activeRenderTheme.accent2, activeRenderTheme.accent2);
    }

    // Confirmation ring flash
    if (isActiveWindow(now, confirmRingUntilMs)) {
        Gfx::ring(0, 360, 119, 113, confirmRingColor);
    }

    // Live interactive hold guidance overlays (never have to memorize button timings!)
    if (holdMs >= ButtonFsm::LONG_MS) {
        const char* vlongHint = (mode == AppMode::STOPWATCH && sw.running)
            ? ""
            : modeVlongActionHint(mode, auraSubView, pomo.phase == PomoPhase::IDLE);
        if (vlongHint[0]) {
            float p = static_cast<float>(holdMs - ButtonFsm::LONG_MS) / static_cast<float>(ButtonFsm::VLONG_MS - ButtonFsm::LONG_MS);
            if (p > 1.0f) p = 1.0f;
            Gfx::ring(270, 270 + 360.0f * p, 119, 113, activeRenderTheme.highlight);
            Gfx::pillBadge(vlongHint, SCREEN_CX, 198, 1, activeRenderTheme.surface, activeRenderTheme.highlight, activeRenderTheme.highlight);
        }
    } else if (holdMs >= 180) {
        float p = static_cast<float>(holdMs - 180) / static_cast<float>(ButtonFsm::LONG_MS - 180);
        if (p > 1.0f) p = 1.0f;
        Gfx::ring(270, 270 + 360.0f * p, 119, 115, activeRenderTheme.accent);
        Gfx::pillBadge(modeHoldPreviewHint(mode),
                       SCREEN_CX, 198, 1, activeRenderTheme.surface, activeRenderTheme.accent, activeRenderTheme.accent);
    }

    cv->flush();
    framesRendered++;
    if (!otaBootVerified && framesRendered >= 20 && elapsedMs(now, bootCompleteMs) >= 8000UL) {
        otaBootVerified = true;
        OtaManager::markBootValid();
    }
}
