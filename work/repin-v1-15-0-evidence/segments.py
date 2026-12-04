# An ESP app image's segments (esptool's format: a 24 B header with the segment count at byte 1, then each segment
# as load address, length, data), the end of the last one, and the bytes after it (the checksum's padding to 16 B, the
# checksum, and the SHA-256 when byte 23 says it is appended). Usage: segments.py BIN...
import struct, sys
for p in sys.argv[1:]:
    b = open(p, "rb").read()
    assert b[0] == 0xE9, p
    n, hash_appended = b[1], b[23]
    off, segs = 24, []
    for _ in range(n):
        addr, ln = struct.unpack_from("<II", b, off)
        segs.append((off, addr, ln))
        off += 8 + ln
    pad_to = (off + 1 + 15) // 16 * 16          # the checksum byte ends a 16 B block
    tail = pad_to + (32 if hash_appended else 0)
    print(p)
    for o, a, l in segs:
        print(f"  file 0x{o:07x}  load 0x{a:08x}  len {l:8d}  ends 0x{o + 8 + l:07x}")
    print(f"  last segment ends at {off}; checksum block ends {pad_to}; with the SHA-256: {tail}; file {len(b)}; slack before the checksum {pad_to - 1 - off}")
