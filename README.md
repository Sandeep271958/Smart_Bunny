# Smart Bunny

<div align="center">

### Hybrid Bunny-Bot Desk Companion, Focus Instrument & Aura Studio Controller
**Built for the ESCLabs Bunny Buddy Kit (ESP32-C3 SuperMini + GC9A01 1.28" Round TFT)**

[![Platform](https://img.shields.io/badge/Platform-ESP32--C3%20SuperMini-00f2fe?style=for-the-badge)](https://platformio.org/)
[![Display](https://img.shields.io/badge/Display-GC9A01%20240x240-f59e0b?style=for-the-badge)](https://github.com/moononournation/Arduino_GFX)
[![Aura Sync](https://img.shields.io/badge/Room%20Sync-The%20Aura%20Studio-ec4899?style=for-the-badge)](https://github.com/Sandeep271958/The_Aura_Studio)
[![Weather](https://img.shields.io/badge/Weather-Open--Meteo%20(No%20Key)-10b981?style=for-the-badge)](https://open-meteo.com/)
[![License](https://img.shields.io/badge/License-MIT-a855f7?style=for-the-badge)](./LICENSE)

</div>

**Smart Bunny** takes the physical hardware of the [ESCLabs Bunny Buddy](https://github.com/EDISON-SCIENCE-CORNER/bunnybuddy) kit and fuses it with:
- **Spring-damper eye physics** & Pomodoro focus workflows from [Golden Retriever ("Barki") / Hopper Desk Robot](https://github.com/Sandeep271958/Golden_retiever)
- **Obsidian dark studio aesthetics** & **live local Wi-Fi room-lighting sync** from [The Aura Studio](https://github.com/Sandeep271958/The_Aura_Studio)

---

## Features

- **19 Hybrid Bunny-Bot Expressions** powered by a real-time **Hooke's Law spring-damper physics engine** ($F = -kx - cv$), asymmetric biological blinks (35% rapid close / 65% elastic reopen), micro-tremor, smooth pupil dilation, automatic saccades, and bunny nose twitch:
  - *Core moods*: `Chill`, `Happy`, `Laugh`, `Love`, `Wink`, `Curious`, `Surprised`, `Starstruck`, `Sleepy`, `Shy`, `Angry`, `Dizzy`, `Suspicious`, `Sad`
  - *Engineer / desk moods*: `Deep Focus`, `Late Night` (coffee + blinking `>_`), `Caffeine` (jittery wired eyes), `Victory` (confetti celebration)
  - *ESCLabs tribute*: `Carrot` munching
- **8 Selectable Color Themes** (persisted in NVS): `OBSIDIAN` *(default)*, `AMBER`, `CYBER`, `PINK`, `LILAC`, `MINT`, `SKY`, `MONO`
- **3 Clock Views** with NTP sync & live weather (**zero-API-key Open-Meteo** out of the box, optional OpenWeatherMap fallback): `Digital + Weather`, `Analog + Weather`, and `Hybrid Bunny-Clock` (time with peeking reactive eyes)
- **Pomodoro Focus Instrument**: `25/5` and `50/10` cycles, NVS-persisted **today's session counter & daily streak** (with year & leap-year rollover), and automatic **Aura Studio** lighting sync
- **Aura Studio Wireless Room Dial**: Cycle room lighting presets right from your desk bunny over local Wi-Fi (`HTTP GET /api/state` + lightweight RFC 6455 `WebSocket /ws` push)
- **Quick Countdown Timer**: `1 / 3 / 5 / 10 / 15 min` with auto-start ring and celebratory completion overlay
- **Stopwatch**: Hundredths-of-a-second precision with minute lap arc
- **Box Breathing Pacer (`4-4-4-4`)**: Smooth cosine-eased halo ring for `INHALE / HOLD / EXHALE / HOLD`
- **Smart Desk Ergonomics**: Idle-to-Sleepy auto-dimming (5 min), Night Mode backlight dimming window (default `23:00–07:00`), and non-intrusive 45-min Hydration/Stretch nudges (never interrupts an active focus sprint)
- **Zero-Hardcoded-Secrets Provisioning**: On-demand obsidian SoftAP **Captive Portal** (`Smart-Bunny-Setup`, hold button at boot or type `setup` in Serial) + full 115200-baud Serial CLI

---

## Hardware & Wiring (ESCLabs Bunny Buddy Kit)

> For the 3D-printed case STLs (`rabbit_v2.stl`, `rabbit_lid_deep.stl`, etc.) and official illustrated wiring diagram, refer to [EDISON-SCIENCE-CORNER/bunnybuddy](https://github.com/EDISON-SCIENCE-CORNER/bunnybuddy).

### Bill of Materials
| Part | Notes |
|---|---|
| ESP32-C3 SuperMini | 4 MB flash, no PSRAM (LOLIN C3 Mini also works) |
| GC9A01 1.28" round TFT | 240×240 IPS, SPI |
| 6×6 mm tactile button | Top-of-head face button (diagonal legs) |
| TP4056 USB-C charger | Must have protection (`OUT+` / `OUT−` pads) |
| 3.7 V LiPo cell | Max 5 mm thick (e.g. `503035` or `502030`) |
| SS12D00 mini slide switch | Power on/off |

### Pin Mapping
| From | ESP32-C3 SuperMini | Notes |
|---|---|---|
| Display `VCC` | `3V3` | |
| Display `GND` | `GND` | |
| Display `SCL` | `GPIO 4` | Hardware SPI SCK |
| Display `SDA` | `GPIO 6` | Hardware SPI MOSI |
| Display `RES` | `GPIO 1` | Reset |
| Display `DC` | `GPIO 5` | Data/Command |
| Display `CS` | `GPIO 10` | Chip Select |
| Display `BLK` | `GPIO 3` | PWM backlight |
| Face button (leg 1) | `GPIO 0` | Internal pull-up, active LOW |
| Face button (diagonal leg) | `GND` | |
| On-board `BOOT` button | `GPIO 9` | Acts as secondary button |
| LiPo `+` / `−` | TP4056 `B+` / `B−` | |
| TP4056 `OUT+` | Slide switch middle → side pin → `5V` | |
| TP4056 `OUT−` | `GND` | |

```text
   GC9A01 1.28" TFT         ESP32-C3 SuperMini         Power / Input
  +------------------+      +-----------------+      +-----------------+
  | VCC              |----->| 3V3             |      | 6x6 Head Button |
  | GND              |----->| GND             |<-----| leg1: GPIO 0    |
  | SCL (SCK)        |----->| GPIO 4          |      | leg2: GND       |
  | SDA (MOSI)       |----->| GPIO 6          |      +-----------------+
  | RES (RST)        |----->| GPIO 1          |      | TP4056 + LiPo   |
  | DC               |----->| GPIO 5          |      | OUT+ -> SW -> 5V|
  | CS               |----->| GPIO 10         |      | OUT- -> GND     |
  | BLK (Backlight)  |----->| GPIO 3 (PWM)    |      +-----------------+
  +------------------+      +-----------------+
```

> **Safety Warning:** Slide the Bunny **OFF** before plugging a USB cable into the ESP32-C3 for flashing or Serial Monitor so computer 5 V and battery power never collide. Charge the battery via the TP4056 USB-C port.

---

## Single-Button Controls

Hold the button **~0.65 s** and release to cycle modes (a cyan progress arc fills around the bezel; holding past 0.65 s draws a white ring up to **3 s** for secondary actions):

**`FACES → CLOCK → FOCUS → AURA → TIMER → STOPWATCH → BREATHE → THEME → FACES`**

| Mode | Tap | Hold 3 s |
|---|---|---|
| `FACES` | Next expression (shows name pill) | Toggle auto-cycle ON/OFF |
| `CLOCK` | Cycle `Digital` → `Analog` → `Hybrid` | Toggle 12 h ↔ 24 h |
| `FOCUS` | Start / pause Pomodoro | Switch `25/5` ↔ `50/10` (idle) or reset (running) |
| `AURA` | Cycle & push Aura Studio room scene | Toggle Aura Sync ON/OFF |
| `TIMER` (set) | Cycle `1 / 3 / 5 / 10 / 15 min` (auto-starts in 3 s) | — |
| `TIMER` (run) | Pause / resume | Hold 0.65 s cancels back to timer set |
| `STOPWATCH` | Start / stop | Reset to zero (while stopped) |
| `BREATHE` | Pause / resume box breathing | Reset cycle |
| `THEME` | Next color theme | Toggle Night Mode auto-dimming |

> **Boot into Setup Portal:** Hold the button while sliding the power switch ON to broadcast **`Smart-Bunny-Setup`** and open `http://192.168.4.1` on your phone or laptop.

---

## The Aura Studio Integration

```mermaid
flowchart LR
    B["Smart Bunny (ESP32-C3)"] -- "GET /api/state (4s poll)" --> A["aura-hub.local (The Aura Studio)"]
    B -- "WS /ws JSON scene push" --> A
    A -- "UDP 38899" --> W["Dual Philips WiZ Bulbs"]
    A -- "FastLED 60 FPS" --> S["WS2812B Desk Strip"]
```

- **Live Halo Sync:** When Aura Studio is online, Smart Bunny's ambient halo ring and forehead pips subtly mirror your room's active desk color.
- **Pomodoro Chronobiology Sync:**
  - Starting a **Focus Sprint** pushes `deep-focus` (`#00f2fe` solid desk bias at 95%, 4500K corners at 25%, contrast `+35`).
  - Completing a sprint celebrates and blooms into `warm-minimal` (`2400K` golden amber restorative break wash).
- **Scene Dial (`AURA` mode):** Push `deep-focus`, `warm-minimal`, `cyberpunk`, `aurora`, `sunset`, `cinema`, `zen-sanctuary`, `ocean-abyss`, or `off` directly from the bunny!
- **Graceful Offline Fallback:** If the hub is powered down or unreachable, Smart Bunny uses exponential backoff and keeps every local feature responsive with zero freezes.

---

## Build, Flash & Configure

### 1. Optional Compile-Time Defaults
Copy [firmware/src/secrets.example.h](./firmware/src/secrets.example.h) to `firmware/src/secrets.h` (gitignored) and fill in your defaults, **or** skip this step and configure wirelessly via the captive portal / Serial CLI.

### 2. Build & Upload (PlatformIO)
```bash
cd firmware
pio run -e esp32c3_supermini -t upload
pio device monitor -b 115200
```

### 3. Host Simulation Unit Tests (No Hardware Required)
Verifies spring-damper physics convergence, large-dt sub-stepping, asymmetric blink curve, RGB565 theme parsing, night-mode midnight wrap-around, daily focus streak year/leap-year rollover, box breathing cycle, and Aura Studio JSON + RFC 6455 masked WebSocket framing:
```bash
cd firmware
g++ -std=c++17 -Wall -Wextra -Isrc test/sim_test.cpp src/animation/eye_physics.cpp src/animation/themes.cpp -o test/sim_test && ./test/sim_test
```

### 4. Serial CLI (`115200 baud`)
| Command | Action |
|---|---|
| `help` / `status` | List commands / print heap, WiFi, weather, Aura, and focus stats |
| `0..18` or `face <n>` | Jump directly to an expression (pauses auto-cycle) |
| `mode <name>` | `faces`, `clock`, `focus`, `aura`, `timer`, `stopwatch`, `breathe`, `theme` |
| `theme <0..7>` | Switch color theme |
| `wifi <ssid> <pass>` | Save Wi-Fi credentials to NVS and reconnect |
| `city <name>` | Set Open-Meteo city (geocoded automatically, no API key!) |
| `latlon <lat> <lon> [label]` | Set exact coordinates for weather |
| `tz <posix_tz>` / `24h <on\|off>` | Configure timezone (e.g. `IST-5:30`) and clock format |
| `owm <api_key> <city,cc>` | Optional OpenWeatherMap override (`owm off` reverts to Open-Meteo) |
| `aura <host\|on\|off\|pomo_on\|pomo_off>` | Configure Aura Studio hub & Pomodoro auto-sync |
| `scene <preset_id>` | Push a room lighting scene immediately |
| `night <start> <end> <on\|off>` | Configure Night Mode dimming window |
| `hydrate <on\|off>` | Toggle 45-min hydration/stretch nudges |
| `setup` | Launch `Smart-Bunny-Setup` SoftAP captive portal |
| `reset` | Factory-reset NVS configuration |

---

## Memory Architecture Note (ESP32-C3)

The ESP32-C3 SuperMini has no PSRAM, and the Wi-Fi stack shares SRAM with the display framebuffer. Following ESCLabs' design:
- The flicker-free `Arduino_Canvas` is sized to `240 × 236` (`113,280` bytes, skipping 2 hidden bezel rows top & bottom) and allocated **before** Wi-Fi initializes.
- **Open-Meteo** and **The Aura Studio** run over plain HTTP/WS locally and remotely — avoiding ~50 KB of TLS heap overhead.
- The **Captive Setup Portal** (`WebServer` + `DNSServer`) runs exclusively in dedicated boot/setup mode and reboots afterward, consuming **0 bytes** of normal runtime DRAM.
- Wi-Fi TX power is capped at `8.5 dBm` to stabilize the ESP32-C3 SuperMini's compact ceramic antenna.

---

## Repository Layout

```text
Smart_Bunny/
├── firmware/
│   ├── platformio.ini             # PlatformIO config (esp32c3_supermini + native)
│   ├── src/
│   │   ├── main.cpp               # Main loop, button FSM, adaptive dimming
│   │   ├── config.h               # ESCLabs pinout, canvas geometry & timing constants
│   │   ├── types.h                # Pure C++ types, streak/night/breathe/WS helpers
│   │   ├── secrets.example.h      # Safe template for compile-time defaults
│   │   ├── app_state.h/.cpp       # NVS persistence & FreeRTOS mutex state store
│   │   ├── animation/
│   │   │   ├── eye_physics.h/.cpp # Spring-damper gaze, blinks, dilation, nose twitch
│   │   │   ├── expressions.h/.cpp # 19 Hybrid Bunny-Bot moods + mini eyes
│   │   │   └── themes.h/.cpp      # 8 palettes (OBSIDIAN default) + RGB565 helpers
│   │   ├── display/
│   │   │   └── gfx_primitives.*   # Vector shapes, arcs, 7-seg digits, weather icons
│   │   ├── modes/
│   │   │   ├── clock_weather.*    # Digital, Analog & Hybrid Bunny-Clock
│   │   │   ├── productivity.*     # Pomodoro, Timer, Stopwatch, Box Breathing
│   │   │   └── aura_ui.*          # Aura Studio scene dial & Theme selector
│   │   ├── net/
│   │   │   ├── net_manager.*      # WiFi, mDNS, NTP, Open-Meteo/OWM, Aura WS/HTTP
│   │   │   └── setup_portal.*     # On-demand SoftAP captive setup portal
│   │   └── cli/
│   │       └── serial_cli.*       # 115200-baud runtime configuration CLI
│   └── test/
│       └── sim_test.cpp           # Host-side C++ physics, logic & WS framing tests
├── LICENSE                        # MIT License
└── README.md
```

---

## Credits & Inspiration

- **[ESCLabs Bunny Buddy](https://github.com/EDISON-SCIENCE-CORNER/bunnybuddy)** — hardware kit, pinout, 3D enclosure, and GC9A01 canvas layout inspiration.
- **[Golden Retriever ("Barki") / Hopper Desk Robot](https://github.com/Sandeep271958/Golden_retiever)** — spring-damper eye physics, biological blink profile, and desk-companion Pomodoro spirit.
- **[The Aura Studio](https://github.com/Sandeep271958/The_Aura_Studio)** — obsidian dark studio visual language and local room-lighting WebSocket/HTTP ecosystem.
