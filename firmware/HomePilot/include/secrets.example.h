#pragma once

// Template for the local configuration file.
//
// Copy this file to include/secrets.h and fill in your own values.
// include/secrets.h is git-ignored, so real credentials are never committed.

// Wi-Fi network the ESP32 should join.
#define WIFI_SSID "your-wifi-ssid"
#define WIFI_PASSWORD "your-wifi-password"

// Base URL of the Django backend as reachable from the ESP32 on your network.
// No trailing slash. The backend must listen on 0.0.0.0 (e.g. 0.0.0.0:9000),
// not only on 127.0.0.1, or the ESP32 cannot reach it.
// Example: "http://192.168.1.50:9000"
#define SERVER_BASE_URL "http://192.168.1.50:9000"
