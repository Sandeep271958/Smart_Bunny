# Smart Bunny

<div align="center">

### Expressive Desk Companion, Focus Instrument & Two-Way Aura Studio Controller
**ESP32-C3 SuperMini · GC9A01 1.28" Round TFT · Capacitive Touch · Live Room Lighting Sync**

[![Version](https://img.shields.io/badge/Version-2.3.1-00f2fe?style=for-the-badge)](./firmware/src/config.h)
[![Platform](https://img.shields.io/badge/Platform-ESP32--C3%20SuperMini-38bdf8?style=for-the-badge)](https://platformio.org/)
[![Display](https://img.shields.io/badge/Display-GC9A01%20240x240-f59e0b?style=for-the-badge)](https://github.com/moononournation/Arduino_GFX)
[![Aura Sync](https://img.shields.io/badge/Room%20Sync-The%20Aura%20Studio-ec4899?style=for-the-badge)](https://github.com/Sandeep271958/The_Aura_Studio)
[![Weather](https://img.shields.io/badge/Weather-Open--Meteo%20(No%20Key)-10b981?style=for-the-badge)](https://open-meteo.com/)
[![License](https://img.shields.io/badge/License-MIT-a855f7?style=for-the-badge)](./LICENSE)

</div>

**Smart Bunny** is a custom-engineered interactive desk companion built on the **ESP32-C3 SuperMini** and a **GC9A01 1.28" round IPS display**. It combines:
- A **naturally inspired multi-spring leporine physics engine** (cute, responsive, zero-heap, optimized for RISC-V without a hardware FPU)
- **Persistent two-way WebSocket synchronization** with **[The Aura Studio](https://github.com/Sandeep271958/The_Aura_Studio)** smart lighting hub (`ws://aura-hub.local/ws`)
- **Daily productivity tools** (Pomodoro focus cycles with automatic lighting sync, quick countdown timer, lap stopwatch, multi-protocol breathing pacer, and NTP/weather clocks pre-seeded for **Hyderabad — Aparna Zenon**)
- **Multi-gesture single-button UI** with smooth round-display transitions, live hold-guidance overlays, and optional **1× or 2× behind-the-case capacitive touch sensors** (`TTP223` on `GPIO 7` + optional stereo pad on `GPIO 20 / RX`)

---

## System Architecture

```mermaid
flowchart LR
    subgraph Bunny["Smart Bunny (ESP32-C3 SuperMini)"]
        PHY["Organic Bunny Physics<br/>+ 24-Slot Particle Pool"]
        UI["GC9A01 240x236 Canvas<br/>13 Themes · 24 Moods"]
        IN["Tactile Button (GPIO 0)<br/>+ Touch Pad (GPIO 7)"]
        NET["FreeRTOS Net Task<br/>WS Client + HTTP Fallback"]
        NVS["NVS Flash (sbunny)<br/>Stats · Cached IP · Prefs"]
    end

    IN --> PHY
    PHY --> UI
    NET <-->|"Mutex Snapshots"| UI
    NET <-->|"Persistent WS /ws<br/>(+ HTTP /api/state fallback)"| HUB["The Aura Studio Hub<br/>(aura-hub.local)"]
    HUB -->|"UDP 38899"| WIZ["Dual Philips WiZ Bulbs"]
    HUB -->|"FastLED 60 FPS"| STRIP["WS2812B Desk Strip"]
    NET -->|"HTTP (No Key)"| WX["Open-Meteo Weather<br/>(Hyderabad Default)"]
    NET --- NVS
```

---

## Key Features

### 1. Organic Bunny Physics & 24 Expressive Moods
Powered by a deterministic, zero-heap multi-spring physics engine (`F = -kx - cv`) with per-mood profiles (`MoodPhysicsProfile`), 130-byte quarter-wave Q15 sine/cosine LUT (`maxErr = 0.0112`), and layered jewel irises:
- **Volume-preserving squash-and-stretch** (`scaleX ≈ 1 / √scaleY`), vertical hop/breath float, and innocent **head tilt / roll**
- **Natural rabbit biology**: triple-burst nose sniffs with nostril flare, asymmetric blinks (35% rapid close / 65% elastic reopen), double-blinks & slow affectionate purr-blinks, blink-on-large-saccade, **ambient-light pupil reflex** (pupils widen when room lights dim or turn off), autonomous stretch yawns, and **blink-morph expression transitions**
- **Secondary motion**: spring-lagged quadratic-bezier whiskers, forehead crown status gem, soft dual-layer cheek blush with delicate blush lines, glossy sniffing heart nose, and cute tiny bunny front teeth on `HAPPY`, `LAUGH`, and `CARROT`
- **Zero-heap 24-slot particle system**: live weather FX (rain streaks, snow, night fireflies, clear-day sun motes) plus reaction bursts (hearts, sparkles, confetti, carrot crumbs, music notes)

| Indices | Category | Expressions |
|---|---|---|
| `0–13` | Core Moods | `CHILL`, `HAPPY`, `LAUGH`, `LOVE`, `WINK`, `CURIOUS`, `SURPRISED`, `STARSTRUCK`, `SLEEPY`, `SHY`, `ANGRY`, `DIZZY`, `SUSPICIOUS`, `SAD` |
| `14–18` | Desk & Tribute | `DEEP FOCUS`, `LATE NIGHT` (coffee + blinking `>_`), `CAFFEINE`, `VICTORY` (confetti), `CARROT` |
| `19–23` | Natural & Reactive | `YAWN`, `BOOP!` (cross-eyed nose boop), `COZY`, `RAINY`, `VIBING` (music equalizer + floating notes) |

### 2. 13 Curated Color Themes & Aura Mirror
All 13 themes are persisted in NVS, verified for **`>= 5:1` ink-to-background contrast**, transition smoothly via a **340 ms RGB565 cross-fade**, and support optional **Aura Mirror** live tinting from your room's desk/bulb colors:

| Index | Name | Style | Palette Character |
|---|---|---|---|
| `0` | `OBSIDIAN` *(default)* | Dark | Matte `#07090e` + electric cyan & warm amber |
| `1` | `AMBER` | Dark | Espresso study desk + 2400K tungsten glow |
| `2` | `CYBER` | Dark | Synthwave neon magenta + electric cyan |
| `3` | `PINK` | Pastel | Soft rose pink + crisp dark ink |
| `4` | `LILAC` | Pastel | Dreamy soft lavender |
| `5` | `MINT` | Pastel | Fresh mint green |
| `6` | `SKY` | Pastel | Crisp sky blue |
| `7` | `MONO` | Dark | High-contrast OLED black & white |
| `8` | `AURORA` | Dark | Deep pine + northern emerald & violet |
| `9` | `SAKURA` | Dark | Velvet plum + Kyoto cherry blossom |
| `10` | `OCEAN` | Dark | Abyssal navy + bioluminescent teal |
| `11` | `SUNSET` | Dark | Dusk wine + coral & apricot |
| `12` | `MATCHA` | Dark | Dark forest sage + creamy matcha & oat |

### 3. Seamless Two-Way **The Aura Studio** Integration (`WS LIVE`)
Smart Bunny maintains a **persistent, bidirectional RFC 6455 WebSocket connection** to `ws://aura-hub.local/ws` with zero manual babysitting:
- **Automatic Discovery & Caching**: Resolves direct IPv4 → cached mDNS (`aura-hub.local`) → NVS-persisted `auraLastIp` (automatically updated from `payload.network.hubIp` on every state packet for instant reconnects on flaky routers).
- **Real-Time Two-Way Sync**: Changes made on your phone or laptop web dashboard push to Smart Bunny immediately; bunny controls send over the already-open socket (and remain safely queued across brief reconnects).
- **Resilient Protocol Stack**: Handles 7-bit & 16-bit extended frames (`<= 2048` B), fragmented text reassembly with interleaved `Ping`, automatic masked `Pong` replies, malformed/oversized frame rejection, app-layer `{"type":"getState"}` keepalive (20 s / 8 s timeout), exponential reconnect backoff (`1.5 s → 30 s`), and graceful **HTTP `GET /api/state` fallback**.
- **All 21 Room Presets** (matching `The_Aura_Studio/dashboard/app.js` verbatim, with **independent `wizLeft` & `wizRight` RGB/CCT/Kelvin payloads**):
  `deep-focus`, `warm-minimal`, `cyberpunk`, `aurora`, `sunset`, `cinema`, `zen-sanctuary`, `grand-welcome`, `bio-spa`, `ocean-abyss`, `nordic-twilight`, `ember-candle`, `tokyo-dusk`, `emerald-rainforest`, `maldives-biolum`, `solaris-golden`, `supernova-core`, `deep-nebula`, `synthwave-80s`, `rainy-lofi`, and `off`.
- **4 Interactive Lighting Pages** inside `AURA` mode:
  1. **`SCENES`**: Miniature top-down room layout (Left WiZ bulb orb + WS2812B Desk Strip gradient bar + Right WiZ bulb orb), scene pill, effect/brightness/index arc, and `WS LIVE` / `HTTP SYNC` / `HUB OFFLINE` badge.
  2. **`BRIGHTNESS`**: Radial master dimmer gauge (`10–100%`, `+15%` per tap with instant optimistic feedback).
  3. **`BALANCE`**: Bipolar corner-bulb vs. desk-strip contrast meter (`-50..+50`).
  4. **`LIVE ROOM`**: Full live telemetry — Master power/bri/contrast, Desk strip effect/brightness/4-stop gradient bar, Left/Right WiZ color & Kelvin/brightness, Hub FPS, and sync age.
- **Reactive Room Personality**: Turning room lights off triggers a cozy yawn and wider dilated pupils; turning them on triggers an eager hop and sparkles.

### 4. Clocks, Productivity & Round-Display UX
- **3 Clock Views** (NTP sync, smooth pulsing colon, live weather — default **Hyderabad / Aparna Zenon, `17.4102° N, 78.3586° E`** via zero-key Open-Meteo, optional OpenWeatherMap override): `Digital + Weather`, `Analog` (precomputed 60-tick dial), and `Hybrid Bunny-Clock` (time with peeking reactive eyes).
- **Pomodoro Focus Instrument**: `25/5` and `50/10` cycles, double-tap phase skip, confetti completion burst, NVS-persisted **today's session count & daily streak** (year & leap-year rollover safe), and automatic `deep-focus` / `warm-minimal` Aura Studio lighting sync.
- **Quick Countdown Timer**: `1 / 3 / 5 / 10 / 15 min` with smooth green→gold→coral ring and instant double-tap start.
- **Stopwatch**: Hundredths-of-a-second precision, minute arc, and double-tap Lap split recording.
- **Multi-Protocol Breathing Pacer**: `BOX 4-4-4-4`, `RELAX 4-7-8`, and `COHERENT 5-5` with layered cosine-eased halo rings.
- **Round-Display Transitions & Guidance**: Zero-extra-RAM radial iris sweep + spring slide-in between pages, curved 8-segment top-bezel breadcrumb arc, and live hold-preview pills (`NEXT: CLOCK`, `3s: ROOM POWER`, etc.) so no button combos need to be memorized.
- **Smart Desk Ergonomics**: Perceptual gamma-curved smooth backlight fading, idle-to-Sleepy dimming (5 min), Night Mode window (default `23:00–07:00`), non-intrusive 45-min Hydration/Stretch nudges (paused during focus sprints and night mode), and **49.7-day `uint32_t millis()` rollover safety** throughout.

### 5. Dual-Mode Wireless OTA & Rollback Safety
- **Always-On `ArduinoOTA`** (`smart-bunny.local:3232`): Update straight from PlatformIO (`pio run -e esp32c3_ota -t upload`) with a **live circular progress ring** on the GC9A01 display (background Aura/Weather traffic pauses automatically during flash writes). Optional password via `ota pass <secret>` or `secrets.h`.
- **Browser Drag-and-Drop Web OTA (`/update`)**: Open `http://smart-bunny.local/update` (via `otaweb` CLI command) or `http://192.168.4.1/update` inside the **`Smart-Bunny-Setup`** portal—zero continuous DRAM overhead during normal operation.
- **Hardware Rollback Protection (`verifyRollbackLater`)**: Dual `1.9 MB` app partitions (`app0` / `app1` in `min_spiffs.csv`). New OTA images stay pending verification until `setup()`, display rendering (20+ frames), and **8 seconds of healthy `loop()` uptime** (past Wi-Fi startup) all complete cleanly; if a future bad image panics or hits WDT, the bootloader automatically rolls back to the previous working slot.
- **macOS Firewall Note**: `espota` opens a reverse TCP listener on your computer; if PlatformIO's Homebrew Python is blocked by macOS Firewall, either run `/usr/bin/python3 espota.py ...` or use browser Web OTA (`otaweb` → `http://smart-bunny.local/update`), which needs **no** inbound port on your laptop.

---

## Hardware & Wiring

### Bill of Materials
| Part | Specification / Notes |
|---|---|
| MCU | ESP32-C3 SuperMini (4 MB flash, no PSRAM) |
| Display | GC9A01 1.28" round IPS TFT (240×240, SPI) |
| Tactile Button | 6×6 mm momentary button (mounted at top of head) |
| Optional Touch Sensor #1 | `TTP223` #1 (Left cheek / Top head) | Mounts flat behind 2–3 mm PLA wall |
| Optional Touch Sensor #2 | `TTP223` #2 (Right cheek, stereo!) | Optional if space permits (keep pads **≥ 20 mm apart**) |
| Charger & Power | TP4056 USB-C protected module + 3.7 V LiPo (≤ 5 mm thick) + SS12D00 slide switch |

### Pin Mapping
| Peripheral | Pin | ESP32-C3 SuperMini | Notes |
|---|---|---|---|
| GC9A01 TFT | `VCC` / `GND` | `3V3` / `GND` | |
| GC9A01 TFT | `SCL` / `SDA` | `GPIO 4` / `GPIO 6` | Hardware SPI SCK / MOSI |
| GC9A01 TFT | `RES` / `DC` / `CS` | `GPIO 1` / `GPIO 5` / `GPIO 10` | Reset / Data-Cmd / Chip Select |
| GC9A01 TFT | `BLK` | `GPIO 3` | Gamma-curved PWM backlight |
| Head Button | Leg 1 / Leg 2 | `GPIO 0` / `GND` | Internal pull-up, active LOW |
| On-board `BOOT` | Built-in | `GPIO 9` | Secondary redundant button |
| Optional `TTP223` #1 (Left/Top) | `SIG` / `VCC` / `GND` | **`GPIO 7`** / `3V3` / `GND` | **Non-strapping pin** (safe on boot). Enable via `touch on` or setup portal. |
| Optional `TTP223` #2 (Right Stereo) | `SIG` / `VCC` / `GND` | **`GPIO 20` (`RX`)** / `3V3` / `GND` | Unused with USB-CDC. **Do NOT use `GPIO 21 (TX)`** or strapping pins `2/8/9`. Enable via `touch2 on`. |
| Power | TP4056 `OUT+` / `OUT−` | Switch → `5V` / `GND` | LiPo connects to `B+` / `B−` |

```text
   GC9A01 1.28" TFT         ESP32-C3 SuperMini         Controls & Power
  +------------------+      +-----------------+      +--------------------+
  | VCC              |----->| 3V3             |      | 6x6 Head Button    |
  | GND              |----->| GND             |<-----| GPIO 0 <-> GND     |
  | SCL (SCK)        |----->| GPIO 4          |      +--------------------+
  | SDA (MOSI)       |----->| GPIO 6          |      | Optional TTP223    |
  | RES (RST)        |----->| GPIO 1          |<-----| SIG: GPIO 7        |
  | DC               |----->| GPIO 5          |      | #2 SIG: GPIO 20    |
  | CS               |----->| GPIO 10         |      | Both VCC -> 3V3!   |
  | BLK (Backlight)  |----->| GPIO 3 (PWM)    |      +--------------------+
  +------------------+      +-----------------+      | TP4056 + LiPo      |
                                                     | OUT+ -> SW -> 5V   |
                                                     | OUT- -> GND        |
                                                     +--------------------+
```

> **TTP223 Hardware Tips:**
> - **Power strictly from `3V3`**, never `5V` (ESP32-C3 GPIOs are **not** 5V-tolerant; TTP223 runs cleanly down to 2.0 V).
> - Leave solder jumpers **`A` and `B` open** (default: active-HIGH momentary). If you bridge `A` for active-LOW, run `touch low` / `touch2 low` in Serial CLI.
> - When mounting **2 sensors**, space the copper pads **≥ 20 mm apart** inside the shell so a single finger doesn't cross-couple both pads.
> - Both sensors are **disabled by default** in firmware so unwired kits never trigger phantom touches.

> **Safety Warning:** Slide the power switch **OFF** before connecting USB to the ESP32-C3 for flashing or Serial monitoring so USB 5 V and battery power never collide. Charge the battery via the TP4056 USB-C port.

---

## Controls

### Tactile Head Button (`GPIO 0`, redundant `GPIO 9`)
Pressing down triggers instant elastic squish anticipation. Hold **~0.65 s** (cyan arc + `NEXT:` pill) and release to cycle modes; hold to **3 s** (white arc + `3s:` pill) for secondary actions:

**`FACES → CLOCK → FOCUS → AURA → TIMER → STOPWATCH → BREATHE → THEME → FACES`**

| Mode | Tap | Double-Tap | Hold 3 s |
|---|---|---|---|
| `FACES` | Next expression (blink-morph) | Pet / Boop (combo 3× → `LOVE`) | Toggle auto-cycle |
| `CLOCK` | `Digital` → `Analog` → `Hybrid` | Toggle Aura Room Power | Toggle `12h` ↔ `24h` |
| `FOCUS` | Start / pause Pomodoro | Skip phase (`FOCUS` ↔ `BREAK`) | Switch `25/5` ↔ `50/10` (idle) / reset |
| `AURA` | Next scene / `+15%` bri / step balance / mirror | Cycle `SCENES → BRIGHT → BALANCE → LIVE ROOM` | Room Power (or Sync in `LIVE ROOM`) |
| `TIMER` (set) | Cycle `1 / 3 / 5 / 10 / 15 min` | Start immediately | — |
| `TIMER` (run) | Pause / resume | — | Hold 0.65 s cancels to set |
| `STOPWATCH` | Start / stop | Record Lap split | Reset (while stopped) |
| `BREATHE` | Pause / resume | Cycle `BOX 4-4-4-4` / `4-7-8` / `5-5` | Reset cycle |
| `THEME` | Next theme (cross-fade) | Toggle Aura Mirror Theme | Toggle Night Mode |

### Optional Behind-the-Case Touch Sensors (1× or 2× `TTP223`)
Disabled by default until wired so unconnected boards never trigger phantom inputs.

#### Single-Sensor Mode (`TTP223` #1 on `GPIO 7` — `touch on`)
| Gesture | `FACES` | `CLOCK` | `FOCUS` | `AURA` |
|---|---|---|---|---|
| **Single Pat** | Pet / Boop | Peek weather & Aura status pill | Cheerful sparkle *(never pauses sprint)* | Magic-lamp Room Power ON/OFF |
| **Double Pat** | `LOVE` heart shower | Toggle Room Power | Cheerful sparkle | Toggle Room Power |
| **Triple Pat** | `LAUGH` giggle hop + confetti | — | — | — |
| **Hold (Cuddle)** | Closed eyes, blush, purr halo & rising hearts | Cozy purr feedback | — | — |
| **Long Hold (2.8 s)** | Tuck into cozy `SLEEPY` nap | Open `BREATHE` pacer | — | Toggle Room Power |

#### Dual-Sensor Stereo Mode (add `TTP223` #2 on `GPIO 20 / RX` — `touch2 on`)
| Stereo Gesture | `FACES` | `CLOCK` | `AURA` | `THEME` / `TIMER` |
|---|---|---|---|---|
| **Left Pat (`GPIO 7`)** | Gaze & tilt left (`-9.5°`), left sparkle | Peek **Weather** pill | Prev scene / `-10%` bri / `-10` contrast | Prev theme / shorter timer |
| **Right Pat (`GPIO 20`)** | Gaze & tilt right (`+9.5°`), right sparkle | Peek **Aura** pill | Next scene / `+10%` bri / `+10` contrast | Next theme / longer timer |
| **Swipe (`L→R` / `R→L`)** | Full head-pat stroke + sparkles & hearts | Next / Prev Aura scene | Next / Prev Aura scene | Next / Prev theme |
| **Tap Both Together** | Happy Hug (`LOVE` + heart burst) | Toggle Room Power | Toggle Room Power | — |
| **Cup Both Cheeks (Hold)** | Two-handed **cheek-squish hug** (extra hearts!) | — | — | — |
| **Hold Both (`2.8 s`)** | Sweet goodnight tuck-in (`SLEEPY` nap) | Toggle Room Power | Toggle Room Power | — |

*(Each pad has its own independent 15-second stuck-sensor watchdog so accidental constant contact on one pad never locks out the other pad or the physical button.)*

---

## Provisioning & Serial CLI

### Wireless Setup Portal (`Smart-Bunny-Setup`)
Hold the head button while powering ON (or send `setup` over Serial at `115200` baud) to launch the obsidian SoftAP captive portal at `http://192.168.4.1`:
- Built-in **2.4 GHz Wi-Fi scanner**
- Pre-filled City (`Hyderabad`), POSIX Timezone (`IST-5:30`), and Aura Studio hub host (`aura-hub.local`)
- Toggles for Aura two-way sync, Aura Mirror themes, ambient weather particles, behind-case touch sensor (`GPIO 7`), and 24-hour clock
- Zero runtime DRAM overhead (runs strictly in setup mode, then reboots cleanly)

### Optional Compile-Time Defaults
Copy [firmware/src/secrets.example.h](./firmware/src/secrets.example.h) to `firmware/src/secrets.h` (gitignored) to bake in defaults at compile time. **No real Wi-Fi credentials or API keys are committed to this repository.**

### Serial CLI Reference (`115200 baud`)
| Command | Description |
|---|---|
| `help` / `status` / `stats` | List commands / print heap, WiFi, weather, bond, touch & live Aura telemetry |
| `0..23` or `face <0..23>` | Jump directly to an expression (pauses auto-cycle) |
| `pet` / `boop` / `yawn` / `hug` | Trigger interactive bunny reactions |
| `mode <faces\|clock\|focus\|aura\|timer\|stopwatch\|breathe\|theme>` | Jump directly to a mode |
| `theme <0..12>` / `mirror <on\|off>` | Switch color theme / toggle live Aura Studio theme mirroring |
| `touch <on\|off\|high\|low\|pin N>` | Configure `TTP223` #1 (Left/Top, default `GPIO 7`) |
| `touch2 <on\|off\|high\|low\|pin N>` | Configure optional `TTP223` #2 (Right stereo, default `GPIO 20 / RX`) |
| `wxfx <on\|off>` / `hydrate <on\|off>` | Toggle weather ambient particles / 45-min hydration nudges |
| `breathe <box\|478\|coherent>` | Select breathing protocol and enter `BREATHE` mode |
| `wifi <ssid> <pass>` | Save Wi-Fi credentials to NVS and reconnect |
| `city <name>` / `latlon <lat> <lon> [label]` | Set Open-Meteo location |
| `tz <posix_tz>` / `24h <on\|off>` | Configure timezone & clock format |
| `owm <api_key> <city,cc>` / `owm off` | Optional OpenWeatherMap override |
| `night <start> <end> <on\|off>` | Configure Night Mode dimming window |
| `aura <host\|on\|off\|pomo_on\|pomo_off\|list\|status>` | Configure & inspect Aura Studio sync |
| `aura power <on\|off\|toggle>` / `aura desk <on\|off>` | Control room master power or WS2812B desk strip |
| `aura bri <0..100>` / `aura contrast <-50..50>` | Adjust room brightness or desk-vs-corner balance |
| `scene <preset_id>` | Push any of the 21 Aura Studio scenes immediately |
| `setup` / `reset` | Launch captive portal / factory-reset NVS configuration |
| `ota` / `ota pass <pw\|off>` | Check active OTA partition & status / set optional ArduinoOTA password |
| `otaweb` | Enter browser drag-and-drop `/update` Web OTA mode |

---

## Build & Automated Verification

### 1. Host Simulation Test Suite (20 Suites — No Hardware Needed)
```bash
cd firmware
g++ -std=c++17 -Wall -Wextra -Werror -Isrc \
    test/sim_test.cpp src/animation/eye_physics.cpp src/animation/particles.cpp src/animation/themes.cpp \
    -o test/sim_test && ./test/sim_test
```
Verifies: 256-entry Q15 LUT trig accuracy, spring-damper convergence, large-dt sub-stepping & volume conservation, asymmetric blink/sniff/yawn envelopes, ambient-light pupil reflex, blink-morph transitions, pet combos & boop cross-eye, zero-heap particle pool overflow, `ButtonFsm` multi-gestures, `TouchFsm` (active-HIGH/LOW, triple-tap, cuddle, stuck watchdog), **`DualTouchCoordinator` stereo swipes/hugs & trailing-tap suppression**, 13-theme `>= 5:1` contrast / cross-fade / Aura Mirror, gamma PWM, night-mode midnight wrap & circadian periods, leap-year focus streak rollover, 3 breathing protocols, Base64 + asymmetric Aura Studio JSON, **`WsFrameDecoder` (7/16-bit, fragmented text+ping, fragmented binary skip, strict HTTP 101, errors) & backoff**, **49.7-day `millis()` rollover**, `PageTransition` & 8-mode cycle guidance, **round `240×240` safe-zone geometry**, **strict ESP32-C3 safe touch GPIO whitelist (`7`/`20`)**, **max Aura JSON payload (`417 B`)**, and WMO/Kelvin helpers.

### 2. Live Localhost Mock **Aura Studio** Two-Way WebSocket E2E Test
```bash
cd firmware
python3 test/mock_aura_e2e.py
```
Compiles a real C++ POSIX TCP client using `src/net/ws_protocol.h` and `src/types.h` against a Python mock of `The Aura Studio`'s `/ws` contract (initial 4-stop gradient state push, server `Ping → masked Pong`, simulated external phone dashboard preset change, bidirectional `tokyo-dusk` / brightness / contrast round-trips with server echo, abrupt hub restart & auto-reconnect, and `getState` keepalive).

### 3. Build & Flash Firmware (USB & Wireless OTA)
```bash
cd firmware
# First-time USB flash (power switch OFF while USB is plugged in)
pio run -e esp32c3_supermini -t upload
pio device monitor -b 115200

# Future wireless OTA updates (once Smart Bunny is on Wi-Fi!)
pio run -e esp32c3_ota -t upload
```

---

## Memory & Performance Profile (ESP32-C3, No PSRAM)

- **Compact Canvas:** `240 × 236` RGB565 (`113,280` B, skipping 2 hidden bezel rows top & bottom) allocated before Wi-Fi initializes, over 40 MHz hardware SPI.
- **No Hardware FPU Needed:** 130-byte Q15 sine/cosine LUT (`fastSin`/`fastCos`), integer RGB565 blending (`lerp565Int`), precomputed 60-tick analog clock coordinates, and change-guarded gamma PWM backlight writes.
- **Zero Heap Churn in `loop()`:** Fixed 24-slot particle pool, static 2 KB `WsFrameDecoder` buffer in BSS, mutex-protected stack snapshots for tear-free UI rendering, and `vTaskDelay` frame pacing so the Wi-Fi task never starves.
- **Actual v2.3.1 ESP32-C3 Build & Live Chip Footprint:**
  - **RAM (static):** `48,560` / `327,680` B (`14.8%`)
  - **Flash (per OTA slot):** `1,690,695` / `1,966,080` B (`86.0%`, **275 KB free** per slot)
  - **Live Free Heap (pre-Wi-Fi, after `113 KB` canvas):** **`133,668` B** (`106 KB` max contiguous block)
  - **Live Free Heap (Wi-Fi STA + mDNS + `ArduinoOTA` active):** **`59,532` B** (`34,804` B max contiguous block)

---

## Repository Layout

```text
Smart_Bunny/
├── firmware/
│   ├── platformio.ini               # PlatformIO config (esp32c3_supermini + native)
│   ├── src/
│   │   ├── main.cpp                 # Main loop, button/touch UX, transitions, life sequencer
│   │   ├── config.h                 # Pinout (incl. GPIO 7 touch), canvas & timing constants
│   │   ├── types.h                  # Pure C++ types, LUT trig, ButtonFsm, TouchFsm, protocols
│   │   ├── secrets.example.h        # Safe template (Hyderabad Aparna Zenon defaults)
│   │   ├── app_state.h/.cpp         # NVS persistence & FreeRTOS mutex state store
│   │   ├── animation/
│   │   │   ├── eye_physics.h/.cpp   # Multi-spring leporine physics & mood profiles
│   │   │   ├── particles.h/.cpp     # Zero-heap 24-slot ambient weather & reaction VFX
│   │   │   ├── expressions.h/.cpp   # 24 expressive moods + Hybrid Clock mini eyes
│   │   │   └── themes.h/.cpp        # 13 studio palettes, cross-fade & Aura Mirror
│   │   ├── display/
│   │   │   └── gfx_primitives.*     # Tilt-aware vectors, arcs, breadcrumb, gradients, 7-seg
│   │   ├── modes/
│   │   │   ├── clock_weather.*      # Digital, Analog & Hybrid Bunny-Clock
│   │   │   ├── productivity.*       # Pomodoro, Timer, Lap Stopwatch, 3 Breath Protocols
│   │   │   └── aura_ui.*            # 21-preset Aura Studio room dial & Live Room dashboard
│   │   ├── net/
│   │   │   ├── ws_protocol.h        # Pure C++ RFC 6455 codec & reconnect backoff
│   │   │   ├── net_manager.*        # Persistent two-way WS, mDNS + IP cache, Open-Meteo/OWM
│   │   │   ├── ota_manager.*        # Always-on ArduinoOTA + rollback verification + UI
│   │   │   └── setup_portal.*       # SoftAP captive portal + /update Web OTA uploader
│   │   └── cli/
│   │       └── serial_cli.*         # 115200-baud configuration & diagnostics CLI
│   └── test/
│       ├── sim_test.cpp             # 20-suite pure C++ host simulation test suite
│       └── mock_aura_e2e.py         # Live localhost TCP mock Aura Studio E2E test
├── LICENSE                          # MIT License (Copyright 2026 Sandeep271958)
└── README.md
```

---

## Ecosystem & Credits

- **[The Aura Studio](https://github.com/Sandeep271958/The_Aura_Studio)** — smart lighting hub, obsidian visual language, and 20-preset WebSocket/HTTP room ecosystem.
- **[Golden Retriever / Hopper Desk Robot](https://github.com/Sandeep271958/Golden_retiever)** — spring-damper eye physics, biological blink profile, and Pomodoro companion spirit.
