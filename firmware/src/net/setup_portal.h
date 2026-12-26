#pragma once

// Launches the blocking obsidian SoftAP captive setup portal ("Smart-Bunny-Setup")
// with Wi-Fi scanning, settings, and browser-based /update OTA firmware uploader.
void runSetupPortalBlocking();

// Launches dedicated browser-based Web OTA mode (/update).
// Uses existing home Wi-Fi STA if connected (http://smart-bunny.local/update),
// otherwise falls back to "Smart-Bunny-Setup" SoftAP (http://192.168.4.1/update).
void runWebOtaBlocking();
