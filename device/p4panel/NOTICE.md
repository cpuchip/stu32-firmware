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

Nothing from Elecrow (its board-support demo has no licence), and no Wi-Fi, HTTP or secret on the device.
