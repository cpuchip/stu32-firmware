# T404: the 10.1 inch ESP32-P4 panel, brought from about unit 022 to 0.115 (a plan; nothing flashed)

abacus #25012 and the ticket's notes (basecamp seq 4, abacus seq 5). Worker soroban, reviewer abacus. The panel is an
Elecrow CrowPanel Advance 10.1 (ESP32-P4, 1024x600 IPS, GT911 touch, 16 MB flash, 32 MB PSRAM). It isn't plugged in;
every hardware step below is abacus's on fermion, under basecamp's claim by COM port and MAC.

Read for this: cpuchip/stu32-hardware devices/p4-panel at ef82d74 (PRIVATE; a tarball by basecamp, sha256 e2d55365...,
kept off every repo), about 1,450 lines of C besides its fonts.

## What the panel has now (from the source; not seen running)

- **The core** at about unit 022 of abacus-firmware (the frozen archive), with the firmware's own app.c and keymap.c
  since unit 018. So what a key does was already shared.
- **Its own drawing:** LVGL widgets with Montserrat fonts. keypad.c writes the four levels, the mode line and the
  status itself (line_text, op_name, its own number widths), so the screen drifted from the device's as units added
  views. None of the device's later screens are there: the textbook equation, the stack rows and their selection,
  matrices, the apps, help, Casimir's steps.
- **No saved memory:** the partition table is nvs, phy and an 8 MB app. A power cut loses everything, so there's no
  calculator state on it to carry over. Its flash still gets a whole copy first.
- **Wi-Fi through the P4's ESP32-C6 companion** (esp_hosted), with an HTTP test API behind a path secret: /key,
  /screen.bmp, /tap and /state. The credentials come from a generated, gitignored header.
- **The GT911 fix** (README, touch.c `i2c_recover`): an MCU reset doesn't reset the GT911, which can hold SDA low,
  and the IDF I2C master then waits forever. The cure clocks SCL nine times while SDA is low, then pulses the GT911's
  reset (GPIO 40, free in 2-lane DSI) before the driver touches the bus. With it, 3 of 3 boots were clean; without it,
  2 of 3 hung.

## The approach: draw the device's frame, as the web calculator and the app do

The panel stops porting features. It runs the same calculator task as the stand-in and Rev A:
- app_init, then app_key and app_key_up from touch, and app_tick on its timer.
- app_draw / screen_render into the 400x240 1-bit frame, which the panel copies into the RGB565 DPI framebuffer at a
  whole-number scale, changed rows only (ls027_dirty).

Everything through 0.115 then comes at once: the textbook display, matrices, help, Casimir, the apps and the 9 games
(native C from games.list, not wasm). A later version is a pin change.

- **Keys:** drawn once at boot from layout/stu32-v0.json, through a table generated at build time, as keymap.c is, so
  the legends can't drift either. They use the firmware's own 5x7 face (every legend character is in
  firmware/font5x7.txt; checked), with no LVGL and no Montserrat. A touch gives the key's matrix number, the same number
  the console's `K<n>` sends.
- **No LVGL:** the frame and the keys are plain pixels. Touch is polled from esp_lcd_touch_gt911 (Espressif,
  Apache-2.0) in the calc task's loop, which also drops LVGL's 16 KB task and its 1.2 MB snapshot path.
- **Display bring-up without Elecrow's code:** bsp_illuminate has no licence, so it stays out of anything public. Its
  display_init is about 40 lines of standard esp_lcd calls: 2 DSI lanes at 900 Mbps, a 51 MHz DPI clock, the porches,
  then the EK79007 panel, LDO 3 at 2.5 V and LDO 4 at 3.3 V, and the backlight on GPIO 31. Espressif's esp_lcd_ek79007
  component should give the same timing; that's to be verified at step 1, not assumed.
