/*
  AstroCore Pro v2 firmware by Gerry Valentine
  For the AstroCore Pro v2 board (ESP32-S3-WROOM-1-N8).
  Based on AstroCore Control Unit v1.8.

  Arduino IDE settings (Tools menu):
    Board:            ESP32S3 Dev Module   (esp32 by Espressif, version 3.x)
    USB CDC On Boot:  Enabled
    Flash Size:       8MB (64Mb)
    Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS)
    PSRAM:            Disabled

  All settings are changed from the Wi-Fi page, an SD card settings file or
  USB serial commands - no need to edit this code. See README.md.
*/
// The code lives in the other tabs: setup() and loop() are in main.cpp.
#include "astrocore.h"
