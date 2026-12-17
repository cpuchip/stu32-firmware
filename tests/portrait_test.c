/* portrait_test: the 10.1" panel's portrait screen and touch map (portrait.h; T404).
 *
 *     build/portrait_test tests/frames/portrait.crc            checks; screens compared by CRC
 *     build/portrait_test --write tests/frames/portrait.crc    checks; the CRC list written
 *
 * Every screen is also written to build/portrait/NAME.png, turned upright (600 x 1024), for review by eye; the
 * checked-in reference is the CRC-32 of the panel's RGB565 framebuffer as the board would scan it out. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "keymap.h"
#include "portrait.h"
#include "screen.h"
#include "state.h"

static int bad, checks;

static void expect(int ok, const char *what)
{
    checks++;
    if (!ok && bad++ < 40) printf("portrait_test: %s\n", what);
}

/* ---- PNG (palette, 8 bits a pixel, stored deflate), as standin_test's ---- */

static void be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int chunk(FILE *o, const char *type, const uint8_t *d, size_t n)
{
    uint8_t *b = malloc(n + 4), len[4], crc[4];
    int ok;
    if (!b) return 0;
    memcpy(b, type, 4);
    if (n) memcpy(b + 4, d, n);
    be32(len, (uint32_t)n);
    be32(crc, ab_crc32(b, n + 4));
    ok = fwrite(len, 1, 4, o) == 4 && fwrite(b, 1, n + 4, o) == n + 4 && fwrite(crc, 1, 4, o) == 4;
    free(b);
    return ok;
}

static uint16_t fb[PT_PANEL_W * PT_PANEL_H];

/* the framebuffer turned upright: canvas pixel (px, py) is panel pixel pt_to_panel(px, py) */
static int write_png(const char *path, int flip)
{
    enum { ROW = 1 + PT_W, RAW = ROW * PT_H };
    static uint8_t raw[RAW], z[2 + RAW + (RAW / 65535 + 1) * 5 + 4];
    uint8_t hdr[13] = {0}, plte[SI_COLOURS * 3];
    for (int i = 0; i < SI_COLOURS; i++) {
        uint16_t c = SI_PALETTE[i];
        plte[i * 3] = (uint8_t)((c >> 11) * 255 / 31);
        plte[i * 3 + 1] = (uint8_t)((c >> 5 & 63) * 255 / 63);
        plte[i * 3 + 2] = (uint8_t)((c & 31) * 255 / 31);
    }
    for (int py = 0; py < PT_H; py++) {
        raw[py * ROW] = 0;
        for (int px = 0; px < PT_W; px++) {
            int x, y, k = 0;
            pt_to_panel(flip, px, py, &x, &y);
            uint16_t c = fb[y * PT_PANEL_W + x];
            while (k < SI_COLOURS - 1 && SI_PALETTE[k] != c) k++;
            raw[py * ROW + 1 + px] = (uint8_t)k;
        }
    }
    size_t n = 0;
    uint32_t a = 1, b2 = 0;
    z[n++] = 0x78;
    z[n++] = 0x01;
    for (size_t at = 0; at < RAW;) {
        size_t len = RAW - at > 65535 ? 65535 : RAW - at;
        z[n++] = at + len == RAW ? 1 : 0;
        z[n++] = (uint8_t)(len & 0xFF);
        z[n++] = (uint8_t)(len >> 8);
        z[n++] = (uint8_t)~(len & 0xFF);
        z[n++] = (uint8_t)~(len >> 8);
        memcpy(z + n, raw + at, len);
        n += len;
        at += len;
    }
    for (size_t i = 0; i < RAW; i++) {
        a = (a + raw[i]) % 65521;
        b2 = (b2 + a) % 65521;
    }
    be32(z + n, b2 << 16 | a);
    n += 4;
    be32(hdr, PT_W);
    be32(hdr + 4, PT_H);
    hdr[8] = 8;
    hdr[9] = 3;
    FILE *o = fopen(path, "wb");
    if (!o) return 0;
    int ok = fwrite("\x89PNG\r\n\x1a\n", 1, 8, o) == 8 && chunk(o, "IHDR", hdr, 13) &&
             chunk(o, "PLTE", plte, sizeof plte) && chunk(o, "IDAT", z, n) && chunk(o, "IEND", NULL, 0);
    return fclose(o) == 0 && ok;
}

