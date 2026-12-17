#!/usr/bin/env python3
"""T404 layout mock-ups for the 10.1" P4 panel (1024x600): a calculator frame (build/frames/*.png, 400x240 1-bit,
made by make test's screen_test) scaled by a whole number, and the 43 keys drawn from layout/stu32-v0.json in the
firmware's own 5x7 face (firmware/font5x7.txt). Pure Python (no PIL on lepton). A picture for a choice, not the build.

    mock.py FW FRAME.png OUT.png landscape|portrait
"""
import json, re, struct, sys, zlib

FW, FRAME, OUT, MODE = sys.argv[1:5]

# --- the firmware's font -----------------------------------------------------------------------------------------
GLYPH = {}
txt = open(f"{FW}/firmware/font5x7.txt", encoding="utf-8").read()
for m in re.finditer(r'^U\+([0-9A-F]+)[^\n]*\n((?:[.#]{5}\n){7})', txt, re.M):
    GLYPH[chr(int(m.group(1), 16))] = [row for row in m.group(2).split("\n") if row]

# --- a 1-bit PNG reader (non-interlaced, grayscale) --------------------------------------------------------------
def read_png1(path):
    b = open(path, "rb").read(); pos = 8; idat = b""; w = h = 0
    while pos < len(b):
        n, = struct.unpack(">I", b[pos:pos + 4]); t = b[pos + 4:pos + 8]; d = b[pos + 8:pos + 8 + n]; pos += 12 + n
        if t == b"IHDR": w, h, depth, ctype = struct.unpack(">IIBB", d[:10]); assert depth == 1 and ctype == 0
        elif t == b"IDAT": idat += d
    raw = zlib.decompress(idat); rb = (w + 7) // 8; out = []; prev = bytearray(rb); p = 0
    for y in range(h):
        f = raw[p]; line = bytearray(raw[p + 1:p + 1 + rb]); p += 1 + rb
        for i in range(rb):
            a = line[i - 1] if i else 0; c = prev[i - 1] if i else 0; up = prev[i]
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + up) & 255
            elif f == 3: line[i] = (line[i] + (a + up) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        out.append([(line[x >> 3] >> (7 - (x & 7))) & 1 for x in range(w)]); prev = line
    return w, h, out          # 1 = white (PNG gray), 0 = ink

# --- canvas ------------------------------------------------------------------------------------------------------
W, H = (1024, 600) if MODE == "landscape" else (600, 1024)
px = bytearray(bytes((28, 30, 34)) * (W * H))
def rect(x, y, w, h, c):
    for yy in range(max(0, y), min(H, y + h)):
        px[(yy * W + max(0, x)) * 3:(yy * W + min(W, x + w)) * 3] = bytes(c) * (min(W, x + w) - max(0, x))
def frame_box(x, y, w, h, c, t=1):
    rect(x, y, w, t, c); rect(x, y + h - t, w, t, c); rect(x, y, t, h, c); rect(x + w - t, y, t, h, c)
def text_w(s, k): return max(0, len(s) * 6 * k - k)
def text(x, y, s, k, c):
    for ch in s:
        g = GLYPH.get(ch, GLYPH.get("?"))
        if unicodedata_combining(ch): x -= 6 * k
        for r, row in enumerate(g):
            for col, v in enumerate(row):
                if v == "#": rect(x + col * k, y + r * k, k, k, c)
        x += 6 * k
def unicodedata_combining(ch): return 0x300 <= ord(ch) <= 0x36F

INK, LCD = (26, 26, 26), (214, 218, 210)
CAP = {"black": (40, 42, 46), "gold": (201, 162, 39), "blue": (47, 111, 181)}
GOLD, BLUE, WHITE, DIM = (222, 186, 70), (98, 160, 230), (236, 236, 236), (150, 150, 150)

def lcd(x, y, k):
    w, h, f = read_png1(FRAME)
    rect(x - 6, y - 6, w * k + 12, h * k + 12, (60, 62, 66)); rect(x, y, w * k, h * k, LCD)
    for yy in range(h):
        row = f[yy]
        for xx in range(w):
            if not row[xx]: rect(x + xx * k, y + yy * k, k, k, INK)
    return w * k, h * k

def key(x, y, w, h, k, band):
    """one key: its shift legends in the band above (gold left, blue right; a menu legend boxed), the cap below"""
    cap_h = h - band
    for leg, col, right, menu in ((k.get("gold"), GOLD, False, k.get("gold_menu")), (k.get("blue"), BLUE, True, k.get("blue_menu"))):
        if not leg: continue
        s = 2 if text_w(k.get("gold") or "", 2) + text_w(k.get("blue") or "", 2) + 10 <= w else 1
        tw = text_w(leg, s); tx = x + w - tw - 2 if right else x + 2; ty = y + (band - 7 * s) // 2 - 1
        text(tx, ty, leg, s, col)
        if menu: frame_box(tx - 2, ty - 2, tw + 4, 7 * s + 4, col)
    cy = y + band; capc = CAP.get(k.get("cap", "black"), CAP["black"])
    rect(x, cy, w, cap_h, capc); frame_box(x, cy, w, cap_h, (90, 92, 98))
    face = k.get("face") or ""
    s = 3 if text_w(face, 3) <= w - 12 and cap_h >= 30 else 2
    text(x + (w - text_w(face, s)) // 2, cy + (cap_h - 7 * s) // 2, face, s, WHITE if capc == CAP["black"] or capc == CAP["blue"] else INK)
    if k.get("letter"): text(x + w - 8, cy + cap_h - 10, k["letter"], 1, DIM)

def rows(x0, y0, wid, hgt, rs, band, gap=8):
    rh = (hgt - gap * (len(rs) - 1)) // len(rs)
    for i, r in enumerate(rs):
        units = sum(k.get("w", 1) for k in r["keys"]); cols = r["cols"]
        uw = (wid - gap * (cols - 1)) / cols; x = x0
        for k in r["keys"]:
            n = k.get("w", 1); kw = int(uw * n + gap * (n - 1)); key(int(x), y0 + i * (rh + gap), kw, rh, k, band)
            x += kw + gap

L = json.load(open(f"{FW}/layout/stu32-v0.json", encoding="utf-8"))["rows"]
soft, main = L[0], L[1:]
for i, k in enumerate(soft["keys"]): k.setdefault("face", ""); k["face"] = k["face"] or f"F{i+1}"
if MODE == "landscape":
    # the screen at 1x (400x240; 87 mm on this panel, wider than the device's 59 mm LS027) with the soft keys under
    # it on the left; the 37 keys on the right
    lw, lh = lcd(18, 20, 1)
    rows(12, 20 + lh + 18, 412, 64, [soft], 0)
    text(18, 60 + lh + 100, "landscape: the screen at 1x,", 2, DIM)
    text(18, 60 + lh + 124, "the keys at the right", 2, DIM)
    rows(448, 14, 564, 572, main, 24)
else:
    # portrait, as the calculator stands: the screen at 1x over the soft keys and the 37 keys
    lw, lh = lcd(100, 30, 1)
    rows(24, 30 + lh + 18, 552, 60, [soft], 0)
    rows(24, 30 + lh + 96, 552, 1024 - (30 + lh + 96) - 20, main, 26)

def write_png(path):
    raw = b"".join(b"\x00" + bytes(px[y * W * 3:(y + 1) * W * 3]) for y in range(H))
    def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
write_png(OUT)
print(OUT, W, H)
