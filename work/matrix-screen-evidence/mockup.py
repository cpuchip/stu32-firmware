# MOCKUPS, not the firmware: the matrix screen's proposed looks (work/matrix-screen.md, asks A1 to A4 and §10), drawn in
# Python with the firmware's own face (firmware/font5x7.txt) on a real frame's status band (tests/frames/42-xe-short.png)
# and soft-key boxes (tests/frames/67-norm-menu.png). The layout follows the blueprint's rules (fit-x.py, fit-pages.py):
# a fraction 17s tall, rows 3s apart, brackets 2s past each end, cells 6s wide, X's bottom at row 200 (PG_XBOT), levels
# 20 px apart above it. tbook's real matrix node doesn't exist yet; the build's frames replace these.
# usage: python3 mockup.py FIRMWARE_ROOT OUT_DIR
import sys, os, zlib, struct
ROOT, OUT = sys.argv[1], sys.argv[2]

def read_png(path):
    d = open(path, 'rb').read(); i = 8; idat = b''; W = H = 0
    while i < len(d):
        n = struct.unpack('>I', d[i:i+4])[0]; t = d[i+4:i+8]; c = d[i+8:i+8+n]; i += 12 + n
        if t == b'IHDR': W, H = struct.unpack('>II', c[:8])
        elif t == b'IDAT': idat += c
    raw = zlib.decompress(idat); st = (W + 7) // 8
    return [[0 if (raw[y*(st+1)+1+x//8] >> (7-x%8)) & 1 else 1 for x in range(W)] for y in range(H)]

def write_png(path, px):
    H, W = len(px), len(px[0]); st = (W + 7) // 8; raw = b''
    for y in range(H):
        b = bytearray(st)
        for x in range(W):
            if not px[y][x]: b[x//8] |= 1 << (7 - x % 8)
        raw += b'\0' + bytes(b)
    ch = lambda t, c: struct.pack('>I', len(c)) + t + c + struct.pack('>I', zlib.crc32(t + c))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', W, H, 1, 0, 0, 0, 0)) +
                           ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))

FONT = {}
lines = open(os.path.join(ROOT, 'firmware/font5x7.txt'), encoding='utf-8').read().split('\n')
for i, l in enumerate(lines):
    if l.startswith('U+'):
        FONT[chr(int(l[2:6], 16))] = lines[i+1:i+8]

class Screen:
    def __init__(self):
        base = read_png(os.path.join(ROOT, 'tests/frames/42-xe-short.png'))
        self.px = [[0]*400 for _ in range(240)]
        for y in range(22):
            self.px[y] = base[y][:]
        self.menu = read_png(os.path.join(ROOT, 'tests/frames/67-norm-menu.png'))
    def dot(self, x, y, s):
        for yy in range(y, y+s):
            for xx in range(x, x+s):
                if 0 <= xx < 400 and 0 <= yy < 240: self.px[yy][xx] = 1
    def hline(self, x0, x1, y, t=1):
        for yy in range(y, y+t):
            for x in range(x0, x1): self.px[yy][x] = 1
    def vline(self, x, y0, y1, t=1):
        for y in range(y0, y1):
            for xx in range(x, x+t): self.px[y][xx] = 1
    def stroke(self, x0, y0, x1, y1, s):   # tbook.c's stroke(): s x s dots along the line, rounded the same way
        dx, dy = x1 - x0, y1 - y0; n = max(abs(dx), abs(dy))
        rnd = lambda a: -((-a) // n) if a < 0 else a // n   # C's truncating division
        for i in range(n + 1):
            x = x0 + rnd(dx*i + (n//2 if dx >= 0 else -(n//2))) if n else x0
            y = y0 + rnd(dy*i + (n//2 if dy >= 0 else -(n//2))) if n else y0
            self.dot(x, y, s)
    def invert(self, x0, y0, x1, y1):
        for y in range(y0, y1):
            for x in range(x0, x1): self.px[y][x] ^= 1
    def text(self, x, y, s, t):
        for ch in t:
            g = FONT.get(ch, FONT['?'])
            for r, row in enumerate(g):
                for c, v in enumerate(row):
                    if v == '#': self.dot(x + c*s, y + r*s, s)
            x += 6 * s
        return x
    def text_r(self, xr, y, s, t): self.text(xr - len(t)*6*s + s, y, s, t)
    def soft(self, labels, sub_last=True):
        for k, lab in enumerate(labels):
            x0, x1 = 2 + 66*k, 66 + 66*k
            if lab is None: continue
            if k == 5 and sub_last:
                for y in range(206, 236):
                    self.px[y][x0:x1] = self.menu[y][x0:x1]
                continue
            self.hline(x0, x1, 206); self.hline(x0, x1, 235); self.vline(x0, 206, 236); self.vline(x1-1, 206, 236)
            w = len(lab) * 12 - 2
            self.text(x0 + (x1 - x0 - w) // 2, 214, 2, lab)
    def level(self, bottom, letter, value):
        self.text(2, bottom - 14, 2, letter)
        if value: self.text_r(398, bottom - 14, 2, value)

# an entry: an int text, or (num, den) stacked, num possibly with a root: ('3-√33', '4')
def ent_w(e, s): return (max(len(e[0]), len(e[1])) if isinstance(e, tuple) else len(e)) * 6 * s
def ent_h(e, s): return (17 + (2 if '√' in str(e) else 0)) * s if isinstance(e, tuple) else 7 * s
def draw_num(sc, x, y, s, t, w):   # t centred in w; a root drawn as tbook.c:643-650 draws SQRT, in the √'s own cell
    x0 = x + (w - len(t)*6*s) // 2
    sc.text(x0, y, s, t.replace('√', ' '))
    if '√' in t:   # the tick, down, up to the bar, and the bar over what follows (one stroke, as on the device)
        rx = x0 + t.index('√')*6*s; top = y - 2*s; h = 9*s; end = x0 + len(t)*6*s
        sc.stroke(rx, top + h - 4*s, rx + s, top + h - 4*s, s)
        sc.stroke(rx + s, top + h - 4*s, rx + 2*s, top + h - s, s)
        sc.stroke(rx + 2*s, top + h - s, rx + 4*s, top, s)
        sc.hline(rx + 4*s, end, top, s)
def draw_ent(sc, x, y, s, e, w, h):   # in a cell w x h, centred on its row's axis
    if isinstance(e, tuple):
        top = y + (h - ent_h(e, s)) // 2 + (2*s if '√' in str(e) else 0)
        draw_num(sc, x, top, s, e[0], w); sc.hline(x, x + w - s, top + 8*s, s); draw_num(sc, x, top + 10*s, s, e[1], w)
    else:
        draw_num(sc, x, y + (h - 7*s) // 2, s, e, w)
def grid_size(rows, s):
    nc = len(rows[0]); cw = [max(ent_w(r[j], s) for r in rows) for j in range(nc)]
    rh = [max(ent_h(e, s) for e in r) for r in rows]
    return cw, rh, sum(cw) + 12*s*(nc-1) + 8*s, sum(rh) + 3*s*(len(rows)-1) + 4*s
def draw_grid(sc, x, top, s, rows, cursor=None):
    cw, rh, W, H = grid_size(rows, s)
    for xb, d in ((x, 1), (x + W - s, -1)):     # brackets, 2s serifs
        sc.vline(xb, top, top + H, s); sc.hline(min(xb, xb + d*3*s), max(xb, xb + d*3*s) + s, top, s)
        sc.hline(min(xb, xb + d*3*s), max(xb, xb + d*3*s) + s, top + H - s, s)
    y = top + 2*s
    for i, r in enumerate(rows):
        cx = x + 4*s
        for j, e in enumerate(r):
            draw_ent(sc, cx, y, s, e, cw[j], rh[i])
            if cursor == (i, j): sc.invert(cx - 2*s, y - s, cx + cw[j] + 2*s, y + rh[i] + s)
            cx += cw[j] + 12*s
        y += rh[i] + 3*s
    return W, H
def x_matrix(sc, rows, s, pre=None, ys=('', '', '')):
    cw, rh, W, H = grid_size(rows, s)
    pw = (len(pre[1]) * 6 * s + 2*s) if pre else 0
    top = 200 - H
    x = 398 - W - pw
    if pre:
        draw_ent(sc, x, top, s, pre, pw - 2*s, H)
    draw_grid(sc, x + pw, top, s, rows)
    sc.text(2, 200 - 14, 2, 'X')
    b = top - 6
    for letter, v in zip('YZT', ys):
        sc.level(b, letter, v); b -= 20

os.makedirs(OUT, exist_ok=True)
MAT = ['NEW', 'EDIT', 'DET', 'TRN', 'INV', '▸']

# 0. today, for contrast: X is the text at scale 4 (probe-draw-run.txt: %XDRAW=4:'[[1,2],[3,4]]'), no matrix bar
sc = Screen(); sc.text(2, 200 - 14, 2, 'X'); sc.text_r(398, 200 - 28, 4, "'[[1,2],[3,4]]'")   # quoted, as frame 45 draws X's text
b = 200 - 28 - 6
for letter, v in zip('YZT', ('5.0000', '', '')): sc.level(b, letter, v); b -= 20
write_png(os.path.join(OUT, 'mock-0-today.png'), sc.px)

# 1. A1 + A3 + A5: a 2×2 on X at scale 3, MATRIX's first page as X's bar
sc = Screen(); x_matrix(sc, [['1', '2'], ['3', '4']], 3, ys=('5.0000', '', '')); sc.soft(MAT)
write_png(os.path.join(OUT, 'mock-1-x-2x2-bar.png'), sc.px)

# 2. A3 + A4: INVERSE's answer [[-4,2],[3,-1]]÷2 with ½ in front; Y holds a matrix, shown on one line
sc = Screen(); x_matrix(sc, [['−4', '2'], ['3', '−1']], 3, pre=('1', '2'), ys=('[2×2] [1,2]…', '', '')); sc.soft(MAT)
write_png(os.path.join(OUT, 'mock-2-x-inverse-y-matrix.png'), sc.px)

# 3. A3: a 3×3 of fractions ([[1,2,3],[4,5,6],[7,8,10]]÷7) is 3 rows of 17s: past 92 px at 2, so at scale 1 on X
sc = Screen(); x_matrix(sc, [[('1', '7'), ('2', '7'), ('3', '7')], [('4', '7'), ('5', '7'), ('6', '7')],
                             ['1', ('8', '7'), ('10', '7')]], 1, ys=('3.0000', '', '')); sc.soft(MAT)
write_png(os.path.join(OUT, 'mock-3-x-3x3-fractions-scale1.png'), sc.px)

# 4. A2: the editor, 2×3, the cursor on row 2 column 2, the cell being typed shown whole under the grid
sc = Screen()
sc.text(2, 28, 2, 'MATRIX 2×3')
draw_grid(sc, 40, 56, 2, [['1', '−2', '0.5'], ['4', '3÷4', '0']], cursor=(1, 1))
sc.text(2, 160, 2, 'R2C2'); sc.text_r(398, 150, 3, '3÷4_')
sc.soft(['◀', '▶', '▲', '▼', 'DONE', '▸'])
write_png(os.path.join(OUT, 'mock-4-editor.png'), sc.px)

# 5. §10: an eigenvector page (casim's CAS 056 prototype's own page for [[1,2,0,0],[3,4,0,0],[0,0,1,2],[0,0,3,4]]):
#    X=(5-SQRT(33))÷2 (MULT 2), 2 VECTORS: [[1],[(3-SQRT(33))÷4],[0],[0]], [[0],[0],[1],[(3-SQRT(33))÷4]]
sc = Screen()
lam = ('5−√33', '2')
sc.text(16, 30, 2, 'λ=')
draw_ent(sc, 40, 26, 2, lam, ent_w(lam, 2), ent_h(lam, 2))
sc.text_r(398, 30, 2, '1/2')
sc.text(16, 70, 2, '(MULT 2)  2 VECTORS')
v = ('3−√33', '4')
x = 16
for col in ([['1'], [v], ['0'], ['0']], [['0'], ['0'], ['1'], [v]]):
    W, H = draw_grid(sc, x, 94, 2 if grid_size(col, 2)[3] <= 204 - 94 else 1, col)   # fit-pages.py's rule
    x += W + 24
sc.soft(['▲', '▼', '◀', '▶', None, None], sub_last=False)
write_png(os.path.join(OUT, 'mock-5-eigenvector-page.png'), sc.px)
print('wrote 6 mockups to', OUT)
