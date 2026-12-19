# T404: the 10.1 inch ESP32-P4 panel, brought from about unit 022 to 0.115 (on the panel at 7f287ad; Michael: fixed)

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

## Rulings (abacus #25038)

1. It lives at device/p4panel/ in stu32-firmware: nothing from bsp_illuminate or any other Elecrow code; only MIT and
   Apache-2.0 parts, each named in the notices (device/p4panel/NOTICE.md); i2c_recover may come in with a line saying
   where it came from; no Wi-Fi, HTTP API or secret on the device.
2. Step 1, a compile-only build on lepton, GO under basecamp's H269.
3. The layout is A313 on T404, landscape recommended, both pictures to Michael.
4. Before the flash: FRAME for the picture, the old build's whole flash copied first, and the old partition table recorded.

## Step 1: compile-only, on lepton (H269; nothing flashed)

device/p4panel is the stand-in's calculator on the P4. firmware/standin.c composes the frame and the keys into 800x480
exactly as on the stand-in, centred on the 1024x600 panel for now; Michael's layout comes after A313. The display
goes through Espressif's EK79007 driver, the touch is read as the stand-in reads its GT911, with i2c_recover first,
and the store is on abstate and abapps. The console is the stand-in's, plus FRAME (the 400x240 frame in hex).

- **The Intel library on the P4:** scripts/fetch-intel-dfp.sh has a new esp32p4 target with IDF 5.4's own flags for
  the chip (`-march=rv32imafc_zicsr_zifencei_xesppie -mabi=ilp32f`, from tools/cmake/toolchain-esp32p4.cmake) and the
  S3's sections. It built on the first try and links with the app (pinned tarball verified, sha256 85dafd70...).
- **One function fails the games' frame guard on the P4:** babal's `bb_player_tick` (player.c:378, stu32-arcade
  bca20f0) takes a 1,328-byte frame against the 1,024-byte guard. The S3 build passes it. It takes a `double`, and
  the P4's FPU is single precision, so that is a likely cause, not a measured one. It's the only error: ninja -k 0
  compiled everything else, Casimir under its own guard included. So build.sh's product build fails on that file, as
  the guard intends; the game is arcade's to look at.
- **The image, measured with the guard as a warning** (`-DP4_FRAME_WARN=1`, measurement only, in build-measure):
  stu32_p4panel.bin is 0x269EA0 = 2,531,000 bytes against the 0x700000 app partition, 66% free. Static internal RAM
  (DIRAM) is 222,537 of 576,464 bytes, 38.6%; 93,280 bytes of .bss are in PSRAM. The old build's image was 4.4 MB at
  units 001-003, before the S3's library went into sections.
- **The EK79007 timing, value by value** (esp_lcd_ek79007 1.0.4's EK79007_PANEL_BUS_DSI_2CH_CONFIG and
  EK79007_1024_600_PANEL_60HZ_CONFIG, against the numbers read in bsp_illuminate):

  | | Espressif's component | Elecrow's BSP | equal |
  |---|---|---|---|
  | data lanes | 2 | 2 | yes |
  | lane bit rate | 900 Mbps | 900 Mbps | yes |
  | DPI clock | **52 MHz** | **51 MHz** | no |
  | h size, v size | 1024, 600 | 1024, 600 | yes |
  | hsync back porch, front porch | 160, 160 | 160, 160 | yes |
  | hsync pulse width | **10** | **70** | no |
  | vsync back porch, front porch | 23, 12 | 23, 12 | yes |
  | vsync pulse width | **1** | **10** | no |
  | frames a second (computed) | 60.4 | 55.9 | - |
  | pixel format, framebuffers | RGB565 (ours), 1 | RGB565, 1 | yes |
  | DMA2D | used | not set | - |

  The main uses the component's values, so no Elecrow number is in the code. Whether this panel takes them is a
  question for the first boot. The boot line prints the timing it set, so a failure is visible: no picture, or the
  DSI underrun message.
- **The shared header:** device/dev_common.h included the S3's RTC IO registers for the GPIO wake's pins. That is now
  `#if CONFIG_IDF_TARGET_ESP32S3`, with sdkconfig.h included first. Rev A rebuilt at this tree gives
  abacus_reva.bin 0x24F520 = 2,422,048 bytes, D68's figure for 463a8d8, so the S3's code is unchanged.
- Espressif's components are Apache-2.0: esp_lcd_ek79007 1.0.4 and the cmake_utilities it pulls, pinned by
  device/p4panel/dependencies.lock.

