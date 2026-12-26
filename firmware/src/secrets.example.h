#pragma once

// Copy this file to `secrets.h` (gitignored) if you want compile-time defaults,
// or configure wirelessly via the Smart-Bunny-Setup captive portal (hold button
// at power-on, or send `setup` over Serial at 115200 baud) or Serial CLI.

#define DEFAULT_WIFI_SSID    ""
#define DEFAULT_WIFI_PASS    ""

// POSIX TZ string (India Standard Time)
#define DEFAULT_TZ_INFO      "IST-5:30"
#define DEFAULT_CLOCK_24H    false

// Weather defaults: Hyderabad (Aparna Zenon, Nanakramguda / Puppalaguda)
// Pre-seeded exact coordinates give instant Open-Meteo weather with zero API key!
#define DEFAULT_CITY_NAME    "Hyderabad"
#define DEFAULT_WEATHER_LAT  17.4102f
#define DEFAULT_WEATHER_LON  78.3586f

// Optional OpenWeatherMap override (leave empty for zero-key Open-Meteo)
#define DEFAULT_OWM_API_KEY  ""
#define DEFAULT_OWM_CITY     ""

// The Aura Studio smart lighting hub on your local Wi-Fi (auto two-way WebSocket!)
#define DEFAULT_AURA_HOST    "aura-hub.local"
#define DEFAULT_AURA_ENABLED true

// Optional ArduinoOTA password (leave empty for open LAN updates via smart-bunny.local)
#define DEFAULT_OTA_PASSWORD ""
