# AstroCore Pro v2 firmware 1.0.7

Firmware for the AstroCore Pro v2 board (ESP32-S3), the dome controller for your R2. What it does:

- **Sound** plays straight from the microSD card through the onboard amplifier: any MP3, with no pauses between sounds.
- **The dome never twitches** around sounds. The servo has its own 6 V supply and keeps moving smoothly while sounds play.
- **Nothing blocks:** sounds, volume tones and mode changes run alongside motion, and the stick stays responsive at all times.
- **Settings without editing code:** change them from your phone (Wi-Fi page), an SD card file or USB serial.
- **Firmware updates** with one button (**Check for updates**, through your home Wi-Fi), or from the SD card or the Wi-Fi page.
- **Battery warning**, receiver-loss failsafe and status LED patterns.
- **Any dome servo:** 180°, 270° or 360° positional, or continuous rotation.
- **Saved settings survive firmware updates.**
- **Favorite sounds:** name any MP3 on the card and play it with one tap on the Wi-Fi page.
- **Custom animations:** build your own routines from blocks (dome moves, sounds, waits, repeats, OUT2/OUT3) and play them from the app or in personality mode.
- **No remote needed:** everything the transmitter does is on the Wi-Fi page's Remote card, including turning the dome with a speed slider.
- **Motion sensor mode:** motion starts personality mode.
- **Volume up / down / mute** (10 levels) on the page and the transmitter, and **any MP3** as the startup and mode-change sounds.
- **Manage the SD card from your phone:** upload, rename and delete sounds without taking the card out.
- **Home Wi-Fi:** pick your home network from a list and join it too, so the page opens from any phone or computer at home. It's saved only once it connects.
- **First-run setup:** the first time the app opens, a few screens walk through naming the droid, the dome servo, a sound test, home Wi-Fi and quiet hours.
- **Name your droid:** the name shows at the top of the app and becomes the droid's Wi-Fi network name.
- **Quiet hours:** no random sounds at night, or quiet ones, while the dome keeps moving.
- **Forgot the Wi-Fi password?** Hold BOOT for 10 seconds to put it back to `astrocore`.

## 1. First-time setup (once, over USB)

A brand-new board has nothing on it, so the first install is over USB and needs the **full install image**, `AstroCore_Pro_v2_1.0.7_full_install.bin`. It holds the startup loader, partition table and firmware together. After that, update with `firmware.bin` from the SD card or the Wi-Fi page (section 9). Those updates keep your settings; a USB full install resets them.

**Put the board in install mode:** connect it to the computer with a USB-C data cable (USB power alone is fine; the servo rail stays off). Hold **BOOT**, tap **RST**, then release **BOOT**. The computer sees a new serial port, usually called "USB JTAG/serial debug unit".

**Option A: browser, nothing to install (easiest).** Use Chrome or Edge on a computer; phones and Safari can't do this.
1. Open **https://espressif.github.io/esptool-js/**.
2. Press **Connect** and pick the board's port. The page should report an ESP32-S3. (If connecting or flashing fails, pick a lower baud rate such as 115200 and try again.)
3. In the row for the file, set the flash address to **0x0** (it may start at another value) and choose `AstroCore_Pro_v2_1.0.7_full_install.bin`.
4. Press **Program** and wait for it to finish (well under a minute).
5. Press **Disconnect**, then tap **RST** on the board to start the new firmware.

**Option B: Arduino IDE (if you want to change the code).**
1. Install **Arduino IDE 2** and, in Boards Manager, **esp32 by Espressif Systems** (version 3.x).
2. Open `AstroCore_Pro_v2/AstroCore_Pro_v2.ino`. All the other files in the folder open as tabs.
3. Tools menu:
   - Board: **ESP32S3 Dev Module**
   - USB CDC On Boot: **Enabled**
   - Flash Size: **8MB (64Mb)**
   - Partition Scheme: **8M with spiffs (3MB APP/1.5MB SPIFFS)** (two 3.2 MB firmware slots, needed for SD and Wi-Fi updates)
   - PSRAM: **Disabled**
4. Put the board in install mode as above, choose its port, and click **Upload**. Tap **RST** when it's done.

No extra libraries are needed. The MP3 decoder (minimp3, public domain) is included in the folder.

**Check it's running:** open a serial monitor at 115200 baud (Arduino IDE's Serial Monitor, or the **Console** tab of the browser flasher). Tap **RST** and the startup log appears. Type `status` for a summary. The board's Wi-Fi, **AstroCore-XXXX**, comes up straight away (section 7).

**Command line (optional):** `esptool --chip esp32s3 write-flash 0x0 AstroCore_Pro_v2_1.0.7_full_install.bin` (older esptool versions spell it `write_flash`).

