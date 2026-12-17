/* standin: the 4.3" board's screen and touch map (see standin.h). */
#include "standin.h"

#include <string.h>

#include "calc.h"
#include "keymap.h"
#include "screen.h"

#ifdef ESP_PLATFORM
#include "esp_attr.h"
#define SI_FAST IRAM_ATTR                       /* si_line runs in the RGB driver's interrupt */
#else
#define SI_FAST
#endif

const uint16_t SI_PALETTE[SI_COLOURS] = {
    [SI_BG] = 0x2104,                           /* #202020 */
    [SI_KEY] = 0x4208,                          /* #404040 */
    [SI_KEY_DOWN] = 0x8410,                     /* #808080 */
    [SI_FACE] = 0xFFFF,
    [SI_GOLD] = 0xFD20,                         /* #FFA500 */
    [SI_BLUE] = 0x4D9F,                         /* #48B4F8 */
    [SI_LETTER] = 0xBDF7,                       /* #B8BCB8 */
    [SI_EDGE] = 0x6B4D,                         /* #686868 */
    [SI_LCD_DARK] = 0x1943,                     /* the memory LCD's dark and light pixels */
    [SI_LCD_LIGHT] = 0xCE78,
    [SI_DIM] = 0x52AA,                          /* #555555: not available in the shift held */
};

/* ---- where the keys are: each row's keys share 400 px by width units ---- */

static int units(int row)
{
    return row <= 3 ? 6 : 5;                    /* rows 0-2 six keys; row 3 ENTER (two) and four; 4-7 five */
}

static int unit_start(int row, int col)
{
    return row == 3 && col > 0 ? col + 1 : col; /* ENTER takes row 3's first two units */
}

static int unit_width(int row, int col)
{
    return row == 3 && col == 0 ? 2 : 1;
}

bool si_key_units(int key, int *row, int *a, int *b, int *u)
{
    if (key < 0 || key >= KB_KEYS) return false;
    int col = key % KB_COLS;
    *row = key / KB_COLS;
    if (!kb_exists(*row, col)) return false;
    *u = units(*row), *a = unit_start(*row, col), *b = *a + unit_width(*row, col);
    return true;
}

bool si_key_rect(int key, int *x, int *y, int *w, int *h)
{
    int row, a, b, u;
    if (!si_key_units(key, &row, &a, &b, &u)) return false;
    *x = SI_KEYS_X + (SI_W - SI_KEYS_X) * a / u;
    *w = SI_KEYS_X + (SI_W - SI_KEYS_X) * b / u - *x;
    *y = row * SI_ROW_H;
    *h = SI_ROW_H;
    return true;
}

int si_key_at(int x, int y)
{
    if (x < SI_KEYS_X || x >= SI_W || y < 0 || y >= SI_H) return -1;
    int row = y / SI_ROW_H;
    for (int col = 0; col < KB_COLS; col++) {
        int kx, ky, kw, kh;
        if (si_key_rect(row * KB_COLS + col, &kx, &ky, &kw, &kh) && x >= kx && x < kx + kw) return row * KB_COLS + col;
    }
    return -1;
}

bool si_on_frame(int x, int y)
{
    return x >= 0 && x < SI_KEYS_X && y >= SI_FRAME_Y && y < SI_FRAME_Y + LS027_H;
}

/* ---- drawing on a canvas (T404: the stand-in's 4-bit image, or the panel's) ---- */

static void fill(const si_canvas *c, int x, int y, int w, int h, int colour)
{
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++) c->put(c->ctx, i, j, colour);
}

static int text_width(const char *s, int scale)
{
    uint32_t cells[32];
    int n = screen_decode(s, cells, 32);
    return n ? n * 6 * scale - scale : 0;
}

