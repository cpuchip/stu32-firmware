# root.c's raw frame as a PNG, cropped to what is drawn and enlarged k times (dark pixels black).
# usage: python3 root-png.py IN.raw OUT.png [k]
import sys, zlib, struct
raw = open(sys.argv[1], 'rb').read(); k = int(sys.argv[3]) if len(sys.argv) > 3 else 3
W, H = 400, 240
dark = [[(raw[y*50 + x//8] >> (x % 8)) & 1 for x in range(W)] for y in range(H)]
ys = [y for y in range(H) if any(dark[y])]; xs = [x for x in range(W) if any(dark[y][x] for y in range(H))]
y0, y1, x0, x1 = max(0, ys[0]-6), min(H, ys[-1]+7), max(0, xs[0]-6), min(W, xs[-1]+7)
rows = []
for y in range(y0, y1):
    rows += [b'\0' + bytes(0 if dark[y][x] else 255 for x in range(x0, x1) for _ in range(k))] * k
ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', (x1-x0)*k, (y1-y0)*k, 8, 0, 0, 0, 0)) +
                              ch(b'IDAT', zlib.compress(b''.join(rows))) + ch(b'IEND', b''))
