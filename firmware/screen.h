/* screen: layout v0 (unit 018 scope 7), the calculator's state drawn into an LS027 frame.
 *
 * Portable C, no platform calls: the device sends the frame with ls027_encode; the host test draws
 * the same frames into image files. The face is ours (font5x7.txt), scaled by whole numbers.
 *
 * The layout (ours, v0; 400 x 240):
 *   rows 0..17   the status band: the shift held, RAD or GRAD, HEX OCT or BIN, PRGM, EQN, the
 *                fraction indicator (up or down triangle), flags 0..4 that are set, the mode (33 or
 *                35, unit 017), the battery (a plus over it while charging)
 *   rows 19..20  a rule
 *   T, Z, Y      scale 2, right aligned, their letter at the left
 *   X            scale 4 when it fits 15 cells, else 3, else 2 (a window around the cursor)
 *   rows 206..   the six soft keys' labels, each in a box over its key
 * What the X line shows, first that applies: the op running (SOLVING ...), a prompt waiting for
 * its argument (STO _), a keyboard VIEW (A=5) or a test's YES / NO until the next key, the error message,
 * the number being typed (with its cursor), in program entry the pointer's address and line, in Equation
 * mode the equation being typed or shown, else X. A prompt (INPUT A?) or a VIEW (A=) takes the
 * Y line. */
#ifndef SCREEN_H
#define SCREEN_H

#include <stdbool.h>
#include <stdint.h>
#include "calc.h"
#include "font5x7.h"
#include "ls027.h"

#define SCREEN_SOFT 6

/* What the device knows that the core does not. */
/* Unit 033: a graph as the app has computed it so far, for screen_render: the columns done, and once the
   window is known each column's drawn rows (lo > hi: none), the axes, the window's ends for the labels, the
   trace column, the traced sample, and the plotted form's note ("L-R", the V of V=expr, "NO VALUES"). */
typedef struct {
    int done;
    bool ready;
    int16_t lo[AB_GRAPH_W], hi[AB_GRAPH_W];
    int xrow, ycol, cur;
    abn xmin, xmax, ymin, ymax;
    abn cx;                         /* the trace: its x, its value or the error */
    ab_val cy;
    abn_status cst;
    char note[12];
    /* unit 040: the free cursor's row (-1: TRACE, drawn as 033's marks), the mark (-1 none), the readout off
       ((X,Y)), and TANL's line as rows by column (tl_on) */
    int crow, mcol, mrow;
    bool noxy, tl_on;
    int16_t tl[AB_GRAPH_W];
    abn tl_m, tl_b;                 /* the tangent tl was drawn for */
} screen_graph;

typedef struct {
    int shift;              /* 0 none, 1 gold, 2 blue (the layout's two shift keys) */
    int battery;            /* charge in percent, 0..100; -1 not read yet */
    bool charging;
    int busy;               /* 0, or the op running in slices: AB_SOLVE, AB_INTEG, AB_XEQ, AB_RS */
    const char *prompt;     /* an op waiting for its argument ("STO _", app.h), NULL none */
    const char *notice;     /* a brief notice in the X line (a base result clamped: OVERFLOW, unit 024),
                               NULL none */
    char radix;             /* '.' or ',': the device's setting, as the core leaves it */
    char separator;         /* digit grouping, as ab_fmt's: 0 none, 1 the guide's mark, ' ' a space */
    const char *soft[SCREEN_SOFT];  /* the soft keys' labels (UTF-8); NULL or "" for none */
    bool soft_on[SCREEN_SOFT];      /* a label marked as the setting in effect (unit 019: MODE) */
    bool soft_sub[SCREEN_SOFT];     /* a label that opens a submenu: its box marked (abacus #3958) */
    bool soft_dim[SCREEN_SOFT];     /* a 35s feature in 33s mode: drawn dimmed, does nothing (unit 041 A) */
    char clock[8];                  /* the status band's clock ("12:59", "--:--"); "" none (unit 027) */
    char ampm;                      /* 'a' or 'p' after a 12-hour clock, 0 none */
    const char *view[4];            /* a view in place of the stack (SYS, unit 027): its lines, NULL none */
    const screen_graph *graph;      /* a graph open (unit 033), NULL none */
    int show_n;                     /* SHOW held (unit 030): its parts (ab_show_text), 0 none */
    char show[2][AB_SHOW_LEN];
    bool blank;                     /* the soft off (068): nothing drawn */
    bool hyp;                       /* unit 073: HYP's prefix armed: the band's HYP annunciator (35s UG p.1-13) */
    bool help;                      /* unit 075: HELP armed: HELP in the shift's place until a shift is pressed */
    int tb_line;                    /* unit 080: a tall textbook answer's first line shown (the app's scroll), 0 the top */
} screen_ui;