/* text with its glyphs' top row at y (a mark's row is the one above) */
static void text(const si_canvas *c, int x, int y, int scale, const char *s, int colour)
{
    uint32_t cells[32];
    int n = screen_decode(s, cells, 32);
    for (int i = 0; i < n; i++) {
        uint8_t rows[8];
        screen_cell_bitmap(cells[i], rows);
        for (int r = 0; r < 8; r++)
            for (int col = 0; col < 5; col++)
                if (rows[r] >> (4 - col) & 1) fill(c, x + i * 6 * scale + col * scale, y + (r - 1) * scale, scale, scale, colour);
    }
}

static const char *role_text(const km_letter *l)
{
    static const char *const A[4] = {"+", "-", "\xc3\x97", "\xc3\xb7"};
    switch (l->kind) {
    case KL_IND_I: return "(I)";
    case KL_IND_J: return "(J)";
    case KL_ESC: return "ESC";
    case KL_ARITH: return A[l->value == AB_ADD ? 0 : l->value == AB_SUB ? 1 : l->value == AB_MUL ? 2 : 3];
    default: return "";
    }
}

void si_draw_keys_on(const si_canvas *c, const si_keys_state *s)
{
    c->clear(c->ctx);
    for (int k = 0; k < KB_KEYS; k++) {
        int x, y, w, h;
        if (!c->rect(k, &x, &y, &w, &h)) continue;
        const km_action *face = km_lookup(k, KM_FACE);
        bool shift_key = face->kind == KM_SHIFT, held = shift_key && s->shift == face->arg;
        int body = k == s->down ? SI_KEY_DOWN : SI_KEY;
        int shift_colour = shift_key && face->arg == 1 ? SI_GOLD : SI_BLUE;
        fill(c, x + 2, y + 2, w - 4, h - 4, held ? shift_colour : body);
        fill(c, x + 2, y + 2, w - 4, 1, SI_EDGE);
        fill(c, x + 2, y + h - 3, w - 4, 1, SI_EDGE);
        fill(c, x + 2, y + 2, 1, h - 4, SI_EDGE);
        fill(c, x + w - 3, y + 2, 1, h - 4, SI_EDGE);
        int fs = c->face_scale;
        if (s->letters) {                       /* the letter layer: each key's letter or role, large */
            const km_letter *l = km_letter_of(k);
            if (l->kind == KL_LETTER) {
                char t[2] = {(char)('A' + l->value), 0};
                text(c, x + (w - text_width(t, c->big_scale)) / 2, y + (h - 7 * c->big_scale) / 2, c->big_scale, t, SI_LETTER);
            } else if (l->kind != KL_NONE) {
                const char *t = role_text(l);
                text(c, x + (w - text_width(t, fs)) / 2, y + (h - 7 * fs) / 2, fs, t, SI_FACE);
            }
            continue;
        }
        if (shift_key) {                        /* a band of its colour, and its name (#3865) */
            const char *name = face->arg == 1 ? "GOLD" : "BLUE";
            if (!held) fill(c, x + 3, y + 3, w - 6, c->band_h, shift_colour);
            text(c, x + (w - text_width(name, fs)) / 2, y + c->face_y, fs, name, held ? SI_BG : SI_FACE);
            continue;
        }
        const km_action *g = km_lookup(k, KM_GOLD), *b = km_lookup(k, KM_BLUE);
        /* a shift held lights its own legends and dims the rest; a key with no legend in that shift
           keeps its face lit, since the face is what it does there (keymap.h, #3827) */
        const km_action *held_legend = s->shift == 1 ? g : s->shift == 2 ? b : NULL;
        bool face_lit = !held_legend || !held_legend->legend[0];
        int ls = c->legend_scale;
        if (c->fit && text_width(g->legend, ls) + text_width(b->legend, ls) + 6 * ls > w - 10) ls = 1;
        if (g->legend[0]) text(c, x + 5, y + c->legend_y, ls, g->legend, s->shift == 2 ? SI_DIM : SI_GOLD);
        if (b->legend[0])
            text(c, x + w - 5 - text_width(b->legend, ls), y + c->legend_y, ls, b->legend, s->shift == 1 ? SI_DIM : SI_BLUE);
        const char *fl = face->legend;
        char hexd[2] = {0, 0};
        if (s->hex && k >= 6 && k <= 11 && km_letter_of(k)->kind == KL_LETTER) {   /* HEX: A-F (UG p.11-1) */
            hexd[0] = (char)('A' + km_letter_of(k)->value);
            fl = hexd;
        }
        if (c->fit && fs > 1 && text_width(fl, fs) > w - 12) fs--;
        if (fl[0])
            text(c, x + (w - text_width(fl, fs)) / 2, y + c->face_y, fs, fl, face_lit ? SI_FACE : SI_DIM);
        const km_letter *l = km_letter_of(k);
        if (l->kind == KL_LETTER) {             /* the faceplate letter (decision 25), lower right */
            char t[2] = {(char)('A' + l->value), 0};
            int m = c->mark_scale;
            text(c, x + w - 5 - 5 * m, y + h - 5 - 7 * m, m, t, s->shift ? SI_DIM : SI_LETTER);
        }
    }
}

