#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace qr
{
// Minimal QR Code encoder (ISO/IEC 18004): byte mode, error correction level M,
// versions 1..10 (up to ~213 bytes -- enough for a Wi-Fi SSID/passphrase payload).
// No third-party library: the Wi-Fi Battle hotspot screen must work offline in the APK.
//
// `modules` is `size * size`, row-major, 1 = dark. Returns false when the text does
// not fit or the encoder rejects the input.
bool encode(const std::string &text, std::vector<uint8_t> &modules, int &size);

// Payload understood by the stock Android/iOS camera apps: joining the hotspot becomes
// one tap for the joiner, so the game never needs the CAMERA permission.
// `WIFI:T:WPA;S:<ssid>;P:<pass>;H:false;;` with \;,:" escaped by a backslash.
std::string wifiPayload(const std::string &ssid, const std::string &pass, bool hidden = false);

// Renders the symbol to an opaque PNG at `path` (absolute path) and returns true on
// success. Implemented in QrCodePng.cpp so the encoder above stays engine-free/testable.
bool writePng(const std::string &text, const std::string &path, int scale = 8, int border = 4);
} // namespace qr
