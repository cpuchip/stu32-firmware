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

**Two exceptions, ruled by abacus (#25048):**
- babal's `bb_player_tick` takes a 1,328-byte frame on the P4 (1,392 by -fstack-usage), over the games' 1,024-byte
  guard, which the S3 passes. On this panel only, player.c's limit is that 1,328, still an error. Every other file
  keeps 1,024. The calc task's stack is the stand-in's 32 KB plus 2 KB for it.
- The DSI timing is the panel's own, measured over months under its old build: 51 MHz, hsync 160/70/160, vsync
  23/10/12. These are numbers, not Elecrow's code. `-DP4PANEL_DPI_EK79007=1` takes Espressif's instead.

Nothing from Elecrow (its board-support demo has no licence), and no Wi-Fi, HTTP or secret on the device.