/* the stand-in's canvas: its 4-bit keyboard image (x in screen coordinates) */
static void si_put(void *ctx, int x, int y, int colour)
{
    uint8_t *img = ctx;
    x -= SI_KEYS_X;
    if (x < 0 || x >= SI_IMG_W || y < 0 || y >= SI_H) return;
    uint8_t *b = &img[y * (SI_IMG_W / 2) + x / 2];
    *b = x % 2 ? (uint8_t)((*b & 0xF0) | colour) : (uint8_t)((*b & 0x0F) | colour << 4);
}

static void si_clear(void *ctx)
{
    memset(ctx, SI_BG << 4 | SI_BG, SI_IMG_BYTES);
}

void si_draw_keys(uint8_t *img, const si_keys_state *s)
{
    si_canvas c = {si_clear, si_put, img, si_key_rect, 6, 1, 24, 2, 4, 1, 6, false};
    si_draw_keys_on(&c, s);
}

/* ---- composing a line: tables only ---- */

static uint16_t lut1[256][8];                   /* a frame byte at x1: 8 pixels, bit 0 the leftmost */
static uint16_t lut2[256][16];                  /* at x2 */
static uint16_t lutk[256][2];                   /* a keyboard image byte: its two pixels */

void si_init(void)
{
    for (int b = 0; b < 256; b++) {
        for (int i = 0; i < 8; i++) {
            uint16_t c = SI_PALETTE[b >> i & 1 ? SI_LCD_DARK : SI_LCD_LIGHT];
            lut1[b][i] = c;
            lut2[b][2 * i] = lut2[b][2 * i + 1] = c;
        }
        lutk[b][0] = SI_PALETTE[(b >> 4) < SI_COLOURS ? b >> 4 : SI_BG];
        lutk[b][1] = SI_PALETTE[(b & 15) < SI_COLOURS ? b & 15 : SI_BG];
    }
}

void SI_FAST si_line(const si_view *v, int y, uint16_t *out)
{
    if (v->x2) {
        const uint8_t *row = v->frame->px[y / 2];
        for (int i = 0; i < LS027_ROW_BYTES; i++) memcpy(out + i * 16, lut2[row[i]], 32);
        return;
    }
    if (y >= SI_FRAME_Y && y < SI_FRAME_Y + LS027_H) {
        const uint8_t *row = v->frame->px[y - SI_FRAME_Y];
        for (int i = 0; i < LS027_ROW_BYTES; i++) memcpy(out + i * 8, lut1[row[i]], 16);
    } else {
        for (int x = 0; x < SI_KEYS_X; x++) out[x] = SI_PALETTE[SI_BG];
    }
    const uint8_t *k = v->keys + y * (SI_IMG_W / 2);
    for (int i = 0; i < SI_IMG_W / 2; i++) {
        out[SI_KEYS_X + 2 * i] = lutk[k[i]][0];
        out[SI_KEYS_X + 2 * i + 1] = lutk[k[i]][1];
    }
}