void screen_ui_default(screen_ui *ui);

/* The screen as text (abacus #3971): each line's text and kind, from the rules screen_render draws
 * by (it draws from these), so a host that draws its own lines (the app, the 10" panel) shows what
 * the device shows. A line is whole: fitting it to a width (screen_render's scale and its ellipsis
 * window around the cursor) is the host's. */
#define SCREEN_TEXT_MAX 1024
#define SCREEN_PAGE_MAX 8               /* unit 090: the page's lines above the levels, at most (7 fit; the dropped line
                                           may make the 8th count) */

typedef enum {
    SCREEN_VALUE = 0,       /* a register's value */
    SCREEN_ENTRY,           /* the number being typed, with its cursor */
    SCREEN_EQN,             /* an equation typed (with its cursor) or shown, or EQN LIST TOP */
    SCREEN_PROGRAM,         /* program entry: the pointer's address and line, or PRGM TOP */
    SCREEN_MESSAGE,         /* the op running (RUNNING...), or the error message */
    SCREEN_PROMPT,          /* an op waiting for its argument (X); INPUT's A? or VIEW's A= (Y) */
    SCREEN_VIEW,            /* a keyboard VIEW's Variable=Value in X (UG p.3-4), or a test's YES / NO (p.14-7), until the
                               next key */
    SCREEN_LABEL            /* a CAS answer's label on Y (MAY FACTOR MORE, QUOTIENT, REMAINDER, NOT AT): not an error
                               (tally #5786, abacus #5789; it was SCREEN_MESSAGE, which the app drew in the error colour) */
} screen_kind;

typedef struct {
    char text[SCREEN_TEXT_MAX];     /* UTF-8; a cursor is the '_' in it */
    /* unit 106 (work/drawn-text.md; abacus #17953, #17960): the line's cells as the screen draws them, UTF-8, for a host
       that draws the line in its own font: text's cells, but a token's own pair ⟮ ⟯ (105) where text writes ( ), and ŷ,
       ȳ as y and the face's combining mark. The whole line, as text. Every cell is one code point and its marks (count
       a mark with its base), and drawn has as many cells as text, so cursor is the same cell in both */
    char drawn[SCREEN_TEXT_MAX];
    int cursor;                     /* the cursor's cell (screen_cells counting) in text and in drawn, -1 none */
    screen_kind kind;
    bool left;                      /* drawn from the left, else right aligned */
    const char *label;              /* the letter at its left ("T", "Z", "Y", "X"), NULL none */
} screen_line;

typedef struct {
    int shift;                      /* 0, 1 GOLD, 2 BLUE */
    const char *angle;              /* "RAD", "GRAD", NULL in degrees */
    const char *base;               /* "HEX", "OCT", "BIN", NULL in decimal */
    bool hyp;                       /* unit 073: HYP's prefix armed */
    bool prgm, eqn;
    int frac;                       /* the fraction indicator: 1 up, -1 down, 0 none */
    char flags[6];                  /* the flags 0-4 that are set, as digits */
    const char *model;              /* "33", "35" or "STU" (unit 029) */
    const char *entry;              /* STU's entry outside program entry: "ALG" or "RPN"; NULL none */
    const char *clock;              /* the clock as the band shows it, NULL none (unit 027) */
    int battery;                    /* percent, -1 not read */
    bool charging;
    char text[64];                  /* the annunciators in order, space-separated */
} screen_status;

/* Unit 033b: a graph's text as drawn (one source for draw_graph and a checker): the soft band's readout
   ("x=… y=…" or an erring ENTER's message), the window's ends as labelled (YMIN and YMAX "" until the window
   is known), and the note (V, L−R, NO VALUES). */
typedef struct {
    char readout[128];
    char xmin[24], xmax[24], ymin[24], ymax[24];
    char note[12];
    char pad[32];           /* unit 073: the digit pad's legend at the band's right (8 2 4 6 move, 5 home, GOLD ten
                               pixels), its long form where the readout leaves room, else the short; "" none */
} screen_graph_text;
#define SCREEN_PAD_RIGHT 328        /* unit 073: the pad legend ends here, clear of STU (330) */
const char *screen_pad_legend(int readout_cells);   /* unit 073: the legend after a readout of so many cells */