## 2. SD card

The SD card that comes with the board is ready to use. What goes where:

| Path | Use |
|---|---|
| Any MP3, in the main folder or in folders up to two levels deep | Random and personality sounds. Personality mode, **Random sound**, CH3 single click and the animation **Random sound** block pick from every MP3 on the card, except the startup and mode-change sounds and any you leave out (see **Sound files**, section 7). Up to about 800 sounds. Numbered files such as `/0001.mp3` in the main folder work too. |
| `/random_skip.txt` | Sounds left out of random play (made by the Wi-Fi page). One `/path/file.mp3` per line; can also be edited on a computer |
| `/02/001.mp3` | Default startup and mode-change sound. You can choose any other file in Settings → Sound (section 7) |
| `/03/` | **No longer needed.** Volume cues are now generated tones. |
| `/animations/` | Your animations (made by the Wi-Fi page, see section 7), one small text file each |
| `/favorites.txt` | Your favorite sounds (made by the Wi-Fi page, see section 7). Can also be edited on a computer: one `Name = /path/file.mp3` line per favorite |
| `/settings.txt` | Optional settings file, applied at power-up (see section 8) |
| `/firmware.bin` | Optional firmware update (see section 9) |

Any MP3 bitrate or sample rate works, mono or stereo. FAT32-formatted cards up to 32 GB are safest.

## 3. Controls

| Input | Action |
|---|---|
| CH3 single click | Random sound (manual mode), from any folder (section 2). Uses a shuffle, so every sound plays once before any repeats, never the same one twice in a row. |
| CH3 double click | Personality mode on/off (plays the mode change sound) |
| CH3 triple click | **New:** Wi-Fi on/off (rising/falling chirp) |
| Hold CH3 + CH5 right / left | **Volume up / down** one level per push; keep CH5 held to keep going. Press CH3 first, then CH5. The dome doesn't move while CH3 is held. A rising pair of beeps means up, a falling pair down, a single blip that you're already at 10 (or 1). Works in personality mode too. If your transmitter mixes CH5 and CH6 onto CH5 (two dome buttons), that's CH3 + either dome button |
| CH3 long press (about 1 s, then release) | **Mute on/off**. A descending bloop confirms mute, an upward sweep unmute. Volume up or down also unmutes |
| CH5 hold left/right | 180°/270° servo: dome to the left/right endpoint. Continuous servo: spins that way while held, ramps to a stop on release. |
| CH5 double click | Center the dome (manual mode, 180°/270° servo only) |
| BOOT button | Press: Wi-Fi on/off. **Hold 10 s:** Wi-Fi name and password back to the defaults (below) |
| CH4 IN | Available for OUT2/OUT3 to follow (Settings → Outputs), or for a motion sensor (section 6) |
| Wi-Fi page, Remote card | Everything above without a transmitter (section 5) |

