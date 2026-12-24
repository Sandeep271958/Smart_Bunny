#pragma once

// Copy this file to `secrets.h` (which is gitignored) if you want compile-time
// default credentials baked into the firmware.
//
// Alternatively, leave this untouched and configure everything wirelessly over
// the Smart-Bunny-Setup captive portal (hold button during power-on, or send
// `setup` over Serial at 115200 baud) or directly via Serial CLI commands!

#define DEFAULT_WIFI_SSID    ""
#define DEFAULT_WIFI_PASS    ""

// POSIX TZ string (e.g. "IST-5:30", "UTC0", "EST5EDT,M3.2.0,M11.1.0")
#define DEFAULT_TZ_INFO      "IST-5:30"
#define DEFAULT_CLOCK_24H    false

// Weather defaults (Open-Meteo requires NO API key!)
// Leave lat/lon as 0.0f to resolve DEFAULT_CITY_NAME automatically via HTTP geocoding,
// or set exact coordinates to skip geocoding.
#define DEFAULT_CITY_NAME    "Chennai"
#define DEFAULT_WEATHER_LAT  0.0f
#define DEFAULT_WEATHER_LON  0.0f

// Optional OpenWeatherMap override (leave empty to use zero-key Open-Meteo)
#define DEFAULT_OWM_API_KEY  ""
#define DEFAULT_OWM_CITY     ""

// The Aura Studio smart lighting hub on your local Wi-Fi
// Example: "aura-hub.local" or static IP "192.168.1.50"
#define DEFAULT_AURA_HOST    "aura-hub.local"
#define DEFAULT_AURA_ENABLED true