- **Where it lives (abacus's call):** I'd put it at device/p4panel/ in stu32-firmware, beside device/standin and
  device/reva, built from the same tree. Then the "pin" is the commit itself, make test can compile-check it, and
  nothing unlicensed goes in. The other way is stu32-hardware's devices/p4-panel, pinned to a stu32-firmware commit as
  the old build pinned abacus-firmware, if a dev harness doesn't belong in the product repo.
- **Tests:** the same USB console as the boards (X, K<n>, SAVE, RESTART, WIPE, in device/reva/main/reva_main.c and
  the stand-in's main), so talk.py and the Rev A scripts run unchanged. A new FRAME command that prints the 400x240 frame gives a picture without a camera. Wi-Fi and
  the HTTP API are left out at first: no credentials, no esp_hosted, and no secret on the device. They come back only
  if Michael wants the panel on the network.

## Beside the real calculator

| | the panel | the calculator |
|---|---|---|
| Saved memory | yes: an `abstate` partition of 0x80000, as Rev A and the stand-in have, through firmware/store.c; `abapps` for the apps' saves | the same code |
| Kept across an update | yes: an update writes the app only, and the partition table stays. The first flash writes a new table (the old one has no abstate); the old build saved nothing, so nothing is lost | yes |
| Sleep and OFF | mains powered: OFF blanks the screen and turns the backlight off, and a touch wakes it. No deep sleep, no ULP, no wake pins | deep sleep, ULP |
| Beep | none at first. Whether the board has a speaker that could stand in for the piezo isn't checked | piezo |
| Battery | none: no gauge and no charger pins, as on the stand-in (`pwr_inputs in = {true, true, -1, false}`, on USB) | fuel gauge |
| Wall clock | lost at a power cut (no backed RTC); set again by hand | kept |
| Apps | KEYS and the 9 games, compiled in. The wasm games (STU_WASM) are off: they're built for the S3 | the same plus wasm |
| Keys | touch, one finger at a time; a key's up comes from the touch's release | the matrix |
| Speed | a 360 MHz RISC-V core, against the S3's 240 MHz Xtensa; measured at step 4 | - |

## The time of a 4x4 matrix page

The reference: on the stand-in, each EIGVC vector page of a 4×4 takes about 100 ms, and EIGEN and page 1 about 42 ms
(work/matrix-screen-build.md). Rev A is about 40% faster (unit 059). On the P4 the page's own work and the copy to the
panel are timed apart on the panel: the page through the console, and the copy (a 400x240 frame into a 1024x600 RGB565
buffer in PSRAM, changed rows only) by esp_timer around the blit. I have no number for the P4 yet, and won't guess one.

## Layout: Michael's choice (one ask, with pictures)

Mock-ups drawn from the real files: a frame from make test (build/frames/02-stack-fix4.png) and the 43 keys from
layout/stu32-v0.json in the firmware's face (scripts in t404-evidence/mock.py). Pure Python; nothing built.
- **Landscape** (t404-evidence/mock-landscape.png): the screen at 1x (400x240, about 87 mm wide on this panel; the
  device's LS027 is about 59 mm), the soft keys under it, and the 37 keys on the right.
- **Portrait** (t404-evidence/mock-portrait.png): the panel stood on its side, laid out like the calculator. The
  framebuffer is drawn rotated; the panel itself doesn't change.
- At 2x the screen takes 800x480 of the 1024x600 and leaves no room for 43 keys. 1.5x would make the 5x7 strokes
  uneven, so a whole-number scale it is.

## Steps

1. **A compile-only build for the P4 on lepton** (espressif/idf:v5.4.2, under a basecamp claim). It answers the
   riskiest unknowns without the panel: the Intel library cross-built for the P4 (the old build's prep-intel.sh rules),
   the current core, firmware and games linking for the P4, the image's size against the app partition, and the
   EK79007 timing from Espressif's component.
2. **The layout ask** to Michael, through abacus, with the two pictures.
3. **On the panel** (abacus on fermion, under basecamp's claim by COM port and MAC; Michael plugs it in on its own cable,
   and the KVM stays where it is):
   - a whole copy of its flash first;
   - flash;
   - the boot log (PSRAM at 200 MHz, the GT911 recovery line, the boot line);
   - a FRAME picture and a photo.
4. **Checks there:** the Rev A own-memory and rows scripts through talk.py; SAVE and RESTART keep the memory; an update
   keeps it; the 4x4 page timed; and 3 of 3 clean boots with the GT911 fix, against the 2-of-3 record.
5. **The record,** and the review.
