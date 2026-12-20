# Releases

Compiled firmware is attached to each release on the repository's **Releases** page, not stored in the code:

- `AstroCore_Pro_v2_<version>_full_install.bin`: first install over USB at address 0x0 (resets settings). See section 1 of the README.
- `firmware.bin`: updates from the SD card or the Wi-Fi page (keeps settings). See section 9.

Build from source with Arduino IDE 2 and esp32 core 3.3.4 (settings in the README). Always do a clean build.
