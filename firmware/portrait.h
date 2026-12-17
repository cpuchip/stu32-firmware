/* portrait: the 10.1" panel's calculator stood on its side (T404; Michael's A313, "I want to try portrait. I kept
 * accidentally covering my screen when using my left hand"). Portable C: what is drawn and where a touch lands; the
 * board code (device/p4panel/) only writes the framebuffer and reads the touch controller.
 *
 * The canvas is 600 x 1024, portrait, laid out as the calculator is:
 * - the LS027's frame at x1, 400 x 240, at (100, 24);
 * - below it the 43 keys in the layout's 8 rows (stu32-v0.json: the soft keys, then the 37), 92 px each from y 288,
 *   across x 12..588, each row's keys sharing it by the stand-in's width units (si_key_units). The keys are drawn by
 *   the stand-in's own drawing (si_draw_keys_on), larger: shift legends at 2 (1 where a pair won't fit), faces at 3.
 * The panel scans out 1024 x 600 landscape, so the canvas is turned a quarter turn onto it: flip 0 puts the panel's
 * left edge at the top (canvas (px, py) is panel (py, 599 - px)), flip 1 its right edge (panel (1023 - py, px)). The
 * keyboard image is kept in the panel's orientation, 4 bits a pixel, so the copy reads it row by row. */
#ifndef PORTRAIT_H
#define PORTRAIT_H

#include <stdbool.h>
#include <stdint.h>

#include "ls027.h"
#include "standin.h"

#define PT_W 600                                /* the portrait canvas */
#define PT_H 1024
#define PT_PANEL_W 1024                         /* the panel, as it scans out */
#define PT_PANEL_H 600
#define PT_FRAME_X 100
#define PT_FRAME_Y 24
#define PT_KEYS_X 12
#define PT_KEYS_W 576
#define PT_KEYS_Y 288
#define PT_ROW_H 92
#define PT_IMG_BYTES (PT_PANEL_W / 2 * PT_PANEL_H)   /* the keyboard image, panel orientation, 4 bits a pixel */

typedef struct {
    const ls027_frame *frame;
    const uint8_t *keys;                        /* PT_IMG_BYTES */
    int flip;                                   /* 0 or 1 (above) */
} pt_view;

/* Key k on the canvas; false for a number that is not a key. */
bool pt_key_rect(int key, int *x, int *y, int *w, int *h);
/* The key under the canvas point (x, y), -1 for none. */
int pt_key_at(int x, int y);
bool pt_on_frame(int x, int y);
/* A panel point (the touch controller's) to the canvas, and back. */
void pt_from_panel(int flip, int x, int y, int *px, int *py);
void pt_to_panel(int flip, int px, int py, int *x, int *y);
/* The frame's rectangle on the panel. */
void pt_frame_on_panel(int flip, int *x, int *y, int *w, int *h);

void pt_draw_keys(uint8_t *img, int flip, const si_keys_state *s);
/* The panel's RGB565 framebuffer (PT_PANEL_W x PT_PANEL_H, rows of PT_PANEL_W) composed in the panel rectangle
   (x, y, w, h): the frame's pixels where the frame is, the keyboard image's elsewhere. si_init first (its tables). */
void pt_compose(const pt_view *v, uint16_t *fb, int x, int y, int w, int h);

#endif
