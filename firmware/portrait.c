/* portrait: the 10.1" panel's calculator, portrait (see portrait.h). */
#include "portrait.h"

#include <string.h>

#include "keymap.h"

bool pt_key_rect(int key, int *x, int *y, int *w, int *h)
{
    int row, a, b, u;
    if (!si_key_units(key, &row, &a, &b, &u)) return false;
    *x = PT_KEYS_X + PT_KEYS_W * a / u;
    *w = PT_KEYS_X + PT_KEYS_W * b / u - *x;
    *y = PT_KEYS_Y + row * PT_ROW_H;
    *h = PT_ROW_H;
    return true;
}

int pt_key_at(int x, int y)
{
    if (x < PT_KEYS_X || x >= PT_KEYS_X + PT_KEYS_W || y < PT_KEYS_Y || y >= PT_KEYS_Y + KB_ROWS * PT_ROW_H) return -1;
    int row = (y - PT_KEYS_Y) / PT_ROW_H;
    for (int col = 0; col < KB_COLS; col++) {
        int kx, ky, kw, kh;
        if (pt_key_rect(row * KB_COLS + col, &kx, &ky, &kw, &kh) && x >= kx && x < kx + kw) return row * KB_COLS + col;
    }
    return -1;
}

bool pt_on_frame(int x, int y)
{
    return x >= PT_FRAME_X && x < PT_FRAME_X + LS027_W && y >= PT_FRAME_Y && y < PT_FRAME_Y + LS027_H;
}

void pt_to_panel(int flip, int px, int py, int *x, int *y)
{
    if (flip) *x = PT_PANEL_W - 1 - py, *y = px;
    else *x = py, *y = PT_PANEL_H - 1 - px;
}

void pt_from_panel(int flip, int x, int y, int *px, int *py)
{
    if (flip) *px = y, *py = PT_PANEL_W - 1 - x;
    else *px = PT_PANEL_H - 1 - y, *py = x;
}

void pt_frame_on_panel(int flip, int *x, int *y, int *w, int *h)
{
    int x0, y0, x1, y1;
    pt_to_panel(flip, PT_FRAME_X, PT_FRAME_Y, &x0, &y0);
    pt_to_panel(flip, PT_FRAME_X + LS027_W - 1, PT_FRAME_Y + LS027_H - 1, &x1, &y1);
    *x = x0 < x1 ? x0 : x1;
    *y = y0 < y1 ? y0 : y1;
    *w = (x0 < x1 ? x1 - x0 : x0 - x1) + 1;
    *h = (y0 < y1 ? y1 - y0 : y0 - y1) + 1;
}

/* ---- the keys, on the stand-in's drawing, into the panel-oriented image ---- */

typedef struct {
    uint8_t *img;
    int flip;
} pt_ctx;

static void pt_put(void *ctx, int px, int py, int colour)
{
    const pt_ctx *c = ctx;
    if (px < 0 || px >= PT_W || py < 0 || py >= PT_H) return;
    int x, y;
    pt_to_panel(c->flip, px, py, &x, &y);
    uint8_t *b = &c->img[y * (PT_PANEL_W / 2) + x / 2];
    *b = x % 2 ? (uint8_t)((*b & 0xF0) | colour) : (uint8_t)((*b & 0x0F) | colour << 4);
}

static void pt_clear(void *ctx)
{
    memset(((pt_ctx *)ctx)->img, SI_BG << 4 | SI_BG, PT_IMG_BYTES);
}

void pt_draw_keys(uint8_t *img, int flip, const si_keys_state *s)
{
    pt_ctx ctx = {img, flip};
    si_canvas c = {pt_clear, pt_put, &ctx, pt_key_rect, 8, 2, 40, 3, 6, 1, 8, true};
    si_draw_keys_on(&c, s);
}

/* ---- the framebuffer ---- */

void pt_compose(const pt_view *v, uint16_t *fb, int x, int y, int w, int h)
{
    int fx0, fy0, fw, fh;
    pt_frame_on_panel(v->flip, &fx0, &fy0, &fw, &fh);
    uint16_t dark = SI_PALETTE[SI_LCD_DARK], light = SI_PALETTE[SI_LCD_LIGHT];
    int x1 = x + w < PT_PANEL_W ? x + w : PT_PANEL_W, y1 = y + h < PT_PANEL_H ? y + h : PT_PANEL_H;
    for (int j = y; j < y1; j++) {
        uint16_t *out = fb + (size_t)j * PT_PANEL_W;
        const uint8_t *k = v->keys + (size_t)j * (PT_PANEL_W / 2);
        /* the frame's columns in this row: a panel row is one canvas column, so the frame's bit is fixed and its
           row walks with i (pt_from_panel unrolled: flip 0 py = i, flip 1 py = PANEL_W-1-i) */
        int f0 = x1, f1 = x1;
        if (j >= fy0 && j < fy0 + fh) {
            f0 = fx0 > x ? fx0 : x;
            f1 = fx0 + fw < x1 ? fx0 + fw : x1;
            if (f1 < f0) f0 = f1 = x1;
        }
        for (int i = x; i < x1; i++) {
            if (i == f0) {
                int px, py;
                pt_from_panel(v->flip, f0, j, &px, &py);
                int cx = px - PT_FRAME_X, cy = py - PT_FRAME_Y, step = v->flip ? -1 : 1;
                int byte = cx >> 3, bit = cx & 7;
                for (; i < f1; i++, cy += step) out[i] = v->frame->px[cy][byte] >> bit & 1 ? dark : light;
                if (i >= x1) break;
            }
            uint8_t b = k[i / 2];
            int n = i % 2 ? b & 15 : b >> 4;
            out[i] = SI_PALETTE[n < SI_COLOURS ? n : SI_BG];
        }
    }
}
