# device/p4panel: what it is built from (T404; abacus #25038)

- **This repository** (MIT): the core, the portable firmware (firmware/standin.c draws the frame and the keys), and
  p4panel_main.c. The GT911 bus recovery in p4panel_main.c comes from our own old panel build (stu32-hardware
  devices/p4-panel main/touch.c at ef82d74, written for this project).
- **Espressif's esp_lcd_ek79007** 1.0.4 (Apache-2.0), the EK79007 panel driver and its 1024x600 timing, fetched by
  the IDF component manager and pinned by dependencies.lock. It pulls **espressif/cmake_utilities** (Apache-2.0).
- **ESP-IDF** 5.4.2 (Apache-2.0), in Espressif's pinned image.
- **The Intel Decimal Floating-Point Math Library** (BSD-3-Clause, third_party/LICENSE.intel-dfp.txt), cross-built
  for the P4 by scripts/fetch-intel-dfp.sh.
- **The games** in games.list, each with its own licence there.

**Two exceptions:**
- babal's `bb_player_tick` (abacus #25048) takes a 1,328-byte frame on the P4 (1,392 by -fstack-usage), over the games' 1,024-byte
  guard, which the S3 passes. On this panel only, player.c's limit is that 1,328, still an error. Every other file
  keeps 1,024. The calc task's stack is the stand-in's 32 KB plus 2 KB for it.
- Espressif's EK79007 driver and its timing are used by Michael's word (A315, option A: "Espressif's driver"), as
  third-party libraries are his call under the clean-room charter.
- The flicker test build (`P4PANEL_PANEL_TIMING=1 device/p4panel/build.sh`) uses the timing this panel ran on under
  its old build (51 MHz, hsync pulse 70, vsync pulse 10), by Michael's word on T404: "Yes, try both".

Nothing from Elecrow (its board-support demo has no licence), and no Wi-Fi, HTTP or secret on the device.
