# Releases

Compiled firmware is attached to each release on the repository's **Releases** page, not stored in the code:

- `AstroCore_Pro_v2_<version>_full_install.bin`: first install over USB at address 0x0 (resets settings). See section 1 of the README.
- `firmware.bin`: updates from the Wi-Fi page or the SD card (keeps settings). See section 9.

## Publishing a release that droids pick up

Droids with **Check for updates** (section 9 of the README) install a release only when all of these are true:

1. **The repository is public.** The board can't sign in to GitHub.
2. **The version is higher** than the one the droid runs. Set `AC_FW_VERSION` in `AstroCore_Pro_v2/astrocore.h` (for example `"1.1"`), and set `AC_FW_DATE` next to it to the release date (`"YYYY-MM-DD"`; the Firmware card shows it as the running firmware's release date). Build, and tag the release with the same number: `v1.1`. Numbers are compared part by part, so 1.0.1 and 1.1 both count as newer than 1.0, and 1.10 is newer than 1.9.
3. **It's a full release:** not a draft, and **Set as a pre-release** unticked. Pre-releases are never offered, so use them for builds you want to test by hand first.
4. **It has an asset named exactly `firmware.bin`**, the app image (`AstroCore_Pro_v2.ino.bin` from the build, renamed). Attach the full install image too, for new boards.

The board reads the release's description and shows it as the release notes (the first 1200 characters, as plain text), along with the release's publish date from GitHub.

Build from source with Arduino IDE 2 and esp32 core 3.3.4 (settings in the README). Always do a clean build.
