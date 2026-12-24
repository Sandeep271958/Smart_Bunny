/*
  SMART BUNNY — Hybrid Bunny-Bot Desk Companion, Focus Instrument & Aura Studio Controller
  Hardware: ESCLabs Bunny Buddy Kit (ESP32-C3 SuperMini + GC9A01 1.28" 240x240 + GPIO0 button)

  Inspired by:
    - ESCLabs Bunny Buddy (hardware kit, canvas geometry, GC9A01 wiring)
    - Hopper Desk Robot "Barki" (spring-damper physics eyes, Pomodoro, idle sleep)
    - The Aura Studio (obsidian aesthetic, live room lighting WebSocket/HTTP sync)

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
#include "display/gfx_primitives.h"
#include "modes/clock_weather.h"
#include "modes/productivity.h"
#include "modes/aura_ui.h"
#include "net/net_manager.h"
#include "net/setup_portal.h"
#include "cli/serial_cli.h"

// ---------- Display (240x236 canvas fits next to WiFi on ESP32-C3!) ----------
static Arduino_DataBus* bus = new Arduino_HWSPI(TFT_DC, TFT_CS, TFT_SCK, TFT_MOSI, GFX_NOT_DEFINED);
static Arduino_GFX* panel   = new Arduino_GC9A01(bus, TFT_RST, 0, true);
static Arduino_Canvas* cv   = new Arduino_Canvas(LCD_W, CANVAS_H, panel, 0, CANVAS_Y);

// ---------- Subsystems & Runtime State ----------
static EyePhysics eyes;
static PomodoroState pomo;
static TimerState timerSt;
static StopwatchState sw;
static BreatheState breathe;

static AppMode mode = AppMode::FACES;
static int auraSelectedIdx = 0;
static bool btnDown = false;
static uint32_t holdMs = 0;

static uint32_t lastActivityMs = 0;
static uint32_t switchedAtMs = 0;
static uint32_t faceBadgeUntilMs = 0;
static uint32_t confirmRingUntilMs = 0;
static uint16_t confirmRingColor = 0;
static uint32_t modeAtMs = 0;
static uint32_t lastFrameMs = 0;

static uint32_t nextHydrateMs = 0;
static uint32_t hydrateToastUntilMs = 0;
static bool hydrateIsStretch = false;
static bool sleepingByIdle = false;

static void setBacklight(uint8_t v) {
    analogWrite(TFT_BL, v);
}

static void fillBorderRows(uint16_t bg) {
    panel->fillRect(0, 0, LCD_W, CANVAS_Y, bg);
    panel->fillRect(0, CANVAS_Y + CANVAS_H, LCD_W, LCD_H - CANVAS_Y - CANVAS_H, bg);
}

static void flashConfirmRing(uint16_t c, uint32_t ms = 800) {
    confirmRingColor = c;
    confirmRingUntilMs = millis() + ms;
}

static void setExpr(int idx, bool save) {
    int n = static_cast<int>(ExprId::EXPR_COUNT);
    AppState.cfg.exprIndex = static_cast<uint8_t>(((idx % n) + n) % n);
    switchedAtMs = millis();
    faceBadgeUntilMs = switchedAtMs + FACE_BADGE_MS;
    eyes.setTargetGaze(0.0f, 0.0f);
    eyes.setTargetDilation(
        (static_cast<ExprId>(AppState.cfg.exprIndex) == ExprId::CURIOUS ||
         static_cast<ExprId>(AppState.cfg.exprIndex) == ExprId::CAFFEINE ||
         static_cast<ExprId>(AppState.cfg.exprIndex) == ExprId::SURPRISED) ? 1.28f : 1.0f
    );
    eyes.triggerBlink(switchedAtMs);
    Serial.printf("[EXPR] %u: %s\n", AppState.cfg.exprIndex, exprName(static_cast<ExprId>(AppState.cfg.exprIndex)));
    if (save) AppState.saveUi();
}

static void setThemeIdx(int idx, bool save) {
    int n = static_cast<int>(ThemeId::THEME_COUNT);
    AppState.cfg.themeIndex = static_cast<uint8_t>(((idx % n) + n) % n);
    switchedAtMs = millis();
    fillBorderRows(getTheme(AppState.cfg.themeIndex).bg);
    Serial.printf("[THEME] %u: %s\n", AppState.cfg.themeIndex, getTheme(AppState.cfg.themeIndex).name);
    if (save) AppState.saveUi();
}

static void pushAuraScene(int idx) {
    auraSelectedIdx = ((idx % getNumAuraScenes()) + getNumAuraScenes()) % getNumAuraScenes();
    if (AppState.cfg.auraEnabled) {
        Net.requestAuraScene(auraSelectedIdx);
        flashConfirmRing(getAuraScene(auraSelectedIdx).swatch565, 700);
    }
}

static void setMode(AppMode m) {
    mode = m;
    modeAtMs = millis();
    sleepingByIdle = false;
    if (m == AppMode::FACES) {
        switchedAtMs = modeAtMs;
        faceBadgeUntilMs = modeAtMs + FACE_BADGE_MS;
    } else if (m == AppMode::TIMER_SET) {
        timerSt.lastSetTapMs = modeAtMs;
    } else if (m == AppMode::TIMER_DONE) {
        setExpr(static_cast<int>(ExprId::VICTORY), false);
    } else if (m == AppMode::AURA) {
        int cur = findAuraSceneById(AppState.aura.activePreset);
        if (cur >= 0) auraSelectedIdx = cur;
    } else if (m == AppMode::BREATHE && breathe.startMs == 0) {
        breathe.startMs = modeAtMs;
        breathe.running = true;
    } else if (m == AppMode::THEME) {
        switchedAtMs = modeAtMs;
    }
    const char* names[] = {"FACES", "CLOCK", "FOCUS", "AURA", "TIMER_SET", "TIMER_RUN", "TIMER_DONE", "STOPWATCH", "BREATHE", "THEME"};
    Serial.printf("[MODE] %s\n", names[static_cast<int>(m)]);
}

static bool isBtnRawPressed() {
    return digitalRead(FACE_BTN) == LOW || digitalRead(BOOT_BTN) == LOW;
}

static BtnEvent readButton(uint32_t now) {
    static bool stable = false, last = false, vlongFired = false;
    static uint32_t changedAt = 0, pressAt = 0;

    bool raw = isBtnRawPressed();
    if (raw != stable && (now - changedAt) > BTN_DEBOUNCE_MS) {
        stable = raw;
        changedAt = now;
    }

    BtnEvent ev = BtnEvent::NONE;
    if (stable && !last) {
        pressAt = now;
        vlongFired = false;
    } else if (stable && last && !vlongFired && (now - pressAt) >= BTN_VLONG_MS) {
        vlongFired = true;
        ev = BtnEvent::VLONG;
    } else if (!stable && last && !vlongFired) {
        ev = ((now - pressAt) >= BTN_LONG_MS) ? BtnEvent::LONG : BtnEvent::SHORT;
    }

    last = stable;
    btnDown = stable;
    holdMs = (stable && !vlongFired) ? (now - pressAt) : 0;
    return ev;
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

static void handleButtonEvent(BtnEvent ev, uint32_t now, const ColorTheme& th) {
    if (ev == BtnEvent::NONE) return;
    lastActivityMs = now;

    // Dismiss active hydration toast on tap
    if (now < hydrateToastUntilMs && ev == BtnEvent::SHORT) {
        hydrateToastUntilMs = 0;
        return;
    }

    // Wake gracefully from idle sleep before advancing expression
    if (sleepingByIdle && mode == AppMode::FACES && ev == BtnEvent::SHORT) {
        sleepingByIdle = false;
        setExpr(static_cast<int>(ExprId::HAPPY), false);
        return;
    }

    switch (mode) {
        case AppMode::FACES:
            if (ev == BtnEvent::SHORT) setExpr(AppState.cfg.exprIndex + 1, true);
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
            if (ev == BtnEvent::SHORT) {
                pushAuraScene(auraSelectedIdx + 1);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::TIMER_SET);
            } else if (ev == BtnEvent::VLONG) {
                AppState.cfg.auraEnabled = !AppState.cfg.auraEnabled;
                AppState.saveAura();
                flashConfirmRing(AppState.cfg.auraEnabled ? th.green : th.muted);
            }
            break;

        case AppMode::TIMER_SET:
            if (ev == BtnEvent::SHORT) {
                AppState.cfg.timerOptIdx = (AppState.cfg.timerOptIdx + 1) % NUM_TIMER_OPTIONS;
                timerSt.lastSetTapMs = now;
                AppState.saveUi();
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
            if (ev == BtnEvent::SHORT || ev == BtnEvent::LONG) setMode(AppMode::FACES);
            break;

        case AppMode::STOPWATCH:
            if (ev == BtnEvent::SHORT) {
                if (sw.running) { sw.accumMs += now - sw.startMs; sw.running = false; }
                else { sw.startMs = now; sw.running = true; }
            } else if (ev == BtnEvent::VLONG && !sw.running) {
                sw.accumMs = 0;
                flashConfirmRing(th.accent);
            } else if (ev == BtnEvent::LONG) {
                setMode(AppMode::BREATHE);
            }
            break;

        case AppMode::BREATHE:
            if (ev == BtnEvent::SHORT) {
                if (breathe.running) {
                    breathe.pauseElapsedMs = now - breathe.startMs;
                    breathe.running = false;
                } else {
                    breathe.startMs = now - breathe.pauseElapsedMs;
                    breathe.running = true;
                }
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
            if (ev == BtnEvent::SHORT) setThemeIdx(AppState.cfg.themeIndex + 1, true);
            else if (ev == BtnEvent::VLONG) {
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

void setup() {
    Serial.begin(115200);
    pinMode(FACE_BTN, INPUT_PULLUP);
    pinMode(BOOT_BTN, INPUT_PULLUP);
    pinMode(TFT_BL, OUTPUT);
    setBacklight(0);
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

    const ColorTheme& th = getTheme(AppState.cfg.themeIndex);
    fillBorderRows(th.bg);
    setBacklight(BL_NORMAL);

    // Hold either button during boot to launch wireless SoftAP setup portal!
    if (isBtnRawPressed()) {
        runSetupPortalBlocking();
    }

    eyes.reset(millis());
    pomoApplyPreset(pomo, AppState.cfg.pomoPreset);
    lastActivityMs = millis();
    switchedAtMs = millis();
    faceBadgeUntilMs = switchedAtMs + FACE_BADGE_MS;
    nextHydrateMs = millis() + HYDRATE_NUDGE_MS;

    Serial.println("Type 'help' for CLI commands (WiFi, Open-Meteo city, Aura Studio, themes).");
}

void loop() {
    uint32_t now = millis();
    if (!Net.isStarted() && now > WIFI_START_DELAY_MS) {
        Net.start();
    }

    const ColorTheme& th = getTheme(AppState.cfg.themeIndex);

    // 1. Input: Button + Serial CLI
    BtnEvent ev = readButton(now);
    handleButtonEvent(ev, now, th);

    CliCallbacks cb = {
        setMode,
        setExpr,
        setThemeIdx,
        pushAuraScene,
        runSetupPortalBlocking
    };
    pollSerialCli(cb, mode);

    // 2. Time snapshot
    struct tm localTime = {};
    bool timeValid = AppState.cfg.wifiSsid[0] && getLocalTime(&localTime, 0);
    bool isNight = AppState.isNightNow(&localTime, timeValid);

    // 3. Background timers (Pomodoro, Quick Timer auto-start/done, Hydration nudge)
    bool enteredFocus = false, enteredBreak = false;
    if (pomoUpdate(pomo, now, localTime, timeValid, enteredFocus, enteredBreak)) {
        // Focus session completed! Celebrate with Victory face & dim room to warm break lighting
        flashConfirmRing(th.green, 2500);
        if (AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) {
            pushAuraScene(auraBreakSceneIdx());
        }
        hydrateToastUntilMs = now + 9000;
        hydrateIsStretch = true;
    } else if (enteredFocus && AppState.cfg.auraEnabled && AppState.cfg.auraAutoPomodoro) {
        pushAuraScene(auraFocusSceneIdx());
    }

    if (mode == AppMode::TIMER_SET && !btnDown && (now - timerSt.lastSetTapMs) >= TIMER_START_DELAY_MS) {
        timerStart(timerSt, AppState.cfg.timerOptIdx, now);
        setMode(AppMode::TIMER_RUN);
    } else if (mode == AppMode::TIMER_RUN && timerLeftMs(timerSt, now) == 0) {
        setMode(AppMode::TIMER_DONE);
    } else if (mode == AppMode::TIMER_DONE && (now - modeAtMs) > 60000UL) {
        setMode(AppMode::FACES);
    }

    // Gentle hydration/stretch nudge every 45m (never interrupts active focus sprint or night mode)
    if (AppState.cfg.hydrateEnabled && !isNight && pomo.phase != PomoPhase::FOCUS && now >= nextHydrateMs) {
        nextHydrateMs = now + HYDRATE_NUDGE_MS;
        hydrateToastUntilMs = now + HYDRATE_SHOW_MS;
        hydrateIsStretch = !hydrateIsStretch;
        eyes.triggerBlink(now);
    }

    // Auto-cycle expressions or transition to idle Sleepy
    if (mode == AppMode::FACES) {
        if (!sleepingByIdle && (now - lastActivityMs) > AppState.cfg.idleSleepMs) {
            sleepingByIdle = true;
            switchedAtMs = now;
        } else if (!sleepingByIdle && AppState.cfg.autoCycle && (now - switchedAtMs) > AUTO_CYCLE_MS) {
            int n = static_cast<int>(ExprId::EXPR_COUNT);
            int pick = esp_random() % (n - 1);
            if (pick >= AppState.cfg.exprIndex) pick++;
            setExpr(pick, false);
        }
    }

    // Adaptive backlight dimming (Sleepy or Night window)
    bool dimMode = isNight || sleepingByIdle ||
                   (mode == AppMode::FACES && static_cast<ExprId>(AppState.cfg.exprIndex) == ExprId::SLEEPY);
    setBacklight(isNight ? BL_DIM_NIGHT : (dimMode ? BL_DIM_SLEEPY : BL_NORMAL));

    // 4. Render frame at capped interval for crisp 30+ FPS motion
    if ((now - lastFrameMs) < FRAME_INTERVAL_MS) {
        delay(2);
        return;
    }
    float dtFrames = static_cast<float>(now - lastFrameMs) / 16.666f;
    lastFrameMs = now;

    ExprId activeExpr = sleepingByIdle ? ExprId::SLEEPY : static_cast<ExprId>(AppState.cfg.exprIndex);
    eyes.update(now, dtFrames, exprAllowsSaccades(activeExpr), exprUsesCaffeinePhysics(activeExpr));

    cv->fillScreen(th.bg);

    bool hasAuraAccent = false;
    uint16_t auraAccent = th.accent;
    if (AppState.cfg.auraEnabled && AppState.lock(5)) {
        hasAuraAccent = AppState.aura.online && AppState.aura.masterOn && AppState.aura.hasDeskColor;
        auraAccent = AppState.aura.deskColor565;
        AppState.unlock();
    }

    if (mode == AppMode::FACES || mode == AppMode::TIMER_DONE) {
        float ts = (now - switchedAtMs) / 1000.0f;
        Gfx::tf.scale = 1.0f - expf(-8.0f * ts) * cosf(14.0f * ts);
        Gfx::tf.cx = SCREEN_CX;
        Gfx::tf.cy = SCREEN_CY + sinf(now / 500.0f) * 2.0f;
        if (Gfx::tf.scale > 0.05f) {
            drawExpression(activeExpr, now / 1000.0f, eyes, th, hasAuraAccent, auraAccent);
        }
        if (mode == AppMode::TIMER_DONE) {
            drawTimerDoneOverlay(now, th);
        } else if (now < faceBadgeUntilMs && !sleepingByIdle) {
            Gfx::pillBadge(exprName(activeExpr), SCREEN_CX, 200, 1, th.surface, th.ink, th.accent);
        }
    } else if (mode == AppMode::CLOCK) {
        drawClockScreen(now, localTime, timeValid, Net.isConnected(), eyes, th);
    } else if (mode == AppMode::FOCUS) {
        drawPomodoroScreen(pomo, now, th);
    } else if (mode == AppMode::AURA) {
        drawAuraScreen(auraSelectedIdx, now, Net.isConnected(), th);
    } else if (mode == AppMode::TIMER_SET) {
        drawTimerSetScreen(timerSt, AppState.cfg.timerOptIdx, btnDown, now, th);
    } else if (mode == AppMode::TIMER_RUN) {
        drawTimerRunScreen(timerSt, AppState.cfg.timerOptIdx, now, th);
    } else if (mode == AppMode::STOPWATCH) {
        drawStopwatchScreen(sw, now, th);
    } else if (mode == AppMode::BREATHE) {
        drawBreatheScreen(breathe, now, th);
    } else if (mode == AppMode::THEME) {
        drawThemeScreen(now, switchedAtMs, eyes, th);
    }

    // Hydration / stretch nudge overlay pill
    if (now < hydrateToastUntilMs) {
        Gfx::pillBadge(hydrateIsStretch ? "STRETCH!" : "SIP WATER!",
                       SCREEN_CX, 28, 1, th.surface, th.accent2, th.accent2);
    }

    // Confirmation ring flash
    if (now < confirmRingUntilMs) {
        Gfx::ring(0, 360, 119, 113, confirmRingColor);
    }

    // Button hold progress arc feedback
    if (holdMs >= BTN_LONG_MS) {
        float p = static_cast<float>(holdMs - BTN_LONG_MS) / static_cast<float>(BTN_VLONG_MS - BTN_LONG_MS);
        if (p > 1.0f) p = 1.0f;
        Gfx::ring(270, 270 + 360.0f * p, 119, 113, th.highlight);
    } else if (holdMs >= 180) {
        float p = static_cast<float>(holdMs - 180) / static_cast<float>(BTN_LONG_MS - 180);
        if (p > 1.0f) p = 1.0f;
        Gfx::ring(270, 270 + 360.0f * p, 119, 115, th.accent);
    }

    cv->flush();
}