#define SCREEN_READOUT_X 74         /* unit 040: the readout's place, the status band (small font) */
#define SCREEN_READOUT_Y 6
void screen_graph_texts(const ab_calc *c, const screen_ui *ui, screen_graph_text *t);
int screen_graph_readout(const ab_calc *c, const screen_ui *ui, char *out, int size);

typedef struct {
    screen_status status;
    bool graph_on;                  /* a graph shown (unit 033b): its text */
    bool textbook_on;               /* unit 080: STU's shown equation drawn in 2D in rows 21-205 of screen_render's frame
                                       (a host draws those rows from it, as for a graph); x keeps the equation's text,
                                       T, Z and Y are empty. Unit 082: also when X holds an expression drawn in 2D
                                       under Y's line; then T, Z, Y and X all keep their text */
    char drawn[256];                /* unit 080: what the area draws, as text (tbook's tb_text): x only where drawn, e^u,
                                       |u|, √u, a÷b; the equation's text when it's drawn as text (082: X's expression's) */
    screen_graph_text graph;
    screen_line t, z, y, x;
    bool view;                      /* four message lines, not the stack: SYS's view, 048's report (tally #5455) */
    bool steps_on;                  /* unit 103 (work/glyphs-steps.md, tally #17478): the steps view (095), with view; it's drawn
                                       in rows 21-205 of screen_render's frame, where SYS's view and the report stay text */
    bool mated_on, eigpage_on;      /* unit 108 (abacus #24603): T371's matrix editor (draw_mated) or an EIGVC vector page
                                       (draw_eig) is shown. Each is drawn only in screen_render's frame, and the four lines
                                       are empty; a host draws the frame for them */
    const char *soft[SCREEN_SOFT];  /* as screen_ui's */
    bool soft_on[SCREEN_SOFT], soft_sub[SCREEN_SOFT], soft_dim[SCREEN_SOFT];
    /* Unit 090 (work/worksheet-2-page.md): STU's home is the worksheet. The lines above are the levels (as before, every
       one's text kept); these are what's drawn of them and the page above them. levels: the levels drawn, top to bottom
       ("TZYX", "ZYX", "YX", "X"; B′ hides the bare ones at the top), "" off the home and "-" in ALG (the line and its
       result in Y's and X's places). page[0] the lowest of page_n lines above them: a row's op name or ALG text at the
       left, its value as a level's (a row that doesn't fit one line is two: its left above its value); the dropped
       line counts as one, its text at the left. pagetop: the dropped count when that line is drawn, else -1 */
    bool page_on;
    char levels[5];
    int page_n;
    struct {
        char left[AB_EQN_LEN];
        char value[AB_EQN_LEN + 4];     /* (an expression in quotes) */
    } page[SCREEN_PAGE_MAX];
    long pagetop;
    /* unit 093: the selected row (RPN) or the row shown (ALG), 0 none; each page line's mark and each level's ('S' the
       selected row's, 'L' a row it links to, '-' neither; '?' a level not drawn) */
    unsigned long sel;
    char pagemark[SCREEN_PAGE_MAX];
    /* unit 102 (work/page-line-kind.md, abacus #17044, #17048): what each page line's left is, lowest first as page[]: 'A' an
       ALG row's text (a host speaks it through ab_alg_words), 'O' an op's name, 'D' the dropped line, '-' no left (a typed
       number, a two-line row's value line, an op this build doesn't name) */
    char pagekind[SCREEN_PAGE_MAX];
    char levelmark[4];                              /* X, Y, Z, T */
    /* unit 096 (work/mark-exact-rounded.md, look A): the mark X's line draws before its number on STU's home, UTF-8:
       "≈" when the value is rounded or the display drops a nonzero digit of it; "" none. Not in x's text */
    char xmark[4];
    /* unit 098 (work/level-op-export.md, abacus #14703): the op name drawn beside each level (X, Y, Z, T, as levelmark), the
       frame's own bytes, UTF-8; "" none (off STU's home, in ALG, a level not drawn, or no op drawn) */
    char levelop[4][32];
} screen_page;

void screen_lines(const ab_calc *c, const screen_ui *ui, screen_page *out);
/* Unit 093: the page's window as drawn now (the default screen_ui): its top and bottom rows' serials, 0 0 with no page line.
   ab_rows_set_window takes it (app_init, the host's runners), so the selection knows when a move leaves it */
