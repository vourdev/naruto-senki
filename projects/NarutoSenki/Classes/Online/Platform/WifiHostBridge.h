#pragma once

#include <string>

namespace online
{
namespace wifi
{
// Android LocalOnlyHotspot bridge (Java: WifiHostBridge.java). All calls are safe on
// other platforms / when the Java class is missing: they return an empty/failed result.

// Requests the hotspot. Returns immediately; poll `hotspotInfo()` for state:
// "idle" -> "starting" -> "ready" (or "failed" / "denied").
std::string startHotspot();
std::string stopHotspot();

// "ssid|pass|band|state|error" (band = "5" / "2.4" / "?"; empty fields allowed).
std::string hotspotInfo();

// "ssid|freqMhz|is5g|ip" for the Wi-Fi the phone is currently joined to.
std::string networkInfo();

// Asks for ACCESS_FINE_LOCATION (needed by LocalOnlyHotspot on Android 8-12).
bool requestPermissions();
std::string permissionState();

// Builds the standard Wi-Fi QR payload for the running hotspot and writes a PNG to the
// writable path. Returns the absolute path, or "" when no hotspot is ready.
std::string writeHotspotQr(const char *fileName = "narsen_hotspot_qr.png");
} // namespace wifi
} // namespace online