**Status LED (STAT):**
- Steady: ready
- Slow "breathing": personality mode
- Slow blink: receiver signal lost (only shown if a receiver was working since power-up, so app-only droids don't blink)
- Double blink: low battery
- Fast blink: SD card or sounds missing
- Flicker: BOOT held for more than 3 seconds (Wi-Fi reset coming)

**Forgot the Wi-Fi password?** Hold **BOOT** for 10 seconds. After 3 seconds the STAT LED flickers and the speaker ticks once a second; at 10 seconds a rising sweep plays and the droid's Wi-Fi comes back on with password **astrocore**, under the droid's name (or AstroCore-XXXX if it has none). Nothing else changes: servo, sounds, home Wi-Fi and every other setting are kept. Let go before 10 seconds to cancel. The reset is noted in Diagnostics → Saved events.

## 4. Dome servo type

Pick the servo in **Settings → Dome servo (OUT1) → Servo type**. The page then shows only the settings that apply to that type.

Changing the type loads suitable starting values, so a 180° servo is never driven to 270° and stalled against its end stop. Check the values afterwards.

| | 180° servo | 270° servo | 360° servo (positional) | Continuous rotation |
|---|---|---|---|---|
| Starting values | 500–2500 µs, center 90°, endpoints 0° / 180° | 500–2500 µs, center 135°, endpoints 0° / 270° | 500–2500 µs, center 180°, endpoints 0° / 360° | Stop pulse 1500 µs, full speed at ±400 µs |
| CH5 hold | Go to endpoint | Go to endpoint | Go to endpoint (180° each way: both meet at the back) | Spin while held |
| Centering (double click, Center button) | Yes | Yes | Yes | No. Without a position sensor the board can't know where the dome is |
| Personality mode | Random positions within ± range of center | Same | Same | Random spins (direction, speed, length) with pauses. Unlimited rotation; it usually turns back the way it came |
| Receiver signal lost | Hold or return to center (setting) | Same | Same | Stops |

**360° positional or continuous?** Both are sold as "360° servos". A *360° positional* servo (for example the Feetech FT6335M, "magnetic coded") goes to an angle anywhere in a full circle and holds it; set it up as **360° servo (positional)**. A *continuous rotation* servo can only spin at a speed; its name often ends in R (FS5106R). If a servo set up as continuous only moves a little and springs back when you let go of the button, it's a positional servo: choose 360° (or 180°/270°) instead.

Some older 180° servos use 1000–2000 µs instead of 500–2500 µs. If yours only turns about 90° across the full range, or buzzes at the ends, change the two pulse settings.

**Setting up a continuous rotation servo:**
1. On the **Dome test** card, press **Hold stop pulse (10 s)**. If the dome creeps, adjust **Stop pulse** in Settings (a few µs at a time) until it stands still.
2. Use **Spin left / Spin right** at a low speed. If the slowest speeds don't turn, raise **Offset where it starts to turn**.
3. If the dome turns the wrong way, tick **Reverse direction**.
4. **Turn the signal off when stopped** (on by default) stops any remaining creep on most servos. Turn it off if your servo twitches when it stops.

Other continuous settings: spin speed when holding CH5, ramp time (smoothness), and the personality spin speeds and lengths. The personality pauses use the normal pause settings.

## 5. Using the app instead of a remote

The **Remote** card on the Wi-Fi page does everything the transmitter does, so a droid can run with no receiver at all:

| Transmitter | Remote card |
|---|---|
| CH5 hold left/right | The **dome slider**: slide left or right to turn the dome, and the further from the middle, the faster. All the way is the **Top speed** setting (positional servos) or the **Spin speed** setting (continuous servos). Let go and it springs back and the dome stops where it is; a small dead zone in the middle ignores a wobbly finger. If the phone loses its connection, or you switch apps, while you're sliding, the dome stops on its own. With a positional servo, a small gauge under the slider shows where the dome is (for example *Dome at 162° (0–270°)*) |
| CH5 double click | **Center** (180°/270° servos) |
| — | **Random move**: one dome move to a random spot within the personality roaming range, at a random speed (40–100 % of top speed). With a continuous servo, one random spin using the personality spin settings. App only |
| CH3 double click | **Personality mode**. After a tap the button rests for 1.5 seconds (it dims), so an accidental double tap can't switch the mode straight back |
| CH3 single click | **Random sound** (plus **Stop sound** and favorites) |
| CH3 + CH5 / CH3 long press | Speaker buttons: **volume down** (one wave), **volume up** (two waves) and **mute** (speaker with an ✕; it lights up while muted). 10 levels, with the same tones |
| — | **Motion sensor mode** (when a sensor is set up, section 6) |

The transmitter and the page can be used together; the most recent command wins. Turning the dome from the page ends personality mode, as the dome commands on the page always have.

**Tips for droids without a remote:**
- Wi-Fi is on for 10 minutes after power-up and turns off when nobody's connected. Without a remote, set **Settings → Wi-Fi → Turn off after** to **0** so it stays on. Otherwise, press **BOOT** or power-cycle to turn it back on.
- For hands-off running, use **Start in personality mode at power-up** or motion sensor mode.

## 6. Motion sensor mode

Connect a motion sensor (the stock HC-SR505 PIR sensor, for example) and R2 wakes up when someone walks by. This works like the motion sensor version of the v1 firmware:

- **Motion** starts personality mode. By default it wakes silently; it can play a wake sound of your choice instead (below). The mode-change sound is kept for when you switch modes yourself.
- **More motion** keeps it going.
- **No motion for 60 seconds** (adjustable) ends personality mode and the dome re-centers (a continuous servo just stops). R2 then waits for the next motion.
- For the first **30 seconds after power-up** the sensor is ignored, because PIR sensors give false triggers while they warm up. Motion that's still there after 30 seconds starts it.

**Wiring.** The sensor has three wires: red +, brown −, orange signal.
- **Orange (signal) → AUX GPIO 4** (or 5, 6, 15). The stock sensor, an **HC-SR505**, outputs 3.3 V on motion, which is safe for the AUX pins. An unconnected AUX pin reads as "no motion", so nothing triggers if the sensor is unplugged. RC IN CH4 also works (RC IN accepts 3.3 V or 5 V), but the channel you pick stops working as a receiver input. A different sensor whose signal can reach 5 V must go on RC IN, never AUX.
- **Red and brown (power)** go to the **+** and **−** of a spare **OUT2 or OUT3** header (6 V, only with the battery connected, not on USB alone). The AUX header only has 3.3 V, and the HC-SR505 needs 4.5–20 V.

**Settings → Motion sensor:**
- **Sensor connected to:** pick the pin you used (AUX GPIO 4 for the wiring above).
- **Sensor signal:** high = motion (most PIR sensors) or low = motion.
- **Stay active after the last motion:** 60 s by default.
- **Motion sensor mode on at power-up:** on by default, so a droid with no remote or phone works straight away.
- **Play a sound when motion wakes the droid:** off by default.
- **Wake sound:** the MP3 it plays then (`/02/001.mp3` to start with). Any file on the card; it's never picked for random play while it's in use, and it follows the file if you rename it.

Turn the mode on or off any time with **Motion sensor mode** on the Remote card, which also shows what the sensor is doing. USB: `motion on|off`.

If you turn personality mode on yourself, the sensor won't end it. If you turn it off while there's still motion, the sensor waits for the motion to clear before it can start again.

## 7. Wi-Fi settings page

1. Turn Wi-Fi on (it's on for 10 minutes after power-up by default) and join the network **AstroCore-XXXX** (or your droid's name, once you've named it) with password **astrocore**.
2. The page usually opens by itself. If it doesn't, browse to **http://192.168.4.1** or **http://astrocore.local**.

**First-run setup.** On a new board (or after **Restore defaults**), the app opens with a short setup, six screens with a Back button and **Skip setup** on each:
1. **Name:** the droid's name. It shows at the top of the app and in the browser tab, and becomes the Wi-Fi network name (unless you've set a different one under Settings → Wi-Fi).
2. **Dome servo:** pick 180°, 270°, 360° positional or continuous rotation, then set it up right there: the calibration slider and Save as center / endpoint buttons for a positional servo, or Hold stop pulse with ±1/±5 µs nudges for a continuous one. A tick box reverses the direction.
3. **Sound:** shows how many sounds are on the SD card (or that there's no card), with Play a sound and volume buttons.
4. **Home Wi-Fi** (optional): the Home Wi-Fi card, the same as on its own screen.
5. **Quiet hours** (optional, below).
6. **All set:** a summary. If the name changes the Wi-Fi network name, **Switch now** restarts the droid's Wi-Fi under the new name (your phone disconnects: join the new network, same password); otherwise it changes at the next restart.

Boards that were already set up before this firmware skip it. Run it again any time with **Run first-run setup** on the Settings card.

**Quiet hours** (Settings → Quiet hours). Between the two hours you pick (10 pm to 7 am to start with), the droid's own sounds change: random sounds and animations in personality mode, the motion wake sound, and the startup sound (for a restart at night). **The droid's own sounds** chooses what happens to them:
- **Don't play** (the default): personality mode moves the dome in silence and plays no animations, motion wakes the droid silently, and there's no startup sound.
- **Play at low volume:** they all still play, at the **Low volume** level (1–10, 2 to start with). If your normal volume is lower, that's used. In first-run setup a **Test** button plays a sound at the level you pick.

Either way the dome keeps moving, and sounds and animations you play yourself, the volume tones and the low-battery beep play as normal. The Status card shows *Quiet hours until 7 am* (or *Quiet hours (low volume) until 7 am*) while they're on.
- **The clock.** The board has no battery-backed clock. It gets the time from the internet when it's on your home Wi-Fi, or from your phone or computer every time it opens the app (the page sends its clock and time zone, so daylight saving is handled). The time survives a restart, but not switching the power off.
- If the droid doesn't know the time yet (just switched on, no home Wi-Fi, no phone connected), quiet hours can't apply, and the Status card says *Quiet hours: time not known yet*. Opening the app fixes that.
- The same hour in **From** and **Until** means quiet hours never start. The time zone setting fills itself in; you don't need to touch it.

**On phones:** the page works in any phone browser from about 2017 on (iPhone iOS 11+, Android Chrome 58+).
- It usually opens in the phone's "sign in to network" pop-up. Everything works there except, sometimes, downloading the settings file and uploading firmware. For those, close the pop-up and open **http://192.168.4.1** in Safari or Chrome.
- If the phone warns that the network has no internet, choose to stay connected.
- On Android, use **http://192.168.4.1**: many Android phones can't open `astrocore.local`.

**On tablets and opened foldables** the page gets a menu on the left, and each item opens its own screen, so you don't scroll one long page:
- **Tablets** (about 820 px wide and up, either way round, and computers): a full sidebar with the droid's name, the logic display, a small status panel (battery, mode, volume, home Wi-Fi), and the menu: **Remote, Animations, Favorites, Sound files, Home Wi-Fi, Settings, Diagnostics, Firmware**. Animations, favorites and sound files show how many there are.
- **Opened foldables and small tablets** (about 640–820 px): the same menu as a narrow strip of icons with short labels.
- **Phones**, and phones turned sideways, keep the single page as before.

The **Remote** screen shows Status, Remote, Animations and Favorite sounds together, so playing things is one tap away. **Settings** lists the setting groups on the left and shows one group's settings on the right. **Diagnostics** is always open there (on a phone it folds, as before). The browser's Back button goes back to the previous screen, and each screen has its own address (for example `http://192.168.4.1/#sounds`), which you can bookmark.

At the bottom of the menu, **Stop everything** stops at once: any sound, any animation, personality mode, motion sensor mode, and the dome (it stays where it is).

The page has a dark "service panel" look. The small LED strip in the top corner is a logic display: it twinkles while personality mode is on, sends a slow ping out from the center while motion sensor mode is watching for motion (with a quick white flash when motion wakes the droid), and shows a dim steady pattern otherwise. With reduced motion turned on in your phone's settings, the watching pattern holds still.

The page shows:
- **Status:** live battery voltage, mode, dome angle (or spin speed for a continuous servo) and volume, plus a bar for each receiver channel.
- **Remote:** the dome slider (left/right, further = faster), center, random move, personality mode, motion sensor mode, random and stop sound, volume down, up and mute (see section 5).
- **Animations:** your own routines, one button each; tap to play (see below).
- **Favorite sounds:** one button per favorite; tap to play (see below).
- **Sound files:** everything on the SD card, with upload, rename and delete (see below).
- **Dome calibration** (180°/270° servos): drag the slider to move the dome, then save that spot as the left endpoint, center or right endpoint.
- **Dome test** (continuous servos): spin left/right for 2 seconds at a chosen speed, stop, and hold the stop pulse for trimming.
- **Settings:** everything from the dome servo to sound, personality mode, the motion sensor and Wi-Fi. Changes apply and are saved as soon as you make them (there's no Save button). Wi-Fi name and password changes apply after a restart.
- **Diagnostics:** why the board last restarted, and its log (see below).
- **Firmware:** upload a new `.bin`.

**Favorite sounds.** Press **Edit** on the Favorite sounds card, then **+ Add favorite**. Pick a file from the list (type to search, ▶ to preview), and give it a name; the name is filled in from the file name if you leave it blank. Use ↑ ↓ to reorder and ✕ to remove, then **Save favorites**.

- Any MP3 on the card can be a favorite, including files in folders (two levels deep), not just the main folder.
- Up to 40 favorites, names up to 32 characters.
- The list is saved on the SD card as `/favorites.txt`, so it stays with the sounds it points to. If a favorite's file is no longer on the card, its button is dashed and says so.
- Tapping a favorite plays it straight away, replacing any sound that's playing. It works in manual and personality mode.

**Animations.** Build your own routines from blocks and play them with one tap. Animations are app only: there is no transmitter shortcut for them.
- **Make one:** press **+ New animation**, give it a name, and add blocks with **+ Add block**:

  | Block | What it does |
  |---|---|
  | **Move dome** | To an angle left or right of center, slow, medium or fast (positional servos) |
  | **Center dome** | Back to center, at a speed (positional servos) |
  | **Random move** | Like the Random move button |
  | **Spin** | At a speed for a time (continuous servos) |
  | **Play sound** | Any MP3 on the card (▶ previews it) |
  | **Random sound** | A random sound, picked the way personality mode picks them |
  | **Stop sound** | Stops the sound that's playing |
  | **Volume** | Changes the volume for the rest of the animation, then puts it back |
  | **Wait** | A pause in seconds |
  | **Repeat** | Runs the blocks inside it 1 to 20 times (repeats can go 3 deep) |
  | **Move output** | OUT2 or OUT3 to a position from 0° to 180° (500–2500 µs), for whatever you've plugged in. It goes back to its own setting when the animation ends |

- **Then / At the same time:** between two blocks you choose whether the next one waits for the one before to finish (**Then**: a sound until it ends, a dome move until the dome gets there, a wait for its time) or starts with it (**At the same time**). So R2 can scream while his dome whips around. The dome does one move at a time, though: two dome blocks (Move dome, Center dome, Random move, Spin) can't be set to start together, and a dome block always waits until the dome has finished the dome block before it, even with a sound or a wait in between.
- **⋯** on a block moves it up or down, duplicates it or deletes it.
- **Timeline:** shows when each block runs, with the dome's path, sounds and outputs. Drag the slider under it to see which blocks run when; on a computer there's also a top-down view of the dome. Sound lengths are estimated from file sizes, so the real timing can differ a little.
- **Play on droid** saves and plays it; **Done** saves and closes. Tap an animation on the card to play it, and tap it again to stop. Using the dome from the transmitter or the page, or the Center or Random move buttons, also stops it.
- **Also play now and then in personality mode:** in personality mode, some moves are replaced by one of the animations marked this way. How often is set in **Settings → Personality mode → Play an animation instead of a move** (25 % by default; 0 = never).
- Animations are saved on the SD card in `/animations/`, so they travel with the card. Up to 40 animations, up to 256 blocks each once repeats are counted. If you rename or delete a sound file an animation uses, that block is skipped.
- A block that doesn't fit your servo type is skipped and says so: Move dome and Center dome on a continuous servo, and Spin on a positional servo.
- Playing an animation turns personality mode off, the same as the other dome buttons on the page.

**Sound files.** This card shows every MP3 on the SD card, by folder, with its size and what it's used for (Favorite, Startup sound, Mode sound). Each file also shows **Plays at random** (green): personality mode and Random sound can pick it. Tap it to switch to **Left out of random**, and tap again to put it back. The startup and mode-change sounds show **Never random**. The list is saved on the card (`/random_skip.txt`) and follows a file when you rename it.  Big folders start closed; tap a folder to open it, or type in the search box.
- **Upload:** pick the folder under **Upload to**, press **Upload MP3s** and choose one or more files. Each file shows its progress. A file with the same name as one already in that folder is skipped, unless you tick **Replace files that have the same name**. Only MP3s can be uploaded.
- **Upload a folder:** choose a folder on your computer (for example your whole sound library). Its contents go into the main folder and its sub-folders are kept, so `sounds/02/001.mp3` becomes `/02/001.mp3`. Files that aren't MP3s, hidden files and anything more than two folders deep are skipped. Works in Chrome, Edge and Safari on a computer.
- **Random and personality sounds:** new uploads join them straight away, from any folder. No restart needed.
- **Rename:** changes the name in the same folder (`.mp3` is added for you). Favorites and the startup and mode sounds that use the file are updated to the new name.
- **Delete:** tap **Delete**, then **Confirm** within 4 seconds. If the file is a favorite or a sound setting, you're told first. Only MP3s can be deleted from here.
- **New folder:** makes a folder in the main folder, ready to upload into.
- **Delete folder:** at the bottom of an open folder. Nothing is deleted until you confirm: the page says how many MP3 files and folders go with it, and warns if the folder holds the startup or mode-change sound, favorites or your animations. Deleting removes everything in the folder, including other kinds of files and the folders inside it. The main folder can't be deleted.
- If the file chooser doesn't open on a phone, you're probably in the network sign-in pop-up: open **http://192.168.4.1** in Safari or Chrome instead (see "On phones" above).

**Home Wi-Fi.** The **Home Wi-Fi** card joins your home network as well as keeping the droid's own network:
1. Press **Find networks**. Nearby networks are listed, strongest first, with signal bars and a lock on those that need a password.
2. Tap yours and enter its password (**Show** reveals what you typed). For a network that doesn't broadcast its name, use **Hidden network…** and type the name exactly.
3. Press **Connect**. The card shows **Connecting…** for up to 25 seconds, then either:
   - **Connected and saved**, with the droid's address on your network, for example **http://192.168.1.57**. Open that, or **http://astrocore.local**, from any phone or computer at home. On Android, use the number.
   - **Couldn't join**, with the reason: wrong password, network not found, or signal too weak. **Nothing is changed**: a network is saved only once the board has connected to it, and if one was already saved, the board goes back to it. **Try again** reopens the password box.

More about home Wi-Fi:
- To rejoin the saved network without retyping, tap it and leave the password blank.
- **Forget network** removes it. **Try again now** appears if the saved network can't be reached.
- While it's connected at home, Wi-Fi stays on (the "turn off after" timer is paused).
- Away from home, it gives up after 20 seconds and carries on with its own network only. It tries again every 5 minutes while no phone is connected to the droid's own network.
- Only 2.4 GHz networks show up and work (the ESP32 has no 5 GHz radio). Networks that need a work or school login (WPA Enterprise) are listed but can't be used.
- Anyone on your home network can open the page, the same as anyone who joins the droid's own network.
- A phone connected to the droid's own network may drop off for a few seconds when the board joins your home Wi-Fi, and then reconnect by itself. That's normal: both networks have to use the same channel. The card shows the result when it's back.
- The password is kept on the board. It's never shown on the page or put in the settings file. A settings file can still set `homeSsid` and `homePass`; those are saved without the connection test.

**Diagnostics.** If R2 plays the startup sound out of the blue, or personality mode turns itself off, the board has probably restarted. The card starts folded, with a one-line summary (how long the board has been running and why it last restarted); tap its heading to open it. It remembers whether you left it open, and the status bar's warning after an unexpected restart opens it too. Opened, it shows:
- **How long it has been running**, and its free memory: now, at its lowest, and the largest free block. Free memory that keeps falling over hours points to a memory leak.
- **The last 10 restarts**, each with its time, its reason and how long the board had been running before it. The reasons are: *Power switched on*, *Reset button*, *Restarted by the firmware* (with why: an update, the restart button, …), *Power dip (brownout)* (check the battery and wiring, and whether the dome servo stalls), *Crash*, and *Froze (watchdog)* (both firmware faults). A crash also shows crash details: send those with the log so the fault can be found. The status bar warns after an unexpected restart.
- **Saved events**, listed first: home Wi-Fi drop-outs (with the router's reason code) and update problems, the last 12. They're kept in flash, so unlike the log they survive switching the power off.
- **The log**, from before the last restart and since. It survives a restart, but not switching the power off. Every personality mode change is logged with its cause (CH3 double-click, motion sensor, low battery, the app, …), and memory health every 10 minutes. It refreshes every 5 seconds while the card is open, so **Copy** and **Download log** get the latest.

**Download log** saves all of it, with the restart history, as a text file to send. **Clear history** empties the restart list and the saved events.

If the web page ever stops responding for 45 seconds, the board restarts itself, and the restart list says what it was doing (*web froze: …*).

Wi-Fi turns itself off after 10 minutes with nobody connected. That's adjustable, and keeps 2.4 GHz traffic away from your receiver.

## 8. Settings file and USB commands

- **Settings file:** use **Download settings file** on the page (or the USB command `settings`) to get the text format. Edit it, save it to the SD card as `/settings.txt`, and power up. It's applied, saved, and renamed `settings_applied.txt`.
- **USB serial** (115200 baud): `help`, `status`, `settings`, `set <key> <value>`, `save`, `defaults`, `play <n>`, `random`, `stop`, `vol <1-10>|up|down`, `mute [on|off]`, `center`, `goto <deg>`, `spin <-100..100> [ms]`, `personality on|off`, `motion on|off`, `wifi on|off`, `update [check|status|install]`, `reboot`.

`spin` is for continuous servos: `spin 40 3000` spins right at 40% for 3 seconds, `spin -40` spins left for 2 seconds, `spin 0` stops, and `spin 0 10000` holds the stop pulse for 10 seconds.

In a settings file, keep the `servoType` line first. Changing the type loads its starting values, and the lines after it override them.

Saved settings are kept through firmware updates. A setting added by a newer firmware starts at its default; one that was removed is ignored.

**Settings at a glance** (beyond the dome and personality basics):
- Servo type (180°, 270° or continuous) and the continuous rotation settings
- Reverse direction
- Start in personality mode
- "Start sounds only when the dome is still" (on by default)
- Volume: 10 levels plus mute. The board remembers the last volume you set (5 seconds after you stop changing it) and starts at that volume next time; mute isn't remembered. Loudness at volume 10 (default 80 %)
- Startup sound and mode change sound: any MP3 on the card, or none. Choose them in **Settings → Sound** with the same searchable picker as favorites (▶ previews)
- Tone pitch and mute-bloop loudness
- Receiver failsafe (hold or center)
- OUT2/OUT3 mode: off, fixed position, or follow CH3/CH4/CH5
- Low-battery voltage (off by default; 10.5 V for 3S LiPo, 11.5 V for 12 V lead-acid)
- Wi-Fi name, password and timeout
- Motion sensor input, signal polarity, hold time and power-up state
- How often personality mode plays one of your animations
- Droid name (`droidName`), quiet hours (`quietOn`, `quietFrom`, `quietUntil` as hours 0–23, `quietMode` 0 = don't play / 1 = low volume, `quietVol` 1–10) and time zone (`tz`, a POSIX rule such as `STD6DST5,M3.2.0,M11.1.0`, set by the app)

## 9. Updating firmware later

The **Firmware** card shows the version this droid runs and its release date, for example *firmware 1.0.7, released Dec 23, 2026*.

**The easy way: Check for updates.** With the droid connected to your home Wi-Fi (section 7), open the **Firmware** card and press **Check for updates**. To make room for the secure connection to GitHub, the droid restarts briefly into **update mode**: only home Wi-Fi and the update run (the STAT LED blinks), then it restarts normally, without the startup sound. The page says so and reconnects by itself after about half a minute, with the result:
- **Up to date:** nothing to do.
- **Version X is available:** its release date and release notes are shown. Press **Install version X** and confirm. The droid restarts into update mode, downloads the update (about 1.5 MB), installs it and restarts on the new version, which takes about a minute. Keep it powered on. Settings are kept, and the page reconnects and reloads by itself.
- **Couldn't check for updates** or **Update failed:** the message names the server it couldn't reach. The Diagnostics card's log has the details: the secure connection's error and the free memory at that moment. Nothing is changed when a download fails; try again, and if it keeps failing, download `firmware.bin` from the Releases page and install it from the Firmware card instead.
- If something goes wrong (no internet, the download stops), you're told why and nothing is changed. Press **Try again**. If anything goes wrong in update mode itself, the next start is a normal one.

Update mode exists since 1.0.3. A droid on 1.0.2 or earlier needs 1.0.3 installed by hand once (below); after that the button works.

Only full releases are offered, never test (pre-release) versions. The button needs home Wi-Fi because the droid's own network has no internet. USB: `update` checks, `update status` shows the result, `update install` installs.

**Installing a file yourself:**

1. Download `firmware.bin` from the releases page (github.com/gerrylum/AstroCore/releases), or build your own: in Arduino IDE, use **Sketch → Export Compiled Binary**, and use `AstroCore_Pro_v2.ino.bin` from the sketch's `build` folder.
2. Install it either way:
   - **SD card:** copy it to the card root renamed **firmware.bin** and power up. STAT lights while flashing, then blinks 3 times and the board restarts. A rejected file gives a fast flicker, the old firmware keeps running, and the reason is in `firmware_error.txt`.
   - **Wi-Fi:** Firmware → choose the file → Update firmware.

The ESP32 keeps the previous firmware in a second slot, so an interrupted update never bricks the board. Updates keep your settings. If a sketch ever stops USB from working, hold BOOT and tap RST to force upload mode.

**Boards that ran the internal-storage test firmware** (December 2026) have a different flash layout, with smaller 1.6 MB firmware slots. This firmware runs fine on them after an SD or Wi-Fi update, but do one full install over USB (section 1) to get the full-size slots back. That resets settings.

**Building it yourself after that test firmware:** do a clean build. Arduino keeps a copy of the old `partitions.csv` in its build folder, and a normal rebuild can still use it. In Arduino IDE, change the Partition Scheme to something else and back, or restart the IDE, before uploading.

## Pin map

| Function | GPIO | Function | GPIO |
|---|---|---|---|
| OUT1 (dome) / OUT2 / OUT3 | 11 / 17 / 16 | RC CH3 / CH4 / CH5 | 13 / 44 / 37 |
| STAT LED | 18 | VIN sense (÷11) | 7 |
| I2S BCLK / LRCLK / DOUT | 21 / 47 / 48 | Amp enable | 14 |
| SD CLK / CMD / D0–D3 | 39 / 38 / 40, 41, 42, 2 | SD detect | 1 |
| I2C SDA / SCL (Qwiic) | 9 / 10 | AUX | 4, 5, 6, 15 |
| BOOT button | 0 | USB D− / D+ | 19 / 20 |

## Files

| File | Contents |
|---|---|
| `AstroCore_Pro_v2.ino` | Sketch entry (setup/loop are in `main.cpp`) |
| `astrocore.h` | Pin map, settings structure, shared declarations |
| `control.cpp` | RC inputs, dome motion, personality mode, outputs, battery, LED, USB console |
| `audio.cpp` | MP3 playback, tones, volume, amplifier control |
| `settings.cpp` | Settings list, flash storage, SD file import |
| `anim.cpp` | Animations: file format, checking and loading (played by `control.cpp`) |
| `diag.cpp` | Diagnostics: restart history, the log kept through restarts, crash details |
| `clock.cpp` | Clock (from home Wi-Fi or the phone) and quiet hours |
| `favorites.cpp` | Favorite sounds list (`/favorites.txt`) and the SD file list for the page |
| `sdfiles.cpp` | SD card file manager: list, upload files or a folder, rename, delete, new folder |
| `storage.cpp` | Mounts the SD card (4-bit, with a 1-bit fallback) |
| `web.cpp`, `webpage.h` | Wi-Fi access point and settings page |
| `updater.cpp`, `rootcerts.h` | Check for updates: reads the latest GitHub release and installs its `firmware.bin` |
| `sdloader.cpp` | SD card firmware loader (runs before setup) |
| `main.cpp` | Startup sequence and log |
| `minimp3.h`, `minimp3_impl.cpp` | MP3 decoder (CC0 public domain) |
