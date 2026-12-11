#pragma once

// Copy this file to WifiSecrets.hpp and fill in your private presentation values.
// WifiSecrets.hpp is ignored by Git to keep the password out of commits.
namespace wifi_secrets
{
    inline constexpr char SSID[] = "YOUR_LAPTOP_HOTSPOT_SSID";
    inline constexpr char PASSWORD[] = "YOUR_LAPTOP_HOTSPOT_PASSWORD";

    // Check the laptop's active hotspot IPv4 address with `ipconfig`.
    inline constexpr char SONG_SERVER_BASE_URL[] = "http://192.168.137.1:8000/";
}
