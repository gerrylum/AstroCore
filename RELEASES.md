# Releases

Compiled firmware is attached to each release on the repository's **Releases** page, not stored in the code:

- `AstroCore_Pro_v2_<version>_full_install.bin`: first install over USB at address 0x0 (resets settings). See section 1 of the README.
- `firmware.bin`: updates from the Wi-Fi page or the SD card (keeps settings). See section 9.

## Publishing a release (automatic)

GitHub builds and publishes releases by itself (`.github/workflows/firmware.yml`, run by GitHub Actions). To release version 1.2.3:

1. In `AstroCore_Pro_v2/astrocore.h`, set `AC_FW_VERSION` to `"1.2.3"` and `AC_FW_DATE` to the release date (`"YYYY-MM-DD"`; the Firmware card shows it).
2. Write the release notes in `release-notes/v1.2.3.md`. Droids show them (the first 1200 characters, as plain text), so keep them short and plain.
3. Commit and push to `main`.

That's it: on that push GitHub sees a version with release notes and no release yet, so it builds the firmware with esp32 core 3.3.4 and publishes release **v1.2.3** ("Firmware 1.2.3") with `firmware.bin` and the full install image attached, as the latest full release. It takes a few minutes; watch it under the repository's **Actions** tab.

It refuses to publish, and says why under **Actions**, if:
- you push a tag by hand and it doesn't match `AC_FW_VERSION` (droids compare that number), or has no `release-notes/<tag>.md`.

A push to `main` whose version already has a release, or has no release notes yet, only builds. So you can write the notes as you go and publish by adding the file last. Pushing a tag like `v1.2.3` by hand works too.

Every push to `main` also builds the firmware as a check. The files are kept for 30 days on that run's page under **Artifacts**, which is handy for trying a build before releasing it.

## What droids need

Droids with **Check for updates** (section 9 of the README) install a release only when all of these are true:

1. **The repository is public.** The board can't sign in to GitHub.
2. **The version is higher** than the one the droid runs. Each part is compared as a number: 1.0.1 → 1.0.2 → 1.1 → 2.0. Don't use a leading zero like 1.01, which reads as 1.1.
3. **It's a full release:** not a draft, not a pre-release. The automatic releases always are.
4. **It has an asset named exactly `firmware.bin`.**

The board also shows the release's publish date from GitHub.

## Publishing by hand

If you ever need to: build from source with Arduino IDE 2 and esp32 core 3.3.4 (settings in the README; always do a clean build), then on the **Releases** page choose **Draft a new release**, create the tag, paste the notes, attach `AstroCore_Pro_v2.ino.bin` renamed to `firmware.bin` plus the full install image, leave pre-release unticked and publish.