void screen_page_window(const ab_calc *c, uint32_t *top, uint32_t *bottom);
/* Unit 098: each level's bottom row on STU's home as drawn now (the default screen_ui), X, Y, Z, T; -1 a level not drawn
   (off the home, in ALG). For the tests that read the op beside a level from the frame */
void screen_level_bottoms(const ab_calc *c, int bot[4]);
/* Unit 080: whether a textbook answer drawn from line first has lines below the area (the app's SST scrolls to them) */
bool screen_textbook_more(const ab_calc *c, int first);
/* Unit 080: whether the shown equation is drawn in 2D, and then what's drawn as text into out (screen_page's drawn) */
bool screen_drawn_text(const ab_calc *c, char *out, int size);
/* Unit 082: the same for what the screen draws in 2D now, the shown equation or X's expression (compose's rules, so the
   screen_ui too); false when nothing is drawn in 2D. The console's drawn= */
bool screen_drawn(const ab_calc *c, const screen_ui *ui, char *out, int size);
/* Unit 081: the wheel's neighbours, the entries BST and SST would bring, nearest first: ent[0], ent[1] above, ent[2],
   ent[3] below, -1 EQN LIST TOP, -2 none; returns how many fit either side (0-2). And an entry's line as a neighbour shows
   it: its text (with another stamp's mark), cut to 30 cells and an ellipsis */
int screen_wheel(const ab_calc *c, int ent[4]);
void screen_wheel_text(const ab_calc *c, int i, char *out, int size);

/* The whole frame for c and ui. */
void screen_render(const ab_calc *c, const screen_ui *ui, ls027_frame *f);
/* Unit 104 (work/indirect-three-cells.md): X's line as screen_render fits it (the window and its ellipses, the scale):
   renders into f, and gives the scale, the cells drawn and their UTF-8 text; false when X isn't drawn as a line (2D, the
   steps view). The test seam for the window and the tokens' three cells (vectors' %XDRAW) */
typedef struct {
    int scale, cells;
    char text[SCREEN_TEXT_MAX];
} screen_fit;
bool screen_x_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit *out);
/* T415 (abacus #26772, A322's "Match the device"): screen_x_fit for every line the frame draws as a line, out[0..3] X,
   Y, Z and T, each by its place (compose's: in STU's ALG Y's place is the entry line, in a table the rows, in SHOW the
   halves), as screen_render fits it through the same fit_line: the window, its ellipses, the cursor's, ≈'s lead and
   ∫'s +C tail as drawn, the indirect tokens as ⟮I⟯. Renders into f; a line not drawn as a line (2D, the steps view's
   page, a level the page doesn't draw) has scale 0, and an empty line drawn has its scale and 0 cells. Returns the
   lines drawn as bits: 1 X, 2 Y, 4 Z, 8 T */
int screen_lines_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit out[4]);

/* Drawing, clipped to the frame. A set pixel is dark. */
void screen_clear(ls027_frame *f);
void screen_fill(ls027_frame *f, int x, int y, int w, int h, bool dark);
/* UTF-8 text with its top left at (x, y), each cell 6 * scale wide; returns the cells drawn. A
   code point the face lacks is drawn as a hollow box. */
int screen_text(ls027_frame *f, int x, int y, int scale, const char *s, bool dark);

const font_glyph *screen_glyph(uint32_t cp);    /* NULL when the face has none */
extern long screen_missed;                      /* hollow boxes drawn so far (a test reads it) */
int screen_cells(const char *s);                /* cells in UTF-8 text: a combining mark takes none */
/* Unit 104: the cells in len bytes of UTF-8 (the textbook's count, so it measures what screen_text draws); ⒤ and ⒥ are
   three cells each, (i) and (J), wherever the screen draws them */
int screen_cells_n(const char *s, int len);
int screen_missing(const char *s);              /* of those, the ones the face lacks */
/* For drawing elsewhere (the stand-in's keys): text as cells (a combining mark folded into its
   letter), and a cell as 8 rows of 5 bits, bit 4 the left column: row 0 is the mark's own row
   above the glyph, rows 1..7 the glyph (a hollow box when the face lacks it). */
int screen_decode(const char *s, uint32_t *cells, int max);
void screen_cell_bitmap(uint32_t cell, uint8_t rows[8]);

#endif
