# T397: the USB read stall at 0x240000, tried on board 0001 (abacus #25009; basecamp H268)

On board 0005, abacus's esptool read of the 256 KiB piece at 0x240000 stalled 6 times of 6, on fermion (Windows). The
chip's own MD5s matched, so the flash itself was sound. This tries the same read on board 0001 on lepton (Linux), through
state.sh's container (espressif/idf:v5.4.2, esptool, 460800 baud, USB-JTAG). Board 0005 was not touched.

0x240000-0x280000 holds the end of the app image and whatever lies past it: 0.113 ends at 0x25EEB0, 0.115 at 0x25F520.
On 0005, the bytes from 0x25F000 were 0.67's leftover code. basecamp supplied that piece as 0005 holds it (262,144
bytes, sha256 0b83ace51e1889816b22a65d162b479e6fafee0524112b2e3b9c2bd23acbd62e, firmware only). Its first 126,640 bytes
equal 0.113's image from 0x240000, followed by 336 erased bytes.

| case | reads of 0x240000 + 0x40000 | each read | load (32 threads) |
|---|---|---|---|
| 0.113, 0001's own tail (older firmware, not 0.67 or 0005's) | 3 of 3 whole, the same sha256 | 6.0 s, 347 kbit/s | 24-26 |
| 0.113 with 0005's piece written at 0x240000 | 3 of 3 whole, sha256 = the piece's | 6.0 s | 32-34 |
| 0.115 over it, 0005's 0.67 tail kept from 0x260000 (0005's state now) | 3 of 3 whole, the same sha256 | 6.0 s | 26-30 |
| control, 0x200000 + 0x40000, at 0.113 and 0.115 | 1 + 1 whole | 6.0 s | 29, 39 |

- At 0.115 with 0005's tail, the 64 KiB MD5s at 0x240000, 0x250000 and 0x260000 were 5960403f…, 5080ce87… and d52e33ce….
  These are abacus's expected "after" values for 0005.
- **On lepton, the read doesn't stall with 0005's bytes.** That doesn't clear fermion. The 0005 stall was on Windows,
  with another USB host and driver, and possibly another esptool or baud. The next step is the same read on 0005's
  host, or 0001 moved to fermion.
- **0001 at the end:** 0x260000-0x280000 erased, and a read shows 0.115's image followed by erased flash only. Its own
  state read dc7aa8e7…, the first read's. It boots `ver=0.115`, `load: 842 bytes ok`, X 254.