static char crc_lines[4096];
static int screens;

static void shot(const char *name, const pt_view *v)
{
    char path[128], line[96];
    pt_compose(v, fb, 0, 0, PT_PANEL_W, PT_PANEL_H);
    uint32_t crc = ab_crc32((const uint8_t *)fb, sizeof fb);
    snprintf(path, sizeof path, "build/portrait/%s.png", name);
    expect(write_png(path, v->flip), "a PNG written");
    snprintf(line, sizeof line, "%s %08lX\n", name, (unsigned long)crc);
    strncat(crc_lines, line, sizeof crc_lines - strlen(crc_lines) - 1);
    screens++;
}

int main(int argc, char **argv)
{
    static uint8_t keys[PT_IMG_BYTES];
    static ls027_frame frame;
    static ab_calc c;
    int writing = argc == 3 && !strcmp(argv[1], "--write");
    const char *ref = argc >= 2 ? argv[argc - 1] : NULL;
    char m[160];
    si_init();

    /* the two quarter turns: onto the panel and back, every corner where it belongs */
    for (int flip = 0; flip < 2; flip++) {
        int ok = 1, inside = 1;
        for (int py = 0; py < PT_H; py += 7)
            for (int px = 0; px < PT_W; px += 5) {
                int x, y, qx, qy;
                pt_to_panel(flip, px, py, &x, &y);
                inside &= x >= 0 && x < PT_PANEL_W && y >= 0 && y < PT_PANEL_H;
                pt_from_panel(flip, x, y, &qx, &qy);
                ok &= qx == px && qy == py;
            }
        snprintf(m, sizeof m, "flip %d: every canvas point lands on the panel and comes back", flip);
        expect(ok && inside, m);
    }
    {
        int x, y;
        pt_to_panel(0, 0, 0, &x, &y);
        expect(x == 0 && y == 599, "flip 0: the canvas's top left is the panel's bottom left (its left edge up)");
        pt_to_panel(1, 0, 0, &x, &y);
        expect(x == 1023 && y == 0, "flip 1: the canvas's top left is the panel's top right (its right edge up)");
    }

    /* the touch map: every key is where it says, the keys tile their band, the frame isn't a key */
    {
        static uint8_t owner[PT_H][PT_W];
        int keys_seen = 0;
        memset(owner, 0xFF, sizeof owner);
        for (int k = 0; k < KB_KEYS; k++) {
            int x, y, w, h;
            bool is = pt_key_rect(k, &x, &y, &w, &h);
            snprintf(m, sizeof m, "key %d: a rect exactly when the layout has the key", k);
            expect(is == kb_exists(k / KB_COLS, k % KB_COLS), m);
            if (!is) continue;
            keys_seen++;
            expect(x >= PT_KEYS_X && x + w <= PT_KEYS_X + PT_KEYS_W && y >= PT_KEYS_Y && y + h <= PT_H, "a key inside its band");
            for (int yy = y; yy < y + h; yy++)
                for (int xx = x; xx < x + w; xx++) {
                    if (owner[yy][xx] != 0xFF) expect(0, "two keys overlap");
                    owner[yy][xx] = (uint8_t)k;
                }
            expect(pt_key_at(x + w / 2, y + h / 2) == k, "a key's centre maps to it");
            for (int flip = 0; flip < 2; flip++) {      /* and a touch there, in the panel's coordinates, finds it */
                int tx, ty, px, py;
                pt_to_panel(flip, x + w / 2, y + h / 2, &tx, &ty);
                pt_from_panel(flip, tx, ty, &px, &py);
                expect(pt_key_at(px, py) == k, "a touch at a key's centre on the panel finds it, both turns");
            }
        }
        expect(keys_seen == 43, "43 keys");
        int holes = 0, wrong = 0;
        for (int yy = PT_KEYS_Y; yy < PT_H; yy++)
            for (int xx = PT_KEYS_X; xx < PT_KEYS_X + PT_KEYS_W; xx++) {
                holes += owner[yy][xx] == 0xFF;
                wrong += pt_key_at(xx, yy) != (owner[yy][xx] == 0xFF ? -1 : owner[yy][xx]);
            }
        expect(holes == 0, "the keys tile their band");
        expect(wrong == 0, "pt_key_at agrees with the rects at every pixel");
        expect(pt_key_at(300, 100) == -1 && pt_key_at(5, 500) == -1 && pt_key_at(300, 280) == -1, "the frame, the margin: no key");
        expect(pt_on_frame(100, 24) && pt_on_frame(499, 263) && !pt_on_frame(99, 24) && !pt_on_frame(100, 264),
               "the frame's area: x 100..499, y 24..263");
        for (int flip = 0; flip < 2; flip++) {
            int x, y, w, h;
            pt_frame_on_panel(flip, &x, &y, &w, &h);
            expect(w == 240 && h == 400 && x >= 0 && y >= 0 && x + w <= PT_PANEL_W && y + h <= PT_PANEL_H,
                   "the frame on the panel: 240 x 400, inside");
        }
    }

    /* the frame's pixels land where the canvas says, in both turns; the keys' pixels are the image's */
    for (int flip = 0; flip < 2; flip++) {
        si_keys_state ks = {0, false, -1, false};
        screen_missed = 0;
        pt_draw_keys(keys, flip, &ks);
        expect(screen_missed == 0, "every legend drawn from the face");
        memset(&frame, 0, sizeof frame);
        frame.px[0][0] = 0x01;                          /* frame pixel (0, 0) dark */
        frame.px[239][49] = 0x80;                       /* frame pixel (399, 239) dark */
        pt_view v = {&frame, keys, flip};
        pt_compose(&v, fb, 0, 0, PT_PANEL_W, PT_PANEL_H);
        int x, y;
        pt_to_panel(flip, PT_FRAME_X, PT_FRAME_Y, &x, &y);
        expect(fb[y * PT_PANEL_W + x] == SI_PALETTE[SI_LCD_DARK], "frame pixel (0,0) at the canvas's (100,24)");
        pt_to_panel(flip, PT_FRAME_X + 1, PT_FRAME_Y, &x, &y);
        expect(fb[y * PT_PANEL_W + x] == SI_PALETTE[SI_LCD_LIGHT], "frame pixel (1,0) light");
        pt_to_panel(flip, PT_FRAME_X + 399, PT_FRAME_Y + 239, &x, &y);
        expect(fb[y * PT_PANEL_W + x] == SI_PALETTE[SI_LCD_DARK], "frame pixel (399,239) at the canvas's (499,263)");
        int kx, ky, kw, kh;
        pt_key_rect(3 * KB_COLS + 0, &kx, &ky, &kw, &kh);   /* ENTER: its body's colour inside its edge */
        pt_to_panel(flip, kx + 4, ky + kh - 6, &x, &y);
        expect(fb[y * PT_PANEL_W + x] == SI_PALETTE[SI_KEY], "a key's body is the key colour on the panel");
        pt_to_panel(flip, 2, 2, &x, &y);
        expect(fb[y * PT_PANEL_W + x] == SI_PALETTE[SI_BG], "the margin is background");
    }

    /* a part composed equals the whole composed, inside the part, and nothing outside it is touched (the panel
       composes the frame's rectangle, and rectangles that cut it) */
    {
        static uint16_t whole[PT_PANEL_W * PT_PANEL_H];
        static const int rects[][4] = {{0, 0, 1, 1}, {311, 5, 400, 77}, {400, 100, 300, 450}, {1000, 590, 50, 50},
                                       {0, 0, PT_PANEL_W, PT_PANEL_H}};
        for (int flip = 0; flip < 2; flip++) {
            si_keys_state ks = {1, false, -1, false};
            pt_draw_keys(keys, flip, &ks);
            for (int i = 0; i < 240 * 50; i++) ((uint8_t *)frame.px)[i] = (uint8_t)(i * 37 + i / 50);
            pt_view v = {&frame, keys, flip};
            pt_compose(&v, whole, 0, 0, PT_PANEL_W, PT_PANEL_H);
            int fr[4];
            pt_frame_on_panel(flip, &fr[0], &fr[1], &fr[2], &fr[3]);
            for (int r = 0; r < 6; r++) {
                const int *q = r < 5 ? rects[r] : fr;
                int bad_in = 0, bad_out = 0;
                for (int i = 0; i < PT_PANEL_W * PT_PANEL_H; i++) fb[i] = 0x1234;
                pt_compose(&v, fb, q[0], q[1], q[2], q[3]);
                for (int y = 0; y < PT_PANEL_H; y++)
                    for (int x = 0; x < PT_PANEL_W; x++) {
                        int in = x >= q[0] && x < q[0] + q[2] && y >= q[1] && y < q[1] + q[3];
                        uint16_t got = fb[y * PT_PANEL_W + x];
                        if (in) bad_in += got != whole[y * PT_PANEL_W + x];
                        else bad_out += got != 0x1234;
                    }
                snprintf(m, sizeof m, "flip %d, rect %d: a part equals the whole inside it (%d off), touches nothing else (%d)",
                         flip, r, bad_in, bad_out);
                expect(!bad_in && !bad_out, m);
            }
        }
    }

    /* the screens, for review by eye */
    {
        static app_state a;
        screen_ui ui;
        si_keys_state ks = {0, false, -1, false};
        ab_init(&c);
        app_init(&a, &c, 0);
        app_key(&a, 6 * KB_COLS + 1, 10);               /* 1 */
        app_key(&a, 3 * KB_COLS + 0, 20);               /* ENTER */
        app_key(&a, 6 * KB_COLS + 2, 30);               /* 2 */
        app_ui(&a, &ui);
        screen_render(&c, &ui, &frame);
        pt_draw_keys(keys, 0, &ks);
        pt_view v = {&frame, keys, 0};
        shot("01-keys", &v);
        ks.shift = 1;
        pt_draw_keys(keys, 0, &ks);
        shot("02-gold-held", &v);
        app_key(&a, 2 * KB_COLS + 0, 40);               /* STO: a prompt */
        app_ui(&a, &ui);
        screen_render(&c, &ui, &frame);
        ks = (si_keys_state){0, true, 12, false};
        pt_draw_keys(keys, 0, &ks);
        shot("03-letter-layer", &v);
        ks = (si_keys_state){0, false, -1, true};
        pt_draw_keys(keys, 1, &ks);
        v.flip = 1;
        shot("04-hex-flip1", &v);
    }

    if (writing) {
        FILE *o = fopen(ref, "w");
        expect(o && fputs(crc_lines, o) >= 0 && fclose(o) == 0, "the CRC list written");
    } else if (ref) {
        static char want[4096];
        FILE *i = fopen(ref, "r");
        size_t n = i ? fread(want, 1, sizeof want - 1, i) : 0;
        if (i) fclose(i);
        want[n] = 0;
        expect(!strcmp(want, crc_lines), "the screens' CRCs equal the reference (build/portrait/*.png to look at)");
    }
    printf("portrait_test: %d/%d checks, %d screens\n", checks - bad, checks, screens);
    return bad ? 1 : 0;
}
