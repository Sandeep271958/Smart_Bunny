#pragma once

// Launches an on-demand obsidian glassmorphic SoftAP captive portal
// ("Smart-Bunny-Setup" at http://192.168.4.1) to configure WiFi, city,
// timezone, and Aura Studio host from any phone or laptop.
// Keeps normal runtime DRAM 100% free (reboots cleanly after saving).
void runSetupPortalBlocking();