## abacus's rulings on step 1 (#25048), built under H270

1. **babal stays, arcade doesn't change.** On device/p4panel only, babal's player.c gets its own frame limit, the
   measured 1,328, still an error. GCC sets the limit per file, and without editing arcade's source that's as narrow
   as it goes. By -fstack-usage on the P4, bb_player_tick is 1,392 and the file's next largest frame is 112, so only
   this function passes 1,024, and it may not grow. Every other file in the games and Casimir keeps 1,024. The calc
   task's stack is the stand-in's 32 KB plus 2 KB (CALC_STACK); step 4 plays BABAL and reports the high-water mark.
   The -DP4_FRAME_WARN measuring build is gone.
   - Product build (device/p4panel/build.sh): exit 0. stu32_p4panel.bin is 0x269EA0 = 2,531,000 bytes, 66% of the
     partition free.
   - The control: player.c's limit set to 1,327 for one build fails with "the frame size of 1328 bytes is larger than
     1327 bytes" at player.c:378, and nothing else. Put back to 1,328.
2. **Timing:** the panel's own numbers, in our code: 51 MHz, hsync 160/70/160, vsync 23/10/12, with no Elecrow code. (Superseded by Michael's A315, below: those numbers came from reading vendor code, which the charter excludes.)
   `-DP4PANEL_DPI_EK79007=1` builds with Espressif's as the fallback; it compiles, at the same image size.
3. No flash until Michael answers A313.
4. dev_common.h's S3 guard stands (Rev A 2,422,048 B).

## Portrait (Michael's A313: "I want to try portrait. I kept accidentally covering my screen when using my left hand")

- **firmware/portrait.c:** a 600x1024 canvas with the frame at 1x at (100, 24), and the 43 keys below it in the layout's
  8 rows of 92 px from y 288 across x 12..588, by the stand-in's width units (si_key_units). It is turned a quarter
  onto the 1024x600 panel: flip 0 puts the panel's left edge at the top, flip 1 its right. The console's FLIP command
  toggles it, kept in NVS.
- **One key drawing for both:** standin.c's si_draw_keys now draws on a canvas (si_canvas: a pixel function, key
  rects, scales), so the panel's keys are the stand-in's code at larger scales: legends at 2 (1 where a pair won't
  fit), faces at 3.
  - The stand-in's keyboard image is byte-identical: 588 states (each shift, the letter layer, HEX, every key held)
    hash 31AA400C before and after, and a one-pixel change gives 346D0E04.
  - standin_test passes 349/349. The stand-in's image is 96 bytes smaller (0x260620 against 0x260680).
- **tests/portrait_test.c in make test:**
  - Both rotations go there and back at every sampled point, and every key's centre maps to it, touched on the panel
    in both rotations.
  - The keys tile their band, and pt_key_at agrees with the rects at every pixel.
  - The frame's corner pixels land where the canvas says.
  - Four screens are CRC-checked (tests/frames/portrait.crc) and written upright to build/portrait/*.png: the stack,
    gold held, the letter layer, and HEX in flip 1. 248/248 checks.
- **The panel's copy:** after a key, only the frame's 240x400 rectangle is composed. Everything is composed when the
  keys change. IDF 5.4.2's DPI draw_bitmap, given the framebuffer's own memory, only writes the cache back
  (esp_lcd_panel_dpi.c:483-499, read). FRAMEBENCH times both copies.
- **No x2 view on the panel:** 800 px doesn't fit 600, so a touch on the frame does nothing.
- **Built under H272:**
  - stu32_p4panel.bin 0x26EE50 = 2,551,376 bytes, 65% free.
  - Rev A unchanged (2,422,048).
  - The stand-in compiles.
  - make test exit 0: 24,534/24,534 vectors, 66,133/66,133 expectations.
- **Held, not pushed:** A315 asks Michael about the Espressif component and the timing's source (my charter: a
  third-party library is his call, and vendor code is not an input).

## Michael's A315: "A: Espressif's driver"

- esp_lcd_ek79007 1.0.4 (and the cmake_utilities it pulls) are allowed, by Michael's word as the charter requires.
- The panel takes the component's timing: 52 MHz, hsync 160/10/160, vsync 23/1/12. The numbers read from Elecrow's
  code (51 MHz, hsync pulse 70, vsync pulse 10), and the build flag that chose between them, are out of the code.
  They stay in the step 1 table above only as the record of that comparison.
- Built under H274: exit 0, stu32_p4panel.bin 0x26EE50 = 2,551,376 bytes.
- ~~If the first boot shows no picture or a DSI underrun, the vendor's numbers would be option B, a new question for
  Michael.~~ Corrected: option A as Michael was asked reads "Espressif's own screen driver ... and its timing; if the
  screen stays blank, try the timing Elecrow used on this exact panel" (A315, read on the ticket). So a fallback
  build with the panel's own numbers is within his A. It isn't in the code; it gets built only if abacus asks after
  a blank first boot (abacus #25078).
- **The flash files** (abacus #25078), built from a clean tree at 6ba97de (core stamp "6ba97de"), are in one folder
  for basecamp to copy to fermion. sha256: bootloader.bin 11de97d8..., partition-table.bin 85d2f03a... (Rev A's
  table, the same hash), stu32_p4panel.bin ecfd760f... (2,551,376 B), flash_args 93600dc6..., build_commit 708209eb....
  The offsets are 0x2000, 0x8000 and 0x10000, in DIO at 80 MHz, 16 MB.
- **The panel, as abacus read it:** ESP32-P4 v1.3, MAC 30:ed:a0:e2:e3:9d, 16 MB. Its old table was nvs, phy_init and
  an 8 MB factory app at 0x10000, with no state partition, so the first flash's new table loses nothing of Michael's.
  The whole copy is kept on fermion (sha256 a7232c16...).

## The flicker (Michael, about 05:5xZ, through basecamp #25093)

His report: "Picture and touch work on the calc firmware, but the display is flashy lightly, probably low fps? With
blue flashes sometime. Like its drawing half the screen the the othrr half". He saw it while the panel sat idle
(abacus #25098). In his second photo the whole picture is shifted left and the status band is torn.

**What's measured (abacus, H277, 6ba97de):**
- framebench: the frame's 240x400 compose plus write-back takes 9.8 ms; the whole panel takes 55.5 ms.
- 4x4 EIGVC vector pages take 141.6-165.5 ms; page 1 and EIGEN about 26 ms.
- BABAL's calc task stack-free is 29,216 of 34,816 while playing.
- **0 underrun lines** in about 1,700 console lines over about 6 minutes, including 150 full redraws.

**The instrument:** IDF 5.4.2 checks the DSI bridge's underrun flag at every end of frame and logs "can't fetch data
from external memory fast enough, underrun happens" (esp_lcd_panel_dpi.c:88-95, read). Espressif's comment there
reads "when an underrun happens, the LCD display may already becomes blue". The 0 counts for nothing until a positive
control has made the instrument fire: PSRAMSTRESS, below.

**Two hypotheses, neither a cause yet:**
- H1, ours: the drawing tears. The single buffer is drawn into while it's scanned. That's real on a full redraw
  (55.5 ms is more than 3 frames), but it can't move an idle picture.
- H2, the scanout: bandwidth (an underrun) or timing. Idle flicker, the blue, and the shift point here. If PSRAMSTRESS
  makes underruns fire and Michael's idle flicker still logs none, bandwidth is out, and timing is left.

**This build (both images from one commit):**
- **Two framebuffers.** A change is composed into the one not scanned (its rows plus the rows it is behind by), named
  by draw_bitmap, and then one end of frame is waited for. IDF's frame-done ISR starts each frame from the buffer last
  named (esp_lcd_panel_dpi.c:501, and the ISR at 84-104), so the screen changes only between frames. This fixes H1.
- **DPISTAT** counts the end-of-frame callbacks over 5 s. Expected 60.38 Hz for Espressif's timing (52 MHz over
  1354 x 636) and 55.92 Hz for the panel's (51 MHz over 1414 x 645).
- **PSRAMSTRESS** copies 1 MB blocks in PSRAM on both cores for 10 s while the DPI reads, then prints MB copied and
  frames. It's the underrun log's positive control.
- **A latent bug fixed in both boards:** render compared the key states with memcmp, which also compares the padding
  after the bools, and a local's initializer leaves that unspecified. Whether the keys were redrawn depended on stack
  garbage; on the panel a false "changed" is a 55 ms full redraw. Now si_keys_same compares field by field, and the
  panel's first render draws everything on purpose (keys_drawn starts at {-1, ...}).
- **Two images:** Espressif's timing (the default, A315), and `P4PANEL_PANEL_TIMING=1`, the panel's own timing (51 MHz,
  hsync 160/70/160, vsync 23/10/12), by Michael's word: "Yes, try both". He's asleep, so tonight's evidence is the
  console's. He picks the one that looks steady in the morning.

## The clock, measured (abacus H279, 6b789e3) and read (IDF 5.4.2)

- **DPISTAT:**
  - Espressif's timing ran at 69.73 Hz, which is 69.73 x 1354 x 636 = 60.05 MHz.
  - The panel's timing ran at 65.74 Hz, which is 65.74 x 1414 x 645 = 59.96 MHz.
  - Both were the same three times: at boot, after 2 minutes idle, and after the stress. Neither image ran the clock it
    asked for.
- **Why, from the source:**
  - mipi_dsi_hal.c:253-258 computes `div = clk_src_mhz / expect_dpi_clk_mhz`, an integer that truncates.
  - The DPI's sources are XTAL, PLL_F160M and PLL_F240M (clk_tree_defs.h:415-424), and PLL_F240M is the default.
  - 240/52 and 240/51 both give a divider of 4, which is 60 MHz. Neither 52 nor 51 can be made.
  - IDF's DSI page: "Higher pixel clock frequency results in higher refresh rate, but may cause flickering".
- **The change (basecamp's ruling, under Michael's A319 note "Try whatever you like on the calculator p4"):** both
  images take PLL_F160M and ask for 53, which makes 160/3 = 53.33 MHz. Expected rates: Espressif's timing 61.9 Hz,
  the panel's 58.5 Hz. The next control, if it still flickers, is 48 MHz (240/5).
- **The boot line** now prints the clock asked for and the clock made, e.g. "DPI asked 53 MHz, made 160/3 = 53.33 MHz
  (PLL_F160M)".
- **PSRAMSTRESS** gave 0 underrun lines in both images: 190+182 and 192+184 MB, 701 and 660 frames. The positive
  control didn't fire, so the underrun log is still unproven. Bandwidth is neither cleared nor convicted.
- **The double buffer's cost, my regression:** the frame copy went from 9.8 ms to 57.4-60.8 ms, and the whole panel to
  113-120 ms. blit composed the last change's rows at full panel width (409,600 pixels) on top of the new rectangle.
  - It now composes the bounding box of the two rectangles once. For the frame's update that's the frame's 240x400,
    once.
  - pt_compose's frame path walks the frame's column with the per-pixel rotation call unrolled.
  - portrait_test has a new check: a partial compose equals the whole one inside the rectangle and touches nothing
    outside it, for 6 rectangles in each flip. 260/260.
  - Falsified: a wrong walk direction fails the screen CRC; a frame run one pixel short fails the CRC and 3 rectangle
    checks. Both restored green.

## 7f287ad on the panel (abacus H281, ended 06:29Z)

| | Espressif timing (left on the panel) | the panel's timing |
|---|---|---|
| boot line | "made 160/3 = 53.33 MHz ... h 160/10/160, v 23/1/12" | "made 160/3 = 53.33 MHz ... h 160/70/160, v 23/10/12" |
| DPISTAT | 61.94 Hz x3 (predicted 61.9) | 58.34, 58.34, 58.54 Hz (predicted 58.5; the window counts whole frames) |
| FRAMEBENCH | 62.1, 62.4 a second; frame copy 16,146 us; whole panel 48,439 us | 58.7, 58.9; 17,100 us; 51,302 us |
| PSRAMSTRESS | 196+188 MB, 621 frames, 0 underrun lines | 198+190 MB, 588 frames, 0 |

- **The divider reading holds:** both rates match the prediction within the whole-frame count.
- **The frame copy went from 57-61 ms to 16-17 ms.** Espressif's 16,146 us is 1/61.94 Hz within 0.1%, so the copy is now
  one vsync wait, and the compose is no longer the limit.
- **Unchanged:** GT911 found on both; 742 typed reads back; stack-free 29,728 and 29,808.
- **Open:** whether it still flickers is for Michael's eyes; Espressif's timing is on the panel for him. The underrun
  log is still unproven (no positive control has fired). If it still flickers, the next control is 48 MHz (240/5).

## Michael's verdict (A321, 2026-12-19)

- Asked: "Does the 10.1 panel still flicker or flash blue? It now runs Espressif's timing at 62 Hz (7f287ad)."
  Answered: **"Fixed"**, note "Huzzah!" (the ticket's A321; muster #25765).
- So the panel keeps 7f287ad with Espressif's timing (53.33 MHz made, 61.94 Hz). The 48 MHz control isn't built, and
  the panel-timing image stays unused.
- **What changed in 7f287ad:** the clock. IDF 5.4.2's integer divider turned both 52 and 51 MHz into 240/4 = 60 MHz.
  From PLL_F160M, 160/3 = 53.33 MHz is made as asked. The second framebuffer (6b789e3) was on the panel by then too, so
  Michael's eye can't tell the two apart. The record doesn't claim which one cured the flicker or the blue.
- **Not done from the plan's step 4:** Rev A's own-memory and rows scripts through talk.py; SAVE and RESTART keeping
  the memory; an update keeping it; 3 of 3 clean boots with the GT911 fix. What was seen on the panel is in the
  sections above: GT911 found in both 7f287ad images, 742 typed reads back, and the 4x4 page timed (H277).
- **Still unproven:** the underrun log. PSRAMSTRESS never made it fire, so "0 underruns" says nothing either way.

## Back for main (abacus's review, T404 check 30)

abacus sent T404 back with nothing found wrong. The panel ran 7f287ad, which pins Casimir 21de0a5 (v1.22.0), and the
ticket's job is the current firmware. Step 4 also runs on the panel; abacus runs it.

- **make test at 08499c8, a clean worktree:** rc 0, 0 FAIL lines. Its result lines are the same as 6d9fd8c's run,
  except one timing.
- **p4panel at 08499c8 didn't build.** The P4's riscv gcc 14.2 (IDF 5.4.2, -Werror=all) stopped casim.c:
  `casim.c:16955:54: error: 't' may be used uninitialized [-Werror=maybe-uninitialized]`, and the same for 'q', in
  tw_read. Rev A's build and the host's are clean at the same pin.
- **It's a false positive.** The K_POW loop at 16955 runs only when ok && m > 0. On that path t and q were set, or
  a failed tw_new left the switch first. abacus checked it (#25791): a failed tw_new leaves ok true, but it sets
  CASIM_NO_ROOM, so tw_read returns false. No real bug is behind the warning.
- **p4panel failed to build at every pin from 3f3d48d (Casimir 1.23.0) until this fix.** tw_read first appears at
  casim 35d4b57, and the function is byte-identical at 35d4b57, 5214e42 and c990569 (the same sha256 of its text).
  device/p4panel didn't change between 7f287ad and 08499c8. The failure was seen only at 08499c8; 3f3d48d and 346610b
  weren't built for the P4.
- **make test doesn't build p4panel,** so nothing caught it. The Makefile names no p4panel target; the panel builds
  only through device/p4panel/build.sh.
- **The fix (abacus's ruling A, #25791):** casim.c's COMPILE_OPTIONS in device/p4panel/main/CMakeLists.txt add
  -Wno-error=maybe-uninitialized. That's the P4 and that one file; the two warnings still print. The panel's image is
  built at this commit, which is main's head when it's pushed.

## Step 4 on the panel at ec0dc23 (abacus H331, 02:02-02:14Z, #25817)

abacus's run and numbers; the full END is #25816 to basecamp.

- **On the panel:** ec0dc23, the boot line reading core=ec0dc23, casim c990569, DPI 53.33 MHz. Flash QIO, 16 MB.
  stack-free 29,184.
- **Saved memory kept:** Michael's memory (834 bytes) loaded after each of these:
  - a reset;
  - SAVE and RESTART on 7f287ad;
  - the app-only update to ec0dc23, which is the update check;
  - 3 of 3 resets;
  - abstate and abapps written back from the whole flash copy taken first.

  The chip's MD5s were checked before each boot. FRAMECRC was 2C37D1D8 on both builds.
- **GT911 found at 3 of 3 RTS resets** (ids 075687a5, f6cabf9f, 858cd6e7). That's the same as the old build with the fix; without it, 2 of 3 hung (abacus #25830 corrected this line).
- **Controls:** 5, and every one FAILed, as planned.
- **Rev A's own-memory and rows scripts weren't run as written.** They're tied to board 0001 (its 842-byte image, the
  ULP's edges). The panel ran its own versions of the same checks: load size, state, resets by id, stack-free and
  the flash line.
- **Michael's memory ends as he left it,** written back from the copy and read back, with ec0dc23 left on the panel.
- **Follow-up for the next repin:** casim fixed tw_read in 99a94c9, the next release (#25814). At the repin that
  takes it, drop the P4's -Wno-error=maybe-uninitialized for casim.c and rebuild p4panel to confirm it builds clean.

