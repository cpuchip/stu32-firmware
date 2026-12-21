/* screen: layout v0 (see screen.h). */
#include "screen.h"
#include "tbook.h"
#include "rows.h"
#include "state.h"

#include <stdio.h>
#include <string.h>

#define W LS027_W
#define H LS027_H
#define LINE_MAX_CP 256         /* code points in one line before it is fitted */
#define NUM_X 20                /* where a line's text may start: right of its letter */
#define NUM_R 398               /* and where it ends */
#define FMT_WIDTH AB_FMT_LINE   /* the formatter's width: what scale 3 holds (ours, v0; fmt.h, as the core's ENG view) */
#define FMT_WIDE AB_FMT_WIDE    /* the fall-back width, drawn at scale 2 */

/* the lines' bottoms (the glyphs' last row + 1) */
#define BOT_T 52
#define BOT_Z 80
#define BOT_Y 108
#define BOT_X 156
#define SOFT_Y 206

void screen_ui_default(screen_ui *ui)
{
    memset(ui, 0, sizeof *ui);
    ui->battery = -1;
    ui->radix = '.';
}

void screen_clear(ls027_frame *f)
{
    memset(f->px, 0, sizeof f->px);
}

static void put(ls027_frame *f, int x, int y, bool dark)
{
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    uint8_t m = (uint8_t)(1u << (x % 8));
    if (dark) f->px[y][x / 8] |= m;
    else f->px[y][x / 8] &= (uint8_t)~m;
}

void screen_fill(ls027_frame *f, int x, int y, int w, int h, bool dark)
{
    /* clipped to the frame first (put would skip those pixels one by one; and gcc 15 at -O3, or mingw's at -O2,
       cannot see put's own test through the unrolled loops: -Wstringop-overflow, tally #4663) */
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) put(f, i, j, dark);
}

static void frame_box(ls027_frame *f, int x, int y, int w, int h)
{
    screen_fill(f, x, y, w, 1, true);
    screen_fill(f, x, y + h - 1, w, 1, true);
    screen_fill(f, x, y, 1, h, true);
    screen_fill(f, x + w - 1, y, 1, h, true);
}

/* One code point from UTF-8 at *s, advancing it; a malformed byte is taken as itself. */
static uint32_t next_cp(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    uint32_t cp = p[0];
    int n = cp < 0x80 ? 0 : (cp & 0xE0) == 0xC0 ? 1 : (cp & 0xF0) == 0xE0 ? 2 : (cp & 0xF8) == 0xF0 ? 3 : -1;
    if (n < 0) n = 0;
    else if (n > 0) cp &= 0x3Fu >> n;
    for (int i = 1; i <= n; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            *s += 1;
            return p[0];
        }
        cp = cp << 6 | (p[i] & 0x3F);
    }
    *s += n + 1;
    return cp;
}

/* One cell: a code point, with a combining mark after it (U+0300..036F) carried in bits 24..30
   as mark - U+02FF, so it is drawn over its letter and takes no cell of its own. */
#define MARK_SHIFT 24
#define CP_MASK 0xFFFFFFu
#define MARK_OF(cell) ((cell) >> MARK_SHIFT & 0x7Fu)
/* Unit 104 (work/indirect-three-cells.md): a cell that continues a token, the second and third of (I) (bit 31, above
   the marks); a window or a cut never shows part of one */
#define TOK_MORE 0x80000000u

static bool combining(uint32_t cp)
{
    return cp >= 0x0300 && cp <= 0x036F;
}

static uint32_t next_cell(const char **s)
{
    uint32_t cp = next_cp(s);
    /* unit 103 (work/glyphs-steps.md): the statistics' y-hat and y-bar, typed precomposed (U+0177, U+0233), drawn as x-hat
       and x-bar are, the letter with the face's combining circumflex or macron: one cell, no glyph of their own */
    if (cp == 0x0177) cp = 'y' | (uint32_t)(0x0302 - 0x02FF) << MARK_SHIFT;
    if (cp == 0x0233) cp = 'y' | (uint32_t)(0x0304 - 0x02FF) << MARK_SHIFT;
    while (**s) {
        const char *t = *s;
        uint32_t m = next_cp(&t);
        if (!combining(m)) break;
        if (!(cp >> MARK_SHIFT)) cp |= (m - 0x02FF) << MARK_SHIFT;   /* the first mark; others dropped */
        *s = t;
    }
    return cp;
}

/* Unit 104 (work/indirect-three-cells.md; Michael's T120, "Three cells"; abacus #17600): the core's indirect tokens, ⒤
   and ⒥ (one code point and one token each, eqn.c), drawn as three cells: an opening, the letter, a closing. The
   letter's case is the model the text belongs to, as the listing writes (I) (list.c, units 025 and 099): (I) under 35,
   (i) under the 33s and STU; (J) always (it works under 35 alone). upper is that choice; the public decoders take (i),
   STU's and the 33s's. Unit 105 (work/token-parentheses.md; Michael's T136, "Token's own parentheses"; abacus #17900):
   the opening and closing are the token's own pair, ⟮ and ⟯ (U+27EE, U+27EF, the face's), never the user's ( ), so a
   token never draws as I typed in parentheses; the texts still write ( ) (line_piece). The second and third cells
   carry TOK_MORE. Every other code point is next_cell's one cell. Returns the cells. */
static int cells_of(const char **s, bool upper, uint32_t out[3])
{
    const char *t = *s;
    uint32_t cp = next_cp(&t);
    if (cp == 0x24A4 || cp == 0x24A5) {
        *s = t;
        out[0] = 0x27EE;
        out[1] = (cp == 0x24A5 ? 'J' : upper ? 'I' : 'i') | TOK_MORE;
        out[2] = 0x27EF | TOK_MORE;
        return 3;
    }
    out[0] = next_cell(s);
    return 1;
}

/* the case of a text typed or stamped in model (33, 35, AB_MODEL_STU; 0 counts as 35, eqn.h) */
static bool upper_of(int model)
{
    return model == 35 || model == 0;
}

/* Unit 104: the tokens in UTF-8 text written as the three characters they're drawn as, in place (each is 3 bytes either
   way, so offsets into the text hold), for the texts the screen exports */
static void ind_text(char *s, bool upper)
{
    for (char *q = s; (q = strstr(q, "\xe2\x92")) != NULL;)
        if ((unsigned char)q[2] == 0xA4 || (unsigned char)q[2] == 0xA5) {
            q[1] = (unsigned char)q[2] == 0xA5 ? 'J' : upper ? 'I' : 'i';
            q[0] = '(', q[2] = ')', q += 3;
        } else {
            q += 2;
        }
}

static int cells_in(const char *s, int len, bool upper)
{
    int n = 0;
    uint32_t o[3];
    for (const char *p = s; p < s + len && *p;) n += cells_of(&p, upper, o);
    return n;
}

int screen_cells_n(const char *s, int len)
{
    return cells_in(s, len, false);
}

const font_glyph *screen_glyph(uint32_t cp)
{
    int lo = 0, hi = FONT5X7_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (FONT5X7[mid].cp == cp) return &FONT5X7[mid];
        if (FONT5X7[mid].cp < cp) lo = mid + 1;
        else hi = mid - 1;
    }
    return NULL;
}

int screen_cells(const char *s)
{
    return cells_in(s, (int)strlen(s), false);
}

int screen_missing(const char *s)
{
    int n = 0;
    while (*s) n += screen_glyph(next_cp(&s)) == NULL;     /* marks too: each needs its glyph */
    return n;
}

long screen_missed;

static void draw_glyph(ls027_frame *f, int x, int y, int scale, uint32_t cp, bool dark);

static void draw_cp(ls027_frame *f, int x, int y, int scale, uint32_t cell, bool dark)
{
    draw_glyph(f, x, y, scale, cell & CP_MASK, dark);
    /* a mark one row above its glyph's own rows, so a row stays clear between it and a lowercase
       letter (a hat on y touching it read as 9) */
    if (MARK_OF(cell)) draw_glyph(f, x, y - scale, scale, MARK_OF(cell) + 0x02FF, dark);
}

static void draw_glyph(ls027_frame *f, int x, int y, int scale, uint32_t cp, bool dark)
{
    const font_glyph *g = screen_glyph(cp);
    if (!g) {                                   /* the face lacks it: a hollow box */
        screen_missed++;
        for (int r = 0; r < 7; r++)
            for (int col = 0; col < 5; col++)
                if (r == 0 || r == 6 || col == 0 || col == 4)
                    screen_fill(f, x + col * scale, y + r * scale, scale, scale, dark);
        return;
    }
    for (int r = 0; r < 7; r++)
        for (int col = 0; col < 5; col++)
            if (g->rows[r] >> (4 - col) & 1) screen_fill(f, x + col * scale, y + r * scale, scale, scale, dark);
}

static int draw_cps(ls027_frame *f, int x, int y, int scale, const uint32_t *cp, int n, bool dark)
{
    for (int i = 0; i < n; i++) draw_cp(f, x + i * 6 * scale, y, scale, cp[i], dark);
    return n;
}

int screen_decode(const char *s, uint32_t *cells, int max)
{
    int n = 0;
    uint32_t o[3];
    while (*s && n < max)
        for (int i = 0, k = cells_of(&s, false, o); i < k && n < max; i++) cells[n++] = o[i];
    return n;
}

void screen_cell_bitmap(uint32_t cell, uint8_t rows[8])
{
    const font_glyph *g = screen_glyph(cell & CP_MASK);
    memset(rows, 0, 8);
    if (!g) screen_missed++;
    for (int r = 0; r < 7; r++) rows[r + 1] = g ? g->rows[r] : (uint8_t)(r == 0 || r == 6 ? 0x1F : 0x11);
    if (MARK_OF(cell)) {                        /* the mark a row above the glyph's rows, as drawn */
        const font_glyph *m = screen_glyph(MARK_OF(cell) + 0x02FF);
        for (int r = 0; m && r < 7; r++) rows[r] |= m->rows[r];
    }
}

/* screen_text with the tokens' case (unit 104) */
static int text_case(ls027_frame *f, int x, int y, int scale, const char *s, bool dark, bool upper)
{
    int n = 0;
    uint32_t o[3];
    while (*s)
        for (int i = 0, k = cells_of(&s, upper, o); i < k; i++) draw_cp(f, x + n++ * 6 * scale, y, scale, o[i], dark);
    return n;
}

int screen_text(ls027_frame *f, int x, int y, int scale, const char *s, bool dark)
{
    return text_case(f, x, y, scale, s, dark, false);
}

/* ---- a line of text, fitted ---- */

typedef struct {
    uint32_t cp[LINE_MAX_CP];
    int n;
    int cursor;                 /* the cell the cursor is in, -1 none */
    int tail;                   /* cells at the end kept in view when the line is cut (unit 048: ∫'s " +C"), 0 none */
    char u8[SCREEN_TEXT_MAX];   /* the same cells as UTF-8, for screen_lines */
    int ulen;
} line;

static void u8_add(line *l, const char *b, int n)
{
    if (l->ulen + n >= SCREEN_TEXT_MAX) return;
    memcpy(l->u8 + l->ulen, b, (size_t)n);
    l->ulen += n;
    l->u8[l->ulen] = '\0';
}

/* One code point of s into l, its cells and their text: a token's three cells written as their three characters (unit
   104; 105: its pair written ( and ), the texts ASCII, R2), any other cell as its own bytes, its mark with it (unit
   104: eqn_line wrote a marked cell's text from the cell, so x̂ in an equation exported four bytes of nothing) */
static void line_piece(line *l, const char **s, bool upper)
{
    const char *b = *s;
    uint32_t o[3];
    int k = cells_of(s, upper, o);
    for (int i = 0; i < k && l->n < LINE_MAX_CP; i++) {
        l->cp[l->n++] = o[i];
        if (k == 3) {
            char ch = i == 0 ? '(' : i == 2 ? ')' : (char)(o[i] & CP_MASK);
            u8_add(l, &ch, 1);
        } else {
            u8_add(l, b, (int)(*s - b));
        }
    }
}

static void line_add(line *l, const char *s)
{
    while (*s && l->n < LINE_MAX_CP) line_piece(l, &s, false);
}

static void line_add_cp(line *l, uint32_t cp)
{
    char b[4];
    int n = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    if (l->n >= LINE_MAX_CP) return;
    l->cp[l->n++] = cp;
    if (n == 1) b[0] = (char)cp;
    else if (n == 2) b[0] = (char)(0xC0 | cp >> 6), b[1] = (char)(0x80 | (cp & 0x3F));
    else if (n == 3) b[0] = (char)(0xE0 | cp >> 12), b[1] = (char)(0x80 | (cp >> 6 & 0x3F)), b[2] = (char)(0x80 | (cp & 0x3F));
    else b[0] = (char)(0xF0 | cp >> 18), b[1] = (char)(0x80 | (cp >> 12 & 0x3F)), b[2] = (char)(0x80 | (cp >> 6 & 0x3F)),
         b[3] = (char)(0x80 | (cp & 0x3F));
    u8_add(l, b, n);
}

static void line_cursor(line *l)
{
    l->cursor = l->n;
    line_add_cp(l, '_');
}

/* the pixels n cells take at scale s: the last cell needs no gap after it */
static int span(int n, int s)
{
    return n > 0 ? n * 6 * s - s : 0;
}

/* Unit 104: a right cut at cell at, where an ellipsis takes cell at's place: when that cell continues a token, the cut
   moves to the token's first cell, so the cells before it that belong to the token go too; the cell the ellipsis takes */
static int cut_right(const uint32_t *cp, int at)
{
    while (at > 0 && (cp[at] & TOK_MORE)) at--;
    return at;
}

/* Fits l at the largest scale up to max that holds it, into cp (its cells, n of them); at scale 2 a line still too long
   shows a window of it (around the cursor, else its start), a cut side marked with an ellipsis. Unit 096: lead, when not
   0, is one cell before the line's own (X's ≈), fitted with it. Unit 104: a cut never shows part of a token: the cells
   of a token a cut would split go with the cut, and the line is a cell or two short. *left, the line's side: a cut
   line is drawn from the left. Pure; returns the scale (unit 104's test seam, screen_x_fit, and T415's screen_lines_fit
   read what it gives). */
static int fit_line(const line *l, int max, bool *left, uint32_t lead, uint32_t *cp, int *cells)
{
    int s = max;
    int n = l->n, k = lead && n < LINE_MAX_CP ? 1 : 0;
    if (k) cp[0] = lead;
    memcpy(cp + k, l->cp, sizeof cp[0] * (size_t)n);
    n += k;
    struct { int cursor, tail; } lv = {l->cursor >= 0 ? l->cursor + k : -1, l->tail};
    while (s > 2 && span(n, s) > NUM_R - NUM_X) s--;
    int room = (NUM_R - NUM_X + s) / (6 * s);
    if (n > room && lv.tail > 0 && lv.cursor < 0 && lv.tail < room - 1) {    /* its start, an ellipsis, its tail */
        int e = cut_right(cp, room - lv.tail - 1);
        memmove(cp + e + 1, cp + n - lv.tail, sizeof cp[0] * (size_t)lv.tail);
        cp[e] = 0x2026;
        n = e + 1 + lv.tail;
        *left = true;
    } else if (n > room) {
        int start = 0;
        if (lv.cursor >= 0 && lv.cursor > room - 2) start = lv.cursor - (room - 2);
        if (start > n - room) start = n - room;
        bool cut_end = start + room < n;
        int end = cut_end ? cut_right(cp, start + room - 1) : start + room;   /* the window's cells: start .. end - 1 */
        memmove(cp, cp + start, sizeof cp[0] * (size_t)(end - start));
        n = end - start;
        if (cut_end) cp[n++] = 0x2026;
        if (start > 0) {                        /* the ellipsis takes cell start's place, and the rest of its token */
            int d = 0;
            while (1 + d < n && (cp[1 + d] & TOK_MORE)) d++;
            memmove(cp + 1, cp + 1 + d, sizeof cp[0] * (size_t)(n - 1 - d));
            n -= d;
            cp[0] = 0x2026;
        }
        *left = true;
    }
    *cells = n;
    return s;
}

/* screen_lines_fit's (unit 104's screen_x_fit, T415 for Y, Z and T): where the fit of compose's lines goes, X Y Z T in
   order; NULL when nothing asks. fit_want: the lines asked for, as bits (1 X, 2 Y, 4 Z, 8 T), so screen_x_fit's one
   screen_fit is all it needs (unit 105, abacus #17631: the lines watched are always compose's, so no pointer holds them) */
static screen_fit *fit_seen;
static unsigned char fit_want;
static int fit_slot(const line *l);

static int cell_u8(uint32_t cell, char *b)
{
    uint32_t cp = cell & CP_MASK;
    int n = cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    if (n == 1) b[0] = (char)cp;
    else if (n == 2) b[0] = (char)(0xC0 | cp >> 6), b[1] = (char)(0x80 | (cp & 0x3F));
    else if (n == 3) b[0] = (char)(0xE0 | cp >> 12), b[1] = (char)(0x80 | (cp >> 6 & 0x3F)), b[2] = (char)(0x80 | (cp & 0x3F));
    else b[0] = (char)(0xF0 | cp >> 18), b[1] = (char)(0x80 | (cp >> 12 & 0x3F)), b[2] = (char)(0x80 | (cp >> 6 & 0x3F)),
         b[3] = (char)(0x80 | (cp & 0x3F));
    if (MARK_OF(cell)) {
        uint32_t m = MARK_OF(cell) + 0x02FF;
        b[n++] = (char)(0xC0 | m >> 6), b[n++] = (char)(0x80 | (m & 0x3F));
    }
    return n;
}

/* Draws l with its bottom at bot as fit_line fits it. Right aligned unless left. The cells drawn */
static int draw_line_lead(ls027_frame *f, int bot, int max, const line *l, bool left, uint32_t lead)
{
    uint32_t cp[LINE_MAX_CP];
    int n, s = fit_line(l, max, &left, lead, cp, &n);
    int x = left ? NUM_X : NUM_R - span(n, s);
    int w = fit_seen ? fit_slot(l) : -1;
    if (w >= 0 && (fit_want >> w & 1)) {
        screen_fit *o = fit_seen + w;
        int u = 0;
        o->scale = s, o->cells = n;
        for (int i = 0; i < n && u + 8 < (int)sizeof o->text; i++) u += cell_u8(cp[i], o->text + u);
        o->text[u] = '\0';
    }
    draw_cps(f, x, bot - 7 * s, s, cp, n, true);
    return n;
}

static void draw_line(ls027_frame *f, int bot, int max, const line *l, bool left)
{
    draw_line_lead(f, bot, max, l, left, 0);
}

static void draw_label(ls027_frame *f, int bot, const char *label)
{
    screen_text(f, 2, bot - 14, 2, label, true);
}

/* ---- the core's text ---- */

static ab_display display_of(const ab_calc *c, const screen_ui *ui, int width)
{
    ab_display d;
    d.dec.mode = c->disp_mode;
    d.dec.n = c->disp_n;
    d.dec.width = width;
    d.dec.radix = ui->radix == ',' ? ',' : '.';
    d.dec.separator = ui->separator;
    d.fdisp = c->fdisp;
    d.c = c->frac_c;
    d.frac_format = !c->flag8 ? 0 : (c->flag9 ? 2 : 1);   /* UG p.5-6, as the core's own */
    d.base = c->base;
    d.polar = c->cpolar;
    d.angle = (int)c->angle;
    return d;
}

/* A stack value as text at width, or -1; *ind the fraction indicator. */
static int val_text(const ab_val *v, const ab_display *d, char *out, int size, int *ind)
{
    *ind = 0;
    if (v->kind == AB_COMPLEX) return ab_format_complex(&v->re, &v->im, d, out, size);
    if (v->kind == AB_VECTOR) {
        abn el[3] = {v->re, v->im, v->p3};
        return ab_format_vector(el, v->len, d, out, size);
    }
    return ab_format_display(&v->re, d, out, size, ind);
}

/* the value as a line: the formatter's width first, the wide one when that holds nothing. Unit 082: an expression or a
   name as its text in quotes, as the 50g writes one ('3×X^2-4', 'A'), so an expression 2 never reads as the number */
static void val_line(const ab_val *v, const ab_calc *c, const screen_ui *ui, line *l, int *ind)
{
    char buf[AB_EQN_LEN + 4];
    if (ab_is_sym(v)) {
        *ind = 0;
        snprintf(buf, sizeof buf, "'%s'", ab_expr_text(c, v));
        line_add(l, buf);
        return;
    }
    ab_display d = display_of(c, ui, FMT_WIDTH);
    if (val_text(v, &d, buf, sizeof buf, ind) < 0) {
        d = display_of(c, ui, FMT_WIDE);
        if (val_text(v, &d, buf, sizeof buf, ind) < 0) snprintf(buf, sizeof buf, "?");
    }
    line_add(l, buf);
}

/* T371 (A4, work/matrix-screen.md §4): a level's matrix on one line, its size and its first row, "[2×3] [1,2,3]…", the
   ellipsis where rows follow and INVERSE's ÷d after it ("[2×2] [-4,2]…÷2"). Only a matrix casim prints, [[…]] or [[…]]÷d;
   any other text (a name, a sum typed) is its text in quotes, as 082's. False when text isn't one. */
static bool mat_level(const char *t, char *out, int size)
{
    int rows = 1, cols = 1, depth = 0;
    const char *end = NULL, *row1 = NULL;
    if (strncmp(t, "[[", 2)) return false;
    for (const char *p = t; *p; p++) {
        if (*p == '[' || *p == '(') depth++;
        else if (*p == ']' || *p == ')') {
            if (--depth == 0) {
                end = p + 1;
                break;
            }
            if (depth == 1 && !row1) row1 = p + 1;
        } else if (*p == ',' && depth == 1) rows++;
        else if (*p == ',' && depth == 2 && !row1) cols++;
    }
    if (!end || !row1 || (*end && (strncmp(end, "\xc3\xb7", 2) || !end[2]))) return false;
    for (const char *q = *end ? end + 2 : end; *q; q++)
        if (*q < '0' || *q > '9') return false;     /* (÷ a whole number only: INVERSE's and LINSOLVE's) */
    snprintf(out, (size_t)size, "[%d\xc3\x97%d] %.*s%s%s", rows, cols, (int)(row1 - t - 1), t + 1, rows > 1 ? "\xe2\x80\xa6" : "", end);
    return true;
}

/* A level's value as a line (Y, Z, T): T371's one-line matrix, else val_line's */
static void lvl_line(const ab_val *v, const ab_calc *c, const screen_ui *ui, line *l, int *ind)
{
    char buf[AB_EQN_LEN + 16];
    if (ab_is_sym(v) && mat_level(ab_expr_text(c, v), buf, sizeof buf)) {
        *ind = 0;
        line_add(l, buf);
        return;
    }
    val_line(v, c, ui, l, ind);
}

/* Unit 096: whether text, as d writes a number, is exactly v: the radix read as the point, the grouping mark dropped,
   digits, signs and E kept; any other character (an ellipsis, a fraction's slash) can't be read back, so it isn't */
static bool text_is(const char *t, const abn *v, const ab_display *d)
{
    char s[80];
    size_t n = 0;
    for (; *t; t++) {
        char ch = *t;
        if (ch == d->dec.radix) ch = '.';
        else if (d->dec.separator && ch == (d->dec.separator == ' ' ? ' ' : d->dec.radix == ',' ? '.' : ','))
            continue;                           /* (fmt.c's grouping mark) */
        else if (!((ch >= '0' && ch <= '9') || ch == '-' || ch == '+' || ch == 'E')) return false;
        if (n + 1 >= sizeof s) return false;
        s[n++] = ch;
    }
    s[n] = '\0';
    abn w;
    return n > 0 && abn_from_text(&w, s) == ABN_OK && abn_cmp(&w, v) == 0;
}

/* Unit 096 (revision 1, lean 4 changed): whether the display shows v short, a nonzero digit dropped: each part as the
   levels format it (val_line's widths), read back. A fraction shown near (its indicator) is short too. A base mode's word
   shows the integer part. An expression or a name is never short (it isn't a number) */
static bool shown_short(const ab_val *v, const ab_calc *c, const screen_ui *ui)
{
    if (ab_is_sym(v)) return false;
    char buf[AB_EQN_LEN + 4];
    int ind;
    ab_display d = display_of(c, ui, FMT_WIDTH);
    if (val_text(v, &d, buf, sizeof buf, &ind) < 0) d = display_of(c, ui, FMT_WIDE);
    abn part[3] = {v->re, v->im, v->p3};
    int np = v->kind == AB_COMPLEX ? 2 : v->kind == AB_VECTOR ? v->len : 1;
    for (int i = 0; i < np; i++) {
        if (d.base != 10) {
            abn ip;
            if (abn_trunc(&ip, &part[i]) != ABN_OK || abn_cmp(&ip, &part[i]) != 0) return true;
            continue;
        }
        if (ab_format_display(&part[i], &d, buf, sizeof buf, &ind) < 0) return true;
        if (ind != 0) return true;
        if (d.fdisp && strchr(buf, '/')) continue;      /* an exact fraction shown: its value */
        if (!text_is(buf, &part[i], &d)) return true;
    }
    return false;
}

/* ---- unit 090: the worksheet's page (work/worksheet-2-page.md) ---- */

#define PG_XBOT 200             /* X's bottom on STU's home (the levels and the page above it, every PG_PITCH) */
#define PG_PITCH 20             /* a line at 2 (14 px) and a gap of 6: at 18 the lines touched (the prototype) */
#define PG_TOP 22               /* the area's top: below the band's rule */
#define PG_CELLS ((NUM_R - NUM_X + 2) / 12)     /* a line's cells at 2: a row is one line when its two sides fit */
#define PG_RULE 2               /* the page's lowest line this much higher than a level's pitch, the rule centred in the
                                   gap (abacus #14082 (2): at 0 the rule sat on Y's letter) */

/* Unit 095: how many of the n cells at cp a steps row takes: all that fit, else up to the last blank or operator in the
   row's second half (after it, so a row ends with the operator and the next starts with what it joins), else a whole
   row (a name longer than half a row is cut where the row ends) */
static int steps_row(const uint32_t *cp, int n)
{
    if (n <= PG_CELLS) return n;
    for (int i = PG_CELLS - 1; i >= PG_CELLS / 2; i--) {
        uint32_t ch = cp[i] & CP_MASK;
        if (ch == ' ' || ch == '+' || ch == '-' || ch == '=' || ch == 0x00D7 || ch == 0x00F7 || ch == ',') return i + 1;
    }
    return PG_CELLS;
}

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* A decoded value (no slot: an expression's text in t) as the levels show one */
static void peek_val_line(const ab_val *v, const char *t, const ab_calc *c, const screen_ui *ui, line *l, int *ind)
{
    char buf[AB_EQN_LEN + 4];
    if (v->kind == AB_EXPR || v->kind == AB_NAME) {
        *ind = 0;
        snprintf(buf, sizeof buf, "'%s'", t);
        line_add(l, buf);
        return;
    }
    val_line(v, c, ui, l, ind);
}

/* The record at offset at: its left (a typed number's none, an ALG line's text, else the op's name as list.c's) and its
   value, each as UTF-8. Unit 100: an op with no name (only a damaged image holds one) has no left, as level_op_text.
   Unit 102: returns the left's kind, 'A' an ALG line's text, 'O' an op's name, '-' none (screen_page's pagekind) */
static char pg_texts(const ab_calc *c, const screen_ui *ui, uint32_t at, char *left, int lsz, char *val, int vsz)
{
    ab_row r;
    ab_val v;
    char t[AB_EQN_LEN];
    int ind;
    char kind = '-';
    left[0] = val[0] = '\0';
    if (!ab_rows_parse(c->rows + at, c->rows_len - at, &r)) return kind;
    if (r.op == AB_ROW_OP_ALG) snprintf(left, (size_t)lsz, "%.*s", (int)r.tlen, r.text), kind = left[0] ? 'A' : '-';
    else if (r.op != AB_ROW_OP_NUM && ab_op_text(c, (int)r.op, r.arg, left, lsz) <= 0) left[0] = '\0';
    else if (r.op != AB_ROW_OP_NUM) kind = 'O';
    if (!ab_val_decode(r.val, r.vlen, &v, t, sizeof t)) return kind;
    if (v.kind == AB_EXPR || v.kind == AB_NAME) {           /* as val_line writes one, without a slot */
        snprintf(val, (size_t)vsz, "'%s'", t);
        return kind;
    }
    ab_display d = display_of(c, ui, FMT_WIDTH);
    if (val_text(&v, &d, val, vsz, &ind) < 0) {
        d = display_of(c, ui, FMT_WIDE);
        if (val_text(&v, &d, val, vsz, &ind) < 0) snprintf(val, (size_t)vsz, "?");
    }
    return kind;
}

/* One line or two: whether its sides fit together */
static bool pg_one_line(const char *left, const char *val)
{
    return !left[0] || screen_cells(left) + screen_cells(val) + 2 <= PG_CELLS;
}

/* One part of a number being typed, as the keys typed it: its sign, the digits with the device's
   radix mark (a second point makes a fraction: shown as a space and a slash, 1 2/3), E and the
   exponent's sign; the cursor where the next key goes when this part has it. */
static void entry_part(const ab_entry *e, char radix, bool cursor, line *l)
{
    int points = 0, seen = 0;
    for (int i = 0; i < e->len; i++) points += e->text[i] == '.';
    if (e->mant_neg) line_add_cp(l, '-');
    for (int i = 0; i <= e->len; i++) {
        if (cursor && i == e->len - e->back) line_cursor(l);
        if (i == e->len) break;
        char ch = e->text[i];
        if (ch == '.') {
            seen++;
            line_add_cp(l, points == 2 ? (seen == 1 ? ' ' : '/') : (uint32_t)radix);
        } else if (ch == 'E') {
            line_add_cp(l, 'E');
            if (e->exp_neg) line_add_cp(l, '-');
        } else {
            line_add_cp(l, (uint32_t)(unsigned char)ch);
        }
    }
}

static void entry_line(const ab_calc *c, char radix, line *l)
{
    if (c->vlen > 0) {                          /* a vector: its finished elements, then this one */
        line_add_cp(l, '[');
        for (int k = 0; k < c->vlen - 1 && k < 2; k++) {
            entry_part(&c->ventry[k], radix, false, l);
            line_add_cp(l, ',');
        }
    }
    if (c->cpart) {                             /* x i y or r theta a: the first part, then this one */
        entry_part(&c->entry1, radix, false, l);
        line_add(l, c->cpart == 1 ? "i" : "\xce\xb8");   /* as the formatter writes it */
    }
    entry_part(&c->entry, radix, true, l);
    if (c->vlen > 0) line_add_cp(l, ']');
}

/* an equation's text with the cursor at byte offset cur (-1 none); upper, its tokens' case (unit 104: upper_of its model) */
static void eqn_line(const char *s, int cur, line *l, bool upper)
{
    if (s[0] == '\x01') s++;                    /* a built-in solver: its LCD name (unit 015) */
    const char *p = s;
    while (*p) {
        if (cur >= 0 && p - s == cur) line_cursor(l);
        line_piece(l, &p, upper);
    }
    if (cur >= 0 && p - s <= cur) line_cursor(l);
}

/* A variable's name as the prompts show it (stop_var's ids: A..Z, i, an unnamed address, the
   statistics registers); "" for none. */
static void var_name(int id, char *out, int size)
{
    static const char *const STATS[] = {"n", "\xce\xa3x", "\xce\xa3y", "\xce\xa3x\xc2\xb2", "\xce\xa3y\xc2\xb2",
                                        "\xce\xa3xy"};
    if (id >= 0 && id < 26) snprintf(out, (size_t)size, "%c", 'A' + id);
    else if (id == 26) snprintf(out, (size_t)size, "i");       /* the 33s's i (unit 025) */
    else if (id >= 1000) snprintf(out, (size_t)size, "(%d)", id - 1000);
    else if (id <= -27 && id >= -32) snprintf(out, (size_t)size, "%s", STATS[-id - 27]);
    else if (id == AB_VIEW_INTEG) snprintf(out, (size_t)size, "\xe2\x88\xab");     /* ∫ (unit 035) */
    else if (id <= AB_VIEW_LIN2 && id >= AB_VIEW_LIN3 - 2)      /* X, Y, Z of a linear solution */
        snprintf(out, (size_t)size, "%c", 'X' + (id > AB_VIEW_LIN2 - 10 ? AB_VIEW_LIN2 - id : AB_VIEW_LIN3 - id));
    else if (size > 0) out[0] = '\0';
}

/* ---- the bands ---- */

/* A graph's texts as drawn, shared by the status band's readout and draw_graph (one at a time: one buffer). */
static screen_graph_text graph_tx;

static void status_band(ls027_frame *f, const ab_calc *c, const screen_ui *ui, int ind)
{
    /* the clock at the left (unit 027 rule 4: Michael's decided layout, "Clock"), its 12-hour a/p
       half size after it; the shift held covers it while armed (both brief at that spot) */
    if (ui->shift == 1 || ui->shift == 2 || ui->help) {     /* the shift held, light on dark; HELP armed (075) */
        screen_fill(f, 0, 0, 70, 18, true);
        screen_text(f, 3, 2, 2, ui->shift == 1 ? "GOLD" : ui->shift == 2 ? "BLUE" : "HELP", false);
    } else if (ui->clock[0]) {
        int cells = screen_text(f, 3, 2, 2, ui->clock, true);
        if (ui->ampm) {
            char ap[2] = {ui->ampm, '\0'};
            screen_text(f, 3 + cells * 12, 9, 1, ap, true);     /* 12 px a cell at scale 2 */
        }
    }
    if (c->gr_on && ui->graph) {
        /* unit 040: a graph's readout here, small, in place of the annunciators (its soft keys fill the band where
           033 drew it) */
        screen_graph_texts(c, ui, &graph_tx);
        screen_text(f, SCREEN_READOUT_X, SCREEN_READOUT_Y, 1, graph_tx.readout, true);
        if (graph_tx.pad[0])                    /* unit 073: the digit pad's legend, right-aligned before STU */
            screen_text(f, SCREEN_PAD_RIGHT - 6 * screen_cells(graph_tx.pad), SCREEN_READOUT_Y, 1, graph_tx.pad, true);
        ind = 0;
        goto right;
    }
    if (c->angle == AB_ANGLE_RAD) screen_text(f, 72, 2, 2, "RAD", true);
    else if (c->angle == AB_ANGLE_GRAD) screen_text(f, 72, 2, 2, "GRAD", true);
    if (c->base != 10) screen_text(f, 124, 2, 2, c->base == 16 ? "HEX" : c->base == 8 ? "OCT" : "BIN", true);
    else if (ui->hyp) screen_text(f, 124, 2, 2, "HYP", true);   /* unit 073: the prefix armed (35s UG p.1-13), in the
                                                   base's place, free in decimal; its prompt HYP_ shows it in any base */
    if (c->tbl_on) screen_text(f, 164, 2, 2, "TABLE", true);  /* a table open (unit 032), over PRGM/EQN */
    else if (c->gr_on) screen_text(f, 164, 2, 2, "GRAPH", true);  /* a graph open (unit 033) */
    else if (c->prgm) screen_text(f, 164, 2, 2, "PRGM", true);
    else if (c->stu) screen_text(f, 164, 2, 2, c->alg ? "ALG" : c->sel_row ? "SEL" : "RPN", true);   /* STU's entry (029;
                                                   093: SEL while a row is selected) */
    if (c->eqn_mode && !c->tbl_on && !c->gr_on) screen_text(f, 216, 2, 2, "EQN", true);
    if (ind) screen_text(f, 255, 2, 2, ind > 0 ? "\xe2\x96\xb2" : "\xe2\x96\xbc", true);
    for (int n = 0; n <= 4; n++) {
        char d[2] = {(char)('0' + n), '\0'};
        if (ab_flag(c, n)) screen_text(f, 268 + n * 12, 2, 2, d, true);
    }
right:
    if (c->stu) screen_text(f, 330, 2, 2, "STU", true);     /* unit 029: three cells, clear of the battery */
    else screen_text(f, 338, 2, 2, c->m35 ? "35" : "33", true);   /* the mode (unit 017), the brief's annunciator */
    frame_box(f, 366, 2, 30, 14);               /* the battery: an outline, its knob, its charge */
    screen_fill(f, 396, 6, 3, 6, true);
    if (ui->battery >= 0) {
        int pct = ui->battery > 100 ? 100 : ui->battery;
        screen_fill(f, 368, 4, 26 * pct / 100, 10, true);
    }
    if (ui->charging || ui->battery < 0) {      /* charging: a plus over the charge, inverted; not read: ? */
        const font_glyph *g = screen_glyph(ui->charging ? '+' : '?');
        for (int r = 0; r < 7; r++)
            for (int col = 0; col < 5; col++)
                if (g->rows[r] >> (4 - col) & 1) {
                    int x = 378 + col, y = 5 + r;
                    put(f, x, y, !(f->px[y][x / 8] >> (x % 8) & 1));
                }
    }
    screen_fill(f, 0, 19, W, 2, true);
}

static void soft_band(ls027_frame *f, const screen_ui *ui)
{
    for (int k = 0; k < SCREEN_SOFT; k++) {
        const char *s = ui->soft[k];
        if (!s || !*s) continue;
        int x = k * 66 + 2, n = screen_cells(s);
        if (n > 5) n = 5;                       /* five cells hold a label at scale 2 */
        bool on = ui->soft_on[k];               /* the setting in effect: drawn inverted (unit 019) */
        frame_box(f, x, SOFT_Y, 64, 30);
        if (on) screen_fill(f, x, SOFT_Y, 64, 30, true);
        if (ui->soft_sub[k]) screen_fill(f, x, SOFT_Y, 64, 4, !on);   /* a submenu: a thick top edge, clear of
                                                                        any label (five cells fill the width) */
        line l = {.n = 0, .cursor = -1};
        line_add(&l, s);
        draw_cps(f, x + (64 - span(n, 2)) / 2, SOFT_Y + 8, 2, l.cp, n, !on);
        if (ui->soft_dim[k])                    /* dimmed: every other pixel cleared, a 50% grey (unit 041 A) */
            for (int j = SOFT_Y; j < SOFT_Y + 30; j++)
                for (int i = x + ((x + j) & 1); i < x + 64; i += 2) put(f, i, j, false);
    }
}

/* A value in at most n cells, in the display format (a graph's labels and readout, unit 033). */
static void short_val(const ab_calc *c, const screen_ui *ui, const ab_val *v, int n, char *out, int size)
{
    int ind;
    ab_display d = display_of(c, ui, n);
    if (val_text(v, &d, out, size, &ind) < 0) snprintf(out, (size_t)size, "?");
}

static void short_num(const ab_calc *c, const screen_ui *ui, const abn *a, int n, char *out, int size)
{
    ab_val v;
    memset(&v, 0, sizeof v);
    v.kind = AB_REAL;
    v.re = *a;
    short_val(c, ui, &v, n, out, size);
}

void screen_graph_texts(const ab_calc *c, const screen_ui *ui, screen_graph_text *t)
{
    const screen_graph *g = ui->graph;
    char a[48], b[48];
    memset(t, 0, sizeof *t);
    if (!g) return;
    short_num(c, ui, &g->xmin, 9, t->xmin, sizeof t->xmin);
    short_num(c, ui, &g->xmax, 9, t->xmax, sizeof t->xmax);
    if (g->ready) {
        short_num(c, ui, &g->ymax, 9, t->ymax, sizeof t->ymax);
        short_num(c, ui, &g->ymin, 9, t->ymin, sizeof t->ymin);
    }
    snprintf(t->note, sizeof t->note, "%s", g->note);
    const char *m = ab_error_message(c);        /* an erring ENTER's message, in the readout's place (033 F3) */
    if (m) {
        snprintf(t->readout, sizeof t->readout, "%s", m);
    } else if (c->gr_res_kind) {                /* unit 040: a tool's result, named as the 50g shows it (p.12-5) */
        static const char *const NAME[AB_F_N] = {"ROOT", "SLOPE", "EXTRM", "AREA", "F(X)", "TANL"};
        short_num(c, ui, &c->gr_res, 14, a, sizeof a);
        if (c->gr_res_kind == AB_F_TANL + 1) {
            short_num(c, ui, &c->gr_res_b, 14, b, sizeof b);
            snprintf(t->readout, sizeof t->readout, "Y=%s\xc2\xb7X%s%s", a, b[0] == '-' ? "" : "+", b);
        } else {
            snprintf(t->readout, sizeof t->readout, "%s: %s", NAME[c->gr_res_kind - 1], a);
        }
    } else if (g->noxy) {                       /* (X,Y) off */
        t->readout[0] = '\0';
    } else if (g->crow >= 0 && !g->ready && c->gr_auto) {     /* the free cursor before the fit: x alone */
        short_num(c, ui, &g->cx, 12, a, sizeof a);
        snprintf(t->readout, sizeof t->readout, "x=%s", a);
    } else {
        short_num(c, ui, &g->cx, 12, a, sizeof a);
        if (g->cst != ABN_OK) snprintf(b, sizeof b, "%s", ab_status_message(g->cst));
        else short_val(c, ui, &g->cy, 12, b, sizeof b);
        snprintf(t->readout, sizeof t->readout, "x=%s y=%s", a, b);
    }
    for (char *q = t->readout; *q; q++)
        if (*q == '\n') *q = ' ';
    snprintf(t->pad, sizeof t->pad, "%s", screen_pad_legend(screen_cells(t->readout)));   /* unit 073 */
}

/* Unit 073 (stu-discover, abacus #8714): the digit pad's legend while a graph is open, in the band after a readout of
   n cells, never over the plot: the longest form that leaves a cell between them. The shortest fits after the
   longest readout (33 cells, TANL's). */
const char *screen_pad_legend(int n)
{
    static const char *const PAD[3] = {"8\xe2\x96\xb2" "2\xe2\x96\xbc" "4\xe2\x97\x80" "6\xe2\x96\xb6 5HOME G\xc3\x97" "10",
                                       "8\xe2\x96\xb2" "2\xe2\x96\xbc" "4\xe2\x97\x80" "6\xe2\x96\xb6" "5",
                                       "8\xe2\x96\xb2" "2\xe2\x96\xbc" "4\xe2\x97\x80" "6\xe2\x96\xb6"};
    int end = SCREEN_READOUT_X + 6 * n + 6;     /* (6 px a cell, small; a cell's gap) */
    for (int k = 0; k < 3; k++)
        if (end <= SCREEN_PAD_RIGHT - 6 * screen_cells(PAD[k])) return PAD[k];
    return "";
}

int screen_graph_readout(const ab_calc *c, const screen_ui *ui, char *out, int size)
{
    screen_graph_text t;
    screen_graph_texts(c, ui, &t);
    return snprintf(out, (size_t)size, "%s", t.readout);
}

/* A graph (unit 033): the plot area (rows 21..205) with its axes and curve (or, while AUTO's samples are
   computed, a progress bar along its bottom), XMIN and XMAX at the lower corners and YMAX and YMIN at the
   left edge in the small font, the form's note at the top right, the trace's marks at the area's top and
   bottom; the soft band: the bar's left and right, then the trace's x and value. */
static void draw_graph(ls027_frame *f, const ab_calc *c, const screen_ui *ui)
{
    const screen_graph *g = ui->graph;
    const int top = 21, Hh = AB_GRAPH_H;
    screen_graph_text *tx = &graph_tx;          /* (the texts, as screen_graph_texts gives them: 033b) */
    screen_graph_texts(c, ui, tx);
    if (g->ready) {
        if (g->xrow >= 0) screen_fill(f, 0, top + g->xrow, W, 1, true);
        if (g->ycol >= 0) screen_fill(f, g->ycol, top, 1, Hh, true);
        for (int i = 0; i < g->done && i < AB_GRAPH_W; i++)
            if (g->lo[i] <= g->hi[i]) screen_fill(f, i, top + g->lo[i], 1, g->hi[i] - g->lo[i] + 1, true);
    } else {
        screen_fill(f, 0, top + Hh - 2, g->done, 2, true);
    }
    screen_text(f, 0, top + Hh - 8, 1, tx->xmin, true);
    screen_text(f, W - 6 * screen_cells(tx->xmax), top + Hh - 8, 1, tx->xmax, true);
    if (tx->ymax[0]) screen_text(f, 0, top + 1, 1, tx->ymax, true);
    if (tx->ymin[0]) screen_text(f, 0, top + Hh - 17, 1, tx->ymin, true);
    if (tx->note[0]) screen_text(f, W - 6 * screen_cells(tx->note), top + 1, 1, tx->note, true);
    if (g->cur >= 0 && g->cur < AB_GRAPH_W) {
        screen_fill(f, g->cur, top, 1, 3, true);
        screen_fill(f, g->cur, top + Hh - 3, 1, 3, true);
    }
    /* unit 040: TANL's line; the mark and, with the free cursor, the box BOXZ would fill; the free cursor, a
       cross 7 pixels across */
    if (g->tl_on)
        for (int i = 0; i < AB_GRAPH_W; i++)
            if (g->tl[i] >= 0) screen_fill(f, i, top + g->tl[i], 1, 1, true);
    if (g->mcol >= 0) {
        screen_fill(f, g->mcol - 1, top + g->mrow - 1, 3, 3, true);
        if (g->crow >= 0) {
            int x0 = g->mcol < g->cur ? g->mcol : g->cur, x1 = g->mcol < g->cur ? g->cur : g->mcol;
            int y0 = g->mrow < g->crow ? g->mrow : g->crow, y1 = g->mrow < g->crow ? g->crow : g->mrow;
            screen_fill(f, x0, top + y0, x1 - x0 + 1, 1, true);
            screen_fill(f, x0, top + y1, x1 - x0 + 1, 1, true);
            screen_fill(f, x0, top + y0, 1, y1 - y0 + 1, true);
            screen_fill(f, x1, top + y0, 1, y1 - y0 + 1, true);
        }
    }
    if (g->crow >= 0) {
        screen_fill(f, g->cur - 3, top + g->crow, 7, 1, true);
        screen_fill(f, g->cur, top + g->crow - 3, 1, 7, true);
    }
    soft_band(f, ui);                           /* (the readout: the status band, unit 040) */
}

/* A table's row (unit 032): the variable's value at the left, the equation's value at the right (or the
   row's error message), each in the display format in 16 cells, 33 cells in all. The row is computed with
   the variable set for it alone and everything put back (ab_table_row): c is unchanged. */
static void table_row_line(ab_calc *c, const screen_ui *ui, int32_t k, line *l)
{
    char xs[64], ys[64];
    abn x;
    ab_val y, xv;
    int ind;
    abn_status st = ab_table_row(c, k, &x, &y);
    ab_display d = display_of(c, ui, 16);
    memset(&xv, 0, sizeof xv);
    xv.kind = AB_REAL;
    xv.re = x;
    if (val_text(&xv, &d, xs, sizeof xs, &ind) < 0) snprintf(xs, sizeof xs, "?");
    if (st != ABN_OK) snprintf(ys, sizeof ys, "%s", ab_status_message(st));
    else if (val_text(&y, &d, ys, sizeof ys, &ind) < 0) snprintf(ys, sizeof ys, "?");
    line_add(l, xs);
    int pad = 33 - screen_cells(xs) - screen_cells(ys);
    for (int i = 0; i < (pad > 1 ? pad : 1); i++) line_add_cp(l, ' ');
    line_add(l, ys);
}

/* What screen_render draws and screen_lines tells: the four lines, how each is drawn, and the
   fraction indicator for the status band. */
typedef struct {
    line x, y, z, t;
    screen_kind xk, yk;
    bool x_left, x_letter, prompt;
    bool xmark;             /* unit 096: ≈ before X's number (screen_page's xmark) */
    bool view;              /* SYS's view: four left lines at scale 2, no letters (unit 027) */
    bool steps;
    bool mated;                 /* T371: the matrix editor in the stack's place */             /* unit 095: the steps view: T the status, X the page's text wrapped at 2 below it */
    bool eigp;                  /* T371: an EIGVC vector page (draw_eig) */
    bool table;             /* a table open (unit 032): four rows, x left and the value right, at scale 2 */
    bool show;              /* SHOW held (unit 030): each part's digits in two halves, left, no letters:
                               one part on Y and X, two on T and Z then Y and X */
    bool alg;               /* STU's ALG: the line in Y's place (left), its result in X's, the entry
                               before in T (left) and Z; no letters (unit 029) */
    bool textbook : 1;      /* unit 080: the shown STU equation drawn in 2D in the stack's place (X keeps its text) */
    bool xexpr : 1;         /* unit 082: X shows its value, an expression, in STU: drawn in 2D under Y when it fits
                               (one byte with textbook: comp stays 8,276 B of internal RAM, D68 +0) */
    bool eqn_screen : 1;    /* unit 083: Equation mode's own screen, T Z Y and their letters hidden (the same byte) */
    bool page : 1;          /* unit 090: STU's home is the worksheet: the levels at the bottom, the page above them */
    int ind;
    /* unit 090: the page's plan, from one walk of the rows (page_plan): the levels drawn (1-4 from X up; 0 in ALG, where
       Y's place is the line), each one's bottom, X's expression's top when it's drawn in 2D, each level's own record
       (its op beside its letter), and the page's lines from the lowest: a record's offset and which part of it */
    int levels;
    int lvl_bot[4];
    int xe_top;
    int pg_bot0;
    uint32_t lvl_at[4];     /* (UINT32_MAX: none on the page) */
    int pg_n;
    struct {
        uint32_t at;
        uint8_t part;       /* 0 the row on one line, 1 its left above, 2 its value below, 3 the dropped line */
        char mark;          /* unit 093: 'S' the selected row's, 'L' a row it links to, '-' neither */
    } pg[SCREEN_PAGE_MAX];
    long pg_top;            /* the dropped count when its line is drawn, else -1 */
    uint32_t sel;           /* unit 093: the selected row (RPN) or the one shown (ALG), 0 none */
    char lvl_mark[4];       /* each level's mark as pg's ('?' not drawn) */
} composed;

static composed comp;           /* compose's result, shared by screen_render and screen_lines (one at a time:
                                   about 8 KB, kept off the stack) */

/* Which of compose's lines l is, 0 X, 1 Y, 2 Z, 3 T; -1 another (screen_lines_fit's; unit 105: in place of fit_watch's
   pointer) */
static int fit_slot(const line *l)
{
    return l == &comp.x ? 0 : l == &comp.y ? 1 : l == &comp.z ? 2 : l == &comp.t ? 3 : -1;
}

/* Unit 080: whether the list's entry shown takes the textbook area: STU mode, not while typing (typing stays one line),
   and an STU-stamped equation (another mode's text groups differently), or EQN LIST TOP or a built-in solver's entry,
   drawn as text on a clean screen (abacus #11109, Michael's ask) */
static bool textbook_shown(const ab_calc *c)
{
    return c->stu && c->eqn_mode && !c->eqn_typing && !c->prgm && !c->tbl_on && !c->gr_on;     /* 081: every entry, in
                                                   the wheel; one stamped 33 or 35 as its text (shown_text) */
}

/* The area's text: the equation, or EQN LIST TOP, or a built-in solver's LCD name; *math whether it's drawn in 2D (an
   STU-stamped equation: another stamp's text groups differently) */
static const char *shown_text(const ab_calc *c, bool *math)
{
    *math = c->eqn_cur >= 0 && c->eqn[c->eqn_cur][0] != '\x01' && c->eqn_model[c->eqn_cur] == AB_MODEL_STU;
    return c->eqn_cur < 0 ? "EQN LIST TOP" : c->eqn[c->eqn_cur] + (c->eqn[c->eqn_cur][0] == '\x01');   /* a built-in's
                                                   leading byte; another stamp's text whole (081) */
}

static int xexpr_fit(const ab_calc *c, int *top);

/* Unit 090 (abacus #14082 (1)): screen_render's frame while compose runs, so the plan draws each page line with the texts
   it formats to decide it (each row formatted once a frame; the frame was 4.8 ms with the page full on the stand-in,
   most of it a row's formatting done twice). NULL for screen_lines and the rest. */
static ls027_frame *pg_draw;

/* A page line's text at scale 2 as draw_line draws one with no cursor: from the left or the right, a line longer than
   the room cut at its end with an ellipsis and drawn from the left */
static void pg_draw_text(ls027_frame *f, int bot, const char *s, bool left)
{
    uint32_t cp[PG_CELLS + 1];
    int n = screen_decode(s, cp, PG_CELLS + 1);
    if (n > PG_CELLS) {
        n = cut_right(cp, PG_CELLS - 1) + 1;    /* unit 104: a token goes whole */
        cp[n - 1] = 0x2026;
        left = true;
    }
    draw_cps(f, left ? NUM_X : NUM_R - span(n, 2), bot - 14, 2, cp, n, true);
}

/* Unit 090: the page's plan, from one walk of the page's records (a frame's cost: blueprint lean 8). The levels: X always,
   the bare ones at the top hidden (B′, Michael's pick), Y kept when it shows a prompt or a label. The page: the newest
   rows that fit above them, each once (a row a level holds is drawn in its level, and in ALG the entry shown is the line
   and its result, with the rows before it above); then the dropped line, when the page's oldest row is on the screen */
static void page_plan(const ab_calc *c, const screen_ui *ui, composed *k)
{
    uint32_t held[4] = {0}, limit = UINT32_MAX, ring[SCREEN_PAGE_MAX], fw[SCREEN_PAGE_MAX], links[AB_ROW_LINKS] = {0};
    int nh = 0, bot, avail, rn = 0, rh = 0, matched = 0, used = 0, drawn = 0, nf = 0, after_fw = 0, nlinks = 0;
    bool scrolled = !k->alg && c->sel_row && (c->sel_top || c->sel_drop);
    k->pg_n = 0;
    for (int i = 0; i < 4; i++) k->lvl_at[i] = UINT32_MAX, k->lvl_mark[i] = '?';
    k->xe_top = 0;
    k->sel = k->alg ? c->hist_row : c->sel_row;
    if (k->sel) {                               /* unit 093: what the selected row links to (its dots) */
        ab_row r;
        if (ab_rows_find(c, k->sel, &r)) {
            nlinks = r.nlink;
            for (int i = 0; i < nlinks; i++) links[i] = r.link[i];
        }
    }
    if (k->alg) {
        k->levels = 0;
        k->lvl_bot[0] = PG_XBOT;
        k->lvl_bot[1] = PG_XBOT - 28 - 6;
        bot = k->lvl_bot[1] - PG_PITCH - PG_RULE;
        if (c->hist_row) limit = c->hist_row;
        else if (c->alg_shown && c->ans.row) held[nh++] = c->ans.row;
    } else {
        const ab_val *lv[4] = {&c->x, &c->y, &c->z, &c->t};
        int n = 4, xtop = PG_XBOT - 28, top;
        while (n > (k->prompt ? 2 : 1) && lv[n - 1]->bare) n--;
        k->levels = n;
        if (k->xexpr && xexpr_fit(c, &top)) xtop = k->xe_top = top;
        k->lvl_bot[0] = PG_XBOT;
        for (int i = 1; i < 4; i++) k->lvl_bot[i] = i == 1 ? xtop - 6 : k->lvl_bot[i - 1] - PG_PITCH;
        bot = (n > 1 ? k->lvl_bot[n - 1] - PG_PITCH : xtop - 6) - PG_RULE;
        for (int i = 0; i < n; i++) {
            held[nh++] = lv[i]->row;
            k->lvl_mark[i] = !lv[i]->row ? '-' : lv[i]->row == k->sel ? 'S' : '-';
            for (int j = 0; j < nlinks; j++)
                if (lv[i]->row && lv[i]->row == links[j] && k->lvl_mark[i] == '-') k->lvl_mark[i] = 'L';
        }
    }
    k->pg_bot0 = bot;
    avail = bot - 14 >= PG_TOP ? (bot - 14 - PG_TOP) / PG_PITCH + 1 : 0;
    if (avail > SCREEN_PAGE_MAX) avail = SCREEN_PAGE_MAX;
    uint32_t end = ab_rows_visible_len(c);
    for (uint32_t at = 0; at < end; at += (uint32_t)(c->rows[at] | c->rows[at + 1] << 8)) {
        uint32_t sr = rd32(c->rows + at + 2);
        bool h = false;
        if (sr >= limit) break;
        for (int j = 0; j < nh; j++)
            if (held[j] == sr) h = true, k->lvl_at[j] = k->alg ? UINT32_MAX : at;
        if (h) continue;
        matched++;
        if (avail) {
            ring[rh] = at;
            rh = (rh + 1) % avail;
            if (rn < avail) rn++;
        }
        if (scrolled && sr >= c->sel_top) {     /* unit 093: the rows from the window's top on, when it's scrolled */
            if (nf < avail) fw[nf++] = at;
            else after_fw++;
        }
    }
    /* the window: scrolled, the rows from its top (the dropped line above the oldest when it's shown) while they fill it;
       else the newest rows that fit, as 090's */
    int cap = avail - (c->sel_drop ? 1 : 0), nwin = 0, lines = 0;
    bool one_fw[SCREEN_PAGE_MAX];
    if (scrolled) {
        for (int i = 0; i < nf; i++) {
            char l[AB_EQN_LEN], v[AB_EQN_LEN + 4];
            pg_texts(c, ui, fw[i], l, sizeof l, v, sizeof v);
            one_fw[i] = pg_one_line(l, v);
            if (lines + (one_fw[i] ? 1 : 2) > cap) break;
            lines += one_fw[i] ? 1 : 2;
            nwin++;
        }
        if (nwin < nf || after_fw) {            /* it fills the window: draw it from the top, the newest of it lowest */
            for (int i = nwin - 1; i >= 0; i--) {
                char l[AB_EQN_LEN], v[AB_EQN_LEN + 4];
                int b0 = bot - used * PG_PITCH;
                if (pg_draw) pg_texts(c, ui, fw[i], l, sizeof l, v, sizeof v);
                if (one_fw[i]) {
                    k->pg[used].at = fw[i], k->pg[used++].part = 0;
                    if (pg_draw && l[0]) pg_draw_text(pg_draw, b0, l, true);
                    if (pg_draw && v[0]) pg_draw_text(pg_draw, b0, v, false);
                } else {
                    k->pg[used].at = fw[i], k->pg[used++].part = 2;
                    k->pg[used].at = fw[i], k->pg[used++].part = 1;
                    if (pg_draw) pg_draw_text(pg_draw, b0, v, false), pg_draw_text(pg_draw, b0 - PG_PITCH, l, true);
                }
            }
            if (c->sel_drop && c->rows_dropped && used < avail) {
                k->pg[used].at = 0, k->pg[used++].part = 3;
                k->pg_top = (long)c->rows_dropped;
                if (pg_draw) {
                    char t[48];
                    snprintf(t, sizeof t, "%ld OLDER ROWS DROPPED", k->pg_top);
                    pg_draw_text(pg_draw, bot - (used - 1) * PG_PITCH, t, true);
                }
            }
            scrolled = true;
        } else {
            scrolled = false;                   /* (the rows from the top don't fill it: the newest rows, as unscrolled) */
        }
    }
    if (!scrolled) {
        for (int i = 0; i < rn; i++) {
            uint32_t at = ring[(rh - 1 - i + 2 * avail) % avail];
            char l[AB_EQN_LEN], v[AB_EQN_LEN + 4];
            pg_texts(c, ui, at, l, sizeof l, v, sizeof v);
            bool one = pg_one_line(l, v);
            if (used + (one ? 1 : 2) > avail) break;
            int b0 = bot - used * PG_PITCH;
            if (one) {
                k->pg[used].at = at, k->pg[used++].part = 0;
                if (pg_draw && l[0]) pg_draw_text(pg_draw, b0, l, true);
                if (pg_draw && v[0]) pg_draw_text(pg_draw, b0, v, false);
            } else {
                k->pg[used].at = at, k->pg[used++].part = 2;
                k->pg[used].at = at, k->pg[used++].part = 1;
                if (pg_draw) pg_draw_text(pg_draw, b0, v, false), pg_draw_text(pg_draw, b0 - PG_PITCH, l, true);
            }
            drawn++;
        }
        if (drawn == matched && c->rows_dropped && used < avail) {
            k->pg[used].at = 0, k->pg[used++].part = 3;
            k->pg_top = (long)c->rows_dropped;
            if (pg_draw) {
                char t[48];
                snprintf(t, sizeof t, "%ld OLDER ROWS DROPPED", k->pg_top);
                pg_draw_text(pg_draw, bot - (used - 1) * PG_PITCH, t, true);
            }
        }
    }
    k->pg_n = used;
    for (int i = 0; i < used; i++) {            /* unit 093: the marks */
        uint32_t sr = k->pg[i].part == 3 ? 0 : rd32(c->rows + k->pg[i].at + 2);
        k->pg[i].mark = sr && sr == k->sel ? 'S' : '-';
        for (int j = 0; j < nlinks && sr; j++)
            if (sr == links[j] && k->pg[i].mark == '-') k->pg[i].mark = 'L';
    }
}

/* Unit 093 (abacus #14132 6): a row's view. INFO: "OP OF V1, V2, V3" (", MORE" when it read more), each V the linked row's
   value as the levels format it, " (OFF SCREEN)" after one not drawn, "(DROPPED)" for one the page has lost; a typed
   number "TYPED", another row with no links its OP alone; an ALG row's OP is LINE. FRAC: the value as a fraction. SHOW:
   its digits, all of them */
static bool sel_drawn(const ab_calc *c, const composed *k, uint32_t s)
{
    for (int i = 0; i < k->pg_n; i++)
        if (k->pg[i].part != 3 && rd32(c->rows + k->pg[i].at + 2) == s) return true;
    for (int i = 0; i < (k->alg ? 0 : k->levels); i++)
        if ((i == 0 ? c->x.row : i == 1 ? c->y.row : i == 2 ? c->z.row : c->t.row) == s) return true;
    return k->alg && (s == c->hist_row || (!c->hist_row && c->alg_shown && s == c->ans.row));
}

static void sel_view_text(const ab_calc *c, const screen_ui *ui, const composed *k, char *out, int size)
{
    ab_row r;
    ab_val v;
    char t[AB_EQN_LEN], buf[AB_EQN_LEN + 4];
    int ind;
    out[0] = '\0';
    if (!ab_rows_find(c, c->sel_view_row, &r)) return;
    if (c->sel_view != 1) {
        ab_display d = display_of(c, ui, FMT_WIDE);
        if (!ab_val_decode(r.val, r.vlen, &v, t, sizeof t)) return;
        if (c->sel_view == 2) d.fdisp = true;   /* (FRAC: this value alone, the mode untouched) */
        else d.dec.mode = AB_ALL;               /* (SHOW: every digit) */
        if (ab_is_sym(&v)) snprintf(out, (size_t)size, "'%s'", t);
        else if (val_text(&v, &d, out, size, &ind) < 0) snprintf(out, (size_t)size, "?");
        return;
    }
    char op[AB_EQN_LEN];
    if (r.op == AB_ROW_OP_NUM) snprintf(op, sizeof op, "TYPED");
    else if (r.op == AB_ROW_OP_ALG) snprintf(op, sizeof op, "LINE");
    else if (ab_op_text(c, (int)r.op, r.arg, op, sizeof op) <= 0) snprintf(op, sizeof op, "?");
    snprintf(out, (size_t)size, "%s", op);
    for (int i = 0; i < r.nlink; i++) {
        ab_row lr;
        size_t n = strlen(out);
        if (!ab_rows_find(c, r.link[i], &lr) || !ab_val_decode(lr.val, lr.vlen, &v, t, sizeof t)) {
            snprintf(buf, sizeof buf, "(DROPPED)");
        } else if (ab_is_sym(&v)) {
            snprintf(buf, sizeof buf, "'%.*s'", AB_EQN_LEN - 3, t);
        } else {
            ab_display d = display_of(c, ui, FMT_WIDTH);
            if (val_text(&v, &d, buf, sizeof buf, &ind) < 0) {
                d = display_of(c, ui, FMT_WIDE);
                if (val_text(&v, &d, buf, sizeof buf, &ind) < 0) snprintf(buf, sizeof buf, "?");
            }
        }
        bool off = ab_rows_find(c, r.link[i], NULL) && !sel_drawn(c, k, r.link[i]);
        snprintf(out + n, (size_t)size - n, "%s%s%s", i ? ", " : " OF ", buf, off ? " (OFF SCREEN)" : "");
    }
    if (r.flags & AB_ROWF_MORE) {
        size_t n = strlen(out);
        snprintf(out + n, (size_t)size - n, ", MORE");
    }
    /* unit 096: the row's own value, rounded (its bit), and shown short as the levels show it (ruling (a): ROUNDED first);
       nothing when it's exact and fully shown. FIX n drops places; SCI and ENG n show n + 1 significant digits */
    if (!ab_val_decode(r.val, r.vlen, &v, t, sizeof t) || !c->stu) return;
    size_t n = strlen(out);
    if (r.flags & AB_ROWF_ROUNDED) snprintf(out + n, (size_t)size - n, ", ROUNDED"), n = strlen(out);
    if (shown_short(&v, c, ui)) {
        if (c->fdisp) snprintf(out + n, (size_t)size - n, ", SHOWN AS A NEAR FRACTION");
        else if (c->disp_mode == AB_FIX) snprintf(out + n, (size_t)size - n, ", SHOWN TO %d PLACES", c->disp_n);
        else if (c->disp_mode == AB_SCI || c->disp_mode == AB_ENG)
            snprintf(out + n, (size_t)size - n, ", SHOWN TO %d DIGITS", c->disp_n + 1);
        else snprintf(out + n, (size_t)size - n, ", SHOWN SHORT");     /* (ALL, a number past the line's width) */
    }
}

static void compose(const ab_calc *c, const screen_ui *ui, composed *k)
{
    int unused;
    const char *m;
    bool eqn_shown = false;                     /* X is the equation shown in the list (unit 048's notes) */
    line *xl = &k->x;
    memset(k, 0, sizeof *k);
    k->x.cursor = k->y.cursor = k->z.cursor = k->t.cursor = -1;
    k->xk = SCREEN_VALUE;
    k->yk = SCREEN_VALUE;
    if (ui->view[0] || ui->view[1] || ui->view[2] || ui->view[3]) {     /* SYS's view (unit 027 rule 5) */
        line *ls[4] = {&k->t, &k->z, &k->y, &k->x};
        for (int i = 0; i < 4; i++)
            if (ui->view[i]) line_add(ls[i], ui->view[i]);
        k->view = k->x_left = true;
        k->xk = k->yk = SCREEN_MESSAGE;
        return;
    }
    if (ui->show_n > 0) {                       /* SHOW (unit 030): a sign with the first 17 digits, then the
                                                   last 17 */
        line *ls[4] = {&k->t, &k->z, &k->y, &k->x};
        for (int p = 0; p < ui->show_n && p < 2; p++) {
            const char *s = ui->show[p];
            int sign = s[0] == '-', half = sign + (ABN_DIGITS + 1) / 2;
            char a[AB_SHOW_LEN];
            line **two = ui->show_n == 2 ? &ls[2 * p] : &ls[2];
            snprintf(a, sizeof a, "%.*s", half, s);
            line_add(two[0], a);
            line_add(two[1], s + ((int)strlen(s) > half ? half : (int)strlen(s)));
        }
        k->show = k->x_left = true;
        k->xk = k->yk = SCREEN_VALUE;
        return;
    }
    /* the X line, first that applies (screen.h) */
    if (ui->busy && (m = ab_busy_message((ab_op)ui->busy)) != NULL) {
        line_add(xl, m);
        k->x_left = true;
        k->xk = SCREEN_MESSAGE;
    } else if (ui->prompt) {                    /* an op waiting for its argument (app.h) */
        line_add(xl, ui->prompt);
        k->x_left = true;
        k->xk = SCREEN_PROMPT;
    } else if (c->tbl_on && !ab_error_message(c)) {     /* the table: rows k-3..k, row k on X (unit 032) */
        line *ls[4] = {&k->t, &k->z, &k->y, &k->x};
        for (int i = 0; i < 4; i++)             /* (64-bit: k is at least INT32_MIN + 3, the core's and the
                                                   loader's bound) */
            table_row_line((ab_calc *)c, ui, (int32_t)((int64_t)c->tbl_k - 3 + i), ls[i]);
        k->table = k->x_left = true;
        k->xk = k->yk = SCREEN_VALUE;
        return;
    } else if (ui->notice) {                    /* a brief notice: OVERFLOW (unit 024 rule 3) */
        line_add(xl, ui->notice);
        k->x_left = true;
        k->xk = SCREEN_MESSAGE;
    } else if (c->viewing && c->view_id == AB_VIEW_TEST) {    /* a keyboard test: YES or NO (UG p.14-7) */
        line_add(xl, c->yes ? "YES" : "NO");
        k->x_left = true;
        k->xk = SCREEN_VIEW;
    } else if (c->viewing) {                    /* a keyboard VIEW: Variable=Value (UG p.3-4) */
        char name[16];
        ab_val v;
        memset(&v, 0, sizeof v);
        v.kind = AB_REAL;
        int id = c->view_id;
        if (id >= 0 && id <= 26) v = c->var[id];
        else if (id >= 1000 && id - 1000 <= AB_IND_MAX) v.re = c->ind[id - 1000];
        else if (id <= -27 && id >= -32) v.re = c->stat[-id - 27];
        else if (id == AB_VIEW_INTEG) v = c->x;                 /* unit 035: the integral's result */
        else if (id <= AB_VIEW_LIN2 && id >= AB_VIEW_LIN3 - 2)  /* a linear solution's X, Y, Z */
            v = c->var[23 + (id > AB_VIEW_LIN2 - 10 ? AB_VIEW_LIN2 - id : AB_VIEW_LIN3 - id)];
        var_name(id, name, sizeof name);
        line_add(xl, name);
        line_add_cp(xl, '=');
        val_line(&v, c, ui, xl, &unused);
        k->x_left = true;
        k->xk = SCREEN_VIEW;
    } else if ((m = ab_error_message(c)) != NULL) {
        line_add(xl, m);                        /* every message is one line (#3822) */
        k->x_left = true;
        k->xk = SCREEN_MESSAGE;
    } else if (c->mat_ed && !c->prgm) {        /* T371: the matrix editor (draw_mated) */
        k->mated = true;
        return;
    } else if (ab_steps_open(c) && !c->prgm) { /* unit 095: the steps view: STEP k OF n, then the page ("RULE: text",
                                                   a · for each level of depth before it), wrapped by the drawing */
        char st[24];
        if (ab_eig_page(c, NULL, 0, NULL, 0) >= 0) {    /* T371 (§10, mock-5): a vector page, draw_eig's */
            k->eigp = true;
            return;
        }
        snprintf(st, sizeof st, ab_eig_pages(c) ? "PAGE %d OF %d" : "STEP %d OF %d", c->step_k + 1, c->step_n);
        line_add(&k->t, st);
        for (int d = 0; d < c->step_depth && d < 8; d++) line_add_cp(&k->x, 0x00B7);
        line_add(&k->x, c->step_page);
        k->view = k->steps = k->x_left = true;
        k->xk = k->yk = SCREEN_MESSAGE;
        return;
    } else if (ab_cas_report(c) && !c->prgm) { /* SOLVE's exact roots (unit 048): rows k-3..k, the cursor's on X,
                                                   as the table's; the status row first */
        line *ls[4] = {&k->t, &k->z, &k->y, &k->x};
        char row[AB_EQN_LEN];
        for (int i = 0; i < 4; i++)
            if (ab_cas_row(c, c->cas_row - 3 + i, row, sizeof row)) eqn_line(row, -1, ls[i], upper_of(ab_rec_model(c)));
        k->view = k->x_left = true;
        k->xk = k->yk = SCREEN_MESSAGE;
        return;
    } else if (c->entry.active || c->cpart || c->vlen) {
        entry_line(c, ui->radix == ',' ? ',' : '.', xl);
        k->x_left = k->x_letter = true;
        k->xk = SCREEN_ENTRY;
    } else if (c->prgm && c->eqn_typing) {      /* an equation line being typed (UG p.13-7): the text and
                                                   its cursor, as Equation mode's typing (unit 030's review
                                                   found the line shown in its place) */
        eqn_line(c->ebuf, c->ecur, xl, upper_of(ab_rec_model(c)));
        k->x_left = true;
        k->xk = SCREEN_EQN;
    } else if (c->prgm) {                       /* the pointer's address and its line (list.c) */
        char a[16], t[AB_EQN_LEN];
        ab_prog_addr(c, c->pc, a);
        k->xk = SCREEN_PROGRAM;
        if (strcmp(a, "TOP") == 0) {
            line_add(xl, "PRGM TOP");
        } else {
            ab_display d = display_of(c, ui, FMT_WIDE);
            d.dec.mode = AB_ALL;                /* a typed number as typed: 14-19 lists 1.01 under FIX 4 */
            d.fdisp = false;
            ab_prog_line(c, c->pc, &d, t, sizeof t);
            line_add(xl, a);
            line_add_cp(xl, ' ');
            int op = c->prog[c->pc].op, arg = c->prog[c->pc].arg;
            if (op == AB_EQLINE && arg >= 0 && arg < AB_PEQN_MAX) {
                /* unit 105 (R5): an equation line from its equation, so its tokens draw their own pair (the listing's
                   text writes them ( )), in its label's case; then its mark, as list.c's text; the same text */
                eqn_line(c->peqn[arg], -1, xl, ab_prog_m35(c, c->pc));
                line_add(xl, ab_eqn_mark(c, c->peqn[arg], c->peqn_model[arg]));
            } else {
                line_add(xl, t);
            }
        }
        k->x_left = true;
    } else if (c->alg) {                        /* the result: the entry shown's (unit 090: its row's), else ANS */
        ab_val hv;
        char ht[AB_EQN_LEN];
        if (c->hist_row && ab_rows_peek(c, c->hist_row, &hv, ht, sizeof ht)) peek_val_line(&hv, ht, c, ui, xl, &k->ind);
        else val_line(&c->ans, c, ui, xl, &k->ind);
    } else if (c->eqn_mode && c->eqn_typing) {
        eqn_line(c->ebuf, c->ecur, xl, upper_of(ab_rec_model(c)));
        k->x_left = true;
        k->xk = SCREEN_EQN;
    } else if (c->eqn_mode) {
        if (c->eqn_cur < 0) line_add(xl, "EQN LIST TOP");
        else {
            eqn_line(c->eqn[c->eqn_cur], -1, xl, upper_of(c->eqn_model[c->eqn_cur]));
            line_add(xl, ab_eqn_mark(c, c->eqn[c->eqn_cur], c->eqn_model[c->eqn_cur]));   /* unit 031 rule 3 */
            if ((m = ab_cas_note(c)) != NULL && m[0] == '+') {
                line_add(xl, " +C");            /* unit 048: ∫'s +C beside the answer, never in its text, kept in
                                                   view when a long answer is cut (fresh eyes) */
                xl->tail = 3;
            }
        }
        k->x_left = true;
        k->xk = SCREEN_EQN;
        eqn_shown = c->eqn_cur >= 0;
        k->textbook = textbook_shown(c);
    } else if (c->eng_on && c->x.kind == AB_REAL && c->base == 10) {   /* unit 041 C (B4): ENG's view, until the next key */
        char buf[64];
        ab_display d = display_of(c, ui, FMT_WIDE);
        if (ab_format_eng_view(&c->x.re, c->eng_low, c->eng_e, &d.dec, buf, sizeof buf) < 0)
            snprintf(buf, sizeof buf, "?");
        line_add(xl, buf);
        k->x_letter = true;
    } else {
        val_line(&c->x, c, ui, xl, &k->ind);
        k->x_letter = true;
        k->xexpr = c->stu && c->x.kind == AB_EXPR;
        /* unit 096, look A: ≈ when the number drawn isn't exact (the value rounded, or shown short), STU only */
        k->xmark = c->stu && !ab_is_sym(&c->x) && (c->x.rounded || shown_short(&c->x, c, ui));
    }

    /* the Y line: a prompt or a VIEW takes it */
    char name[16];
    if (c->stop == AB_STOP_INPUT) {
        var_name(c->stop_var, name, sizeof name);
        line_add(&k->y, name);
        line_add_cp(&k->y, '?');
        k->prompt = true;
    } else if ((c->stop == AB_STOP_VIEW || (c->stop == AB_STOP_PSE && c->stop_var != -1 && c->stop_var != -2)) &&
               c->stop_var >= 0 && c->stop_var <= 26) {
        var_name(c->stop_var, name, sizeof name);
        line_add(&k->y, name);
        line_add_cp(&k->y, '=');
        val_line(&c->var[c->stop_var], c, ui, &k->y, &unused);
        k->prompt = true;
    } else {
        lvl_line(&c->y, c, ui, &k->y, &unused);
    }
    if (k->prompt) k->yk = SCREEN_PROMPT;
    if (eqn_shown && !k->prompt && (m = ab_cas_note(c)) != NULL && m[0] != '+') {
        memset(&k->y, 0, sizeof k->y);          /* unit 048: FACTOR's MAY FACTOR MORE above its answer, a message */
        k->y.cursor = -1;
        line_add(&k->y, m);
        k->prompt = true;
        k->yk = SCREEN_LABEL;                   /* a label, not an error (tally #5786) */
    }
    char dl[16];
    if (ab_cas_prompt_label(c, dl, sizeof dl)) {    /* 056, 057: which text is typed ("∫X FROM", "∫X TO", "÷ BY", "GCD WITH") */
        memset(&k->y, 0, sizeof k->y);
        k->y.cursor = -1;
        line_add(&k->y, dl);
        k->prompt = true;
        k->yk = SCREEN_PROMPT;
    }
    lvl_line(&c->z, c, ui, &k->z, &unused);
    lvl_line(&c->t, c, ui, &k->t, &unused);
    if (c->eqn_mode && !c->prgm && !c->alg && !c->tbl_on && !c->gr_on) {   /* (TABLE and GRAPH: their views, as 080) */
        /* unit 083 (Michael's eqn-screen, option 1): Equation mode has its own screen in every mode, list and typing
           alike, and in a prompt or menu opened there (SOLVE's and ∫'s letter, RCL while typing, REG): the stack hidden
           until the mode is left. Y keeps what is the equation's (a CAS label, a step's prompt); ENTER's, XEQ's and
           EVAL's prompts come after the mode is left, the stack shown */
        k->eqn_screen = true;
        memset(&k->z, 0, sizeof k->z);
        memset(&k->t, 0, sizeof k->t);
        k->z.cursor = k->t.cursor = -1;
        if (!k->prompt) {
            memset(&k->y, 0, sizeof k->y);
            k->y.cursor = -1;
        }
    }
    if (c->alg && !c->prgm) {
        /* STU's ALG (unit 029 proposal 3): the line, or the history entry shown, in Y's place. Unit 090: the entries
           before it are the page's rows above (T and Z showed the one before) */
        k->alg = true;
        memset(&k->y, 0, sizeof k->y);
        memset(&k->z, 0, sizeof k->z);
        memset(&k->t, 0, sizeof k->t);
        k->y.cursor = k->z.cursor = k->t.cursor = -1;
        if (c->hist_row) {
            char ht[AB_EQN_LEN];
            ab_rows_text(c, c->hist_row, ht, sizeof ht);
            eqn_line(ht, -1, &k->y, upper_of(ab_rec_model(c)));
        } else {
            eqn_line(c->ebuf, c->alg_shown ? -1 : c->ecur, &k->y, upper_of(ab_rec_model(c)));
        }
        k->yk = SCREEN_EQN;
        k->prompt = false;
    }
    k->page = c->stu && !c->prgm && !c->tbl_on && !c->gr_on && !k->eqn_screen && !k->textbook;
    k->pg_top = -1;
    if (k->page) page_plan(c, ui, k);
    k->xmark = k->xmark && k->page;             /* (096: STU's home only) */
    if (k->page && c->sel_view && c->sel_view_row && !ab_error_message(c)) {    /* unit 093: a row's view in X's place */
        k->xmark = false;                       /* (096: the view's text isn't X's number; INFO says it in words) */
        char t[SCREEN_TEXT_MAX];
        sel_view_text(c, ui, k, t, sizeof t);
        memset(xl, 0, sizeof *xl);
        xl->cursor = -1;
        line_add(xl, t);
        k->x_left = true;
        k->x_letter = false;
        k->xk = SCREEN_VIEW;
        k->xe_top = 0;
        k->xexpr = false;                       /* unit 101: the view replaces X's line, so X's 2D form isn't drawn or
                                                   exported (screen_lines, screen_drawn) while it's open */
    }
}

static void page_line(screen_line *o, const line *l, screen_kind kind, bool left, const char *label)
{
    snprintf(o->text, sizeof o->text, "%s", l->u8);
    /* unit 106 (R1): the drawn string is the line's own cells through cell_u8, %XDRAW's function, never a second
       mapping; it stops at a whole cell when the buffer is full */
    int u = 0;
    for (int i = 0; i < l->n; i++) {
        char b[8];
        int m = cell_u8(l->cp[i], b);
        if (u + m >= (int)sizeof o->drawn) break;
        memcpy(o->drawn + u, b, (size_t)m);
        u += m;
    }
    o->drawn[u] = '\0';
    o->cursor = l->cursor;
    o->kind = kind;
    o->left = left;
    o->label = label;
}

/* ---- unit 080: the textbook area; unit 081: the list as a wheel in it ---- */

#define TB_TOP 22               /* the area: below the band's rule, above the soft keys */
#define TB_BOT 204
#define TB_X 16                 /* (081: the centre's ▶ before it) */
#define TB_W 380
#define WH_ROW 18               /* 081: a neighbour, a line at 2 (14 px) and a 4 px gap */
#define WH_CELLS 30             /* 081: a neighbour's text, cut to 30 cells and an ellipsis (31 at 2, as 079 measured) */

/* The list's entry shown, as the area lays it out: its tree (tb_screen) fitted at scale s, or the text's own lines when
   it can't be (s 0): their count, each one's height and the gap between them, where the lines start (below a label),
   and (081) whether it's taller than the area (it scrolls, alone), else the neighbours on each side (k) and the top of
   its block (label and lines), centred */
typedef struct {
    const char *text, *label;
    bool plus_c, tall;
    int s, sc, n, gap, top, k, ctop, h;     /* sc: the text's scale (s 0); h: the block's height */
    int starts[24], lens[24];   /* the text's lines (s 0) */
    char buf[AB_EQN_LEN + 16];  /* an equation stamped 33 or 35, with its mark */
    bool up;                    /* unit 104: the text's tokens upper case (an entry stamped 35, drawn as its text) */
} tb_area;

static int area_line_h(const tb_area *a, int i)
{
    return a->s ? tb_line_h(&tb_screen, i) : 7 * a->sc;
}

/* line i's axis: the row its glyphs sit on, from its top */
static int area_line_axis(const tb_area *a, int i)
{
    if (!a->s) return 3 * a->sc;
    int k = tb_screen.root;
    if (tb_screen.n[k].kind != TB_ROWS) return tb_screen.n[k].axis;
    while (i-- > 0 && tb_screen.n[k].b >= 0) k = tb_screen.n[k].b;
    return tb_screen.n[tb_screen.n[k].a].axis;
}

static void area_fit(const ab_calc *c, tb_area *a)
{
    const char *m = ab_cas_note(c);
    bool math;
    memset(a, 0, sizeof *a);
    a->text = shown_text(c, &math);
    if (!math && c->eqn_cur >= 0 && c->eqn[c->eqn_cur][0] != '\x01') {     /* 081: another stamp, its text and mark */
        snprintf(a->buf, sizeof a->buf, "%s%s", a->text, ab_eqn_mark(c, a->text, c->eqn_model[c->eqn_cur]));
        a->text = a->buf;
        a->up = upper_of(c->eqn_model[c->eqn_cur]);
    }
    a->label = m && m[0] != '+' ? m : NULL;
    a->plus_c = m && m[0] == '+';
    int lab = a->label ? 7 * 2 + 4 : 0, w = TB_W - (a->plus_c ? 3 * 6 * 2 : 0);   /* room for " +C" after the last line */
    if (math && tb_parse(&tb_screen, a->text) == 0 && (a->s = tb_fit(&tb_screen, w, TB_BOT - TB_TOP - lab)) != 0) {
        a->n = tb_lines(&tb_screen), a->gap = 3 * a->s;
    } else {                                                /* the text: at 3 when it fits a line, else at 2, wrapped */
        a->s = 0;
        a->sc = cells_in(a->text, (int)strlen(a->text), a->up) <= (w + 3) / 18 ? 3 : 2;
        a->n = tb_text_lines(a->text, (w + a->sc) / (6 * a->sc), a->starts, a->lens, 24);
        a->gap = 3 * a->sc;
    }
    a->h = lab;                 /* 081: the centre alone keeps its largest scale; then as many neighbours as leave it room */
    for (int i = 0; i < a->n; i++) a->h += area_line_h(a, i) + (i ? a->gap : 0);
    a->tall = a->h > TB_BOT - TB_TOP;
    a->k = a->tall ? 0 : a->h + 4 * WH_ROW <= TB_BOT - TB_TOP ? 2 : a->h + 2 * WH_ROW <= TB_BOT - TB_TOP ? 1 : 0;
    a->ctop = a->tall ? TB_TOP : TB_TOP + (TB_BOT - TB_TOP - a->h) / 2;
    a->top = a->ctop + lab;
}

/* From line first, how many lines the area holds; *h their height */
static int area_holds(const tb_area *a, int first, int *h)
{
    int k = first, y = 0;
    for (; k < a->n; k++) {
        int lh = area_line_h(a, k) + (k > first ? a->gap : 0);
        if (a->top + y + lh > TB_BOT) break;
        y += lh;
    }
    *h = y;
    return k - first;
}

bool screen_drawn_text(const ab_calc *c, char *out, int size)
{
    if (!textbook_shown(c)) return false;
    bool math;
    const char *t = shown_text(c, &math);
    if (!math || tb_parse(&tb_screen, t) != 0 || tb_text(&tb_screen, false, out, size) < 0) snprintf(out, (size_t)size, "%s", t);
    ind_text(out, !math && c->eqn_cur >= 0 && upper_of(c->eqn_model[c->eqn_cur]));  /* unit 104: as the area draws it */
    return true;
}

bool screen_textbook_more(const ab_calc *c, int first)
{
    tb_area a;
    int h;
    if (!textbook_shown(c)) return false;
    area_fit(c, &a);
    return first + area_holds(&a, first, &h) < a.n;
}

int screen_wheel(const ab_calc *c, int ent[4])
{
    tb_area a;
    int shown[5] = {c->eqn_cur}, ns = 1;
    ent[0] = ent[1] = ent[2] = ent[3] = -2;
    if (!textbook_shown(c)) return 0;
    area_fit(c, &a);
    /* the entries BST and SST would bring, nearest first, each once (a short list leaves slots empty) */
    for (int j = 0, up = c->eqn_cur, down = c->eqn_cur; j < a.k; j++) {
        int d = ab_eqn_step(c, down, 1), u = ab_eqn_step(c, up, -1), seen_d = 0, seen_u = 0;
        for (int i = 0; i < ns; i++) seen_d |= shown[i] == d;
        if (!seen_d) ent[2 + j] = shown[ns++] = down = d;
        for (int i = 0; i < ns; i++) seen_u |= shown[i] == u;
        if (!seen_u) ent[j] = shown[ns++] = up = u;
        if (seen_d && seen_u) break;
    }
    return a.k;
}

void screen_wheel_text(const ab_calc *c, int i, char *out, int size)
{
    const char *t = i < 0 ? "EQN LIST TOP" : c->eqn[i] + (c->eqn[i][0] == '\x01');
    char b[AB_EQN_LEN + 16];
    snprintf(b, sizeof b, "%s%s", t, i >= 0 && c->eqn[i][0] != '\x01' ? ab_eqn_mark(c, t, c->eqn_model[i]) : "");
    bool up = i >= 0 && upper_of(c->eqn_model[i]);   /* unit 104: its tokens as their three characters, its stamp's case */
    if (cells_in(b, (int)strlen(b), up) <= WH_CELLS + 1) {
        snprintf(out, (size_t)size, "%s", b);
        ind_text(out, up);
        return;
    }
    const char *p = b;
    uint32_t o[3];
    for (int n = 0; *p;) {                      /* (a whole token or none: unit 104) */
        const char *q = p;
        int k = cells_of(&q, up, o);
        if (n + k > WH_CELLS) break;
        n += k, p = q;
    }
    snprintf(out, (size_t)size, "%.*s\xe2\x80\xa6", (int)(p - b), b);
    ind_text(out, up);
}

/* The entry shown in 2D: whole, its block centred, ▶ at its first line, and (081) up to two neighbours either side at 2;
   taller than the area, alone, from line first (screen_ui's tb_line, the app's scroll), with ▲ when lines are above and ▼
   when lines are below */
static void draw_textbook(ls027_frame *f, const ab_calc *c, const screen_ui *ui)
{
    tb_area a;                                  /* (on render's stack: internal RAM stays +0) */
    int h, first, ent[4];
    area_fit(c, &a);
    first = a.tall ? ui->tb_line : 0;
    if (first >= a.n) first = a.n - 1;
    if (first < 0) first = 0;
    int n = area_holds(&a, first, &h), top = a.top, last_w = 0;
    if (a.label)                                /* right-aligned: it labels the centre, not a neighbour's line (081) */
        screen_text(f, TB_X + TB_W - (6 * 2 * screen_cells(a.label) - 2), a.ctop, 2, a.label, true);
    if (a.s) {
        tb_draw(&tb_screen, f, TB_X, top, TB_BOT, first);
        const tb_node *r = &tb_screen.n[tb_screen.root];
        last_w = r->kind == TB_ROWS ? 0 : r->w;
    } else {
        int sc = a.sc;
        for (int i = first; i < first + n; i++) {
            char b[AB_EQN_LEN + 16];
            snprintf(b, sizeof b, "%.*s", a.lens[i], a.text + a.starts[i]);
            text_case(f, TB_X, top, sc, b, true, a.up);
            last_w = 6 * sc * screen_cells(b) - sc;
            top += 7 * sc + a.gap;
        }
    }
    screen_text(f, 2, a.top + area_line_axis(&a, first) - 3 * 2, 2, "\xe2\x96\xb6", true);     /* 081: ▶ the centre */
    if (a.plus_c && first + n == a.n) {    /* ∫'s +C after the answer's last line, on its main row: the line's axis, not
                                              its box's middle, which an exponent raises (abacus #11101) */
        int sc = a.s ? a.s : a.sc, y = a.top, axis = 3 * sc;
        for (int i = first; i < a.n - 1; i++) y += area_line_h(&a, i) + a.gap;
        if (a.s) {
            const tb_node *l = &tb_screen.n[tb_screen.root];
            if (l->kind == TB_ROWS) {
                int k = tb_screen.root;
                while (tb_screen.n[k].b >= 0) k = tb_screen.n[k].b;
                l = &tb_screen.n[tb_screen.n[k].a];
            }
            last_w = l->w, axis = l->axis;
        }
        screen_text(f, TB_X + last_w + 3 * sc, y + axis - 3 * sc, sc, "+C", true);
    }
    if (a.tall) {
        if (first > 0) screen_text(f, TB_X + TB_W - 10, a.top, 2, "\xe2\x96\xb2", true);
        if (first + n < a.n) screen_text(f, TB_X + TB_W - 10, TB_BOT - 14, 2, "\xe2\x96\xbc", true);
        return;
    }
    screen_wheel(c, ent);                       /* 081: the neighbours, nearest first; above ent[0..1], below ent[2..3] */
    for (int x = TB_X; x < TB_X + TB_W; x += 2) {   /* a dotted rule in each gap: a centre drawn as text, wrapped, would
                                                   read as its neighbours' lines without it */
        if (ent[0] != -2) screen_fill(f, x, a.ctop - 2, 1, 1, true);
        if (ent[2] != -2) screen_fill(f, x, a.ctop + a.h + 1, 1, 1, true);
    }
    for (int j = 0; j < 2; j++) {
        char b[AB_EQN_LEN + 16];
        if (ent[j] != -2) {
            screen_wheel_text(c, ent[j], b, sizeof b);
            screen_text(f, TB_X, a.ctop - (j + 1) * WH_ROW, 2, b, true);
        }
        if (ent[2 + j] != -2) {
            screen_wheel_text(c, ent[2 + j], b, sizeof b);
            screen_text(f, TB_X, a.ctop + a.h + 4 + j * WH_ROW, 2, b, true);
        }
    }
}

/* Unit 082: X's expression in 2D (080's layout, tb_fit), in the rows between Y's line and the area's bottom, its last
   line on X's own row when it is short and growing down into the empty rows when it is not; 0 when it doesn't fit
   there, and X's line shows it as text. *top its top, *s its scale. (A proposal for Michael's look.) */
#define XE_TOP (BOT_Y + 4)
#define LGAP_TB(s) (3 * (s))    /* tbook's gap between wrapped lines (LGAP) */
static int xexpr_fit(const ab_calc *c, int *top)
{
    const char *t = ab_expr_text(c, &c->x);
    int s, h = 0;
    if (!t || tb_parse(&tb_screen, t) != 0 || (s = tb_fit(&tb_screen, NUM_R - NUM_X, TB_BOT - XE_TOP)) == 0) return 0;
    for (int i = 0, n = tb_lines(&tb_screen); i < n; i++) h += tb_line_h(&tb_screen, i) + (i ? LGAP_TB(s) : 0);
    if (h > TB_BOT - XE_TOP) return 0;
    *top = PG_XBOT - h;                         /* unit 090: on the page, X's bottom, the levels and the page above it */
    return s;
}

static bool draw_xexpr(ls027_frame *f, const ab_calc *c)
{
    int top, s = xexpr_fit(c, &top);
    if (!s) return false;
    tb_draw(&tb_screen, f, NUM_X, top, TB_BOT, 0);
    int k = tb_screen.root, axis;
    if (tb_screen.n[k].kind == TB_ROWS) k = tb_screen.n[k].a;
    axis = tb_screen.n[k].axis;
    screen_text(f, 2, top + axis - 3 * 2, 2, "X", true);   /* X's letter on the first line's axis */
    return true;
}

/* ---- unit 090: drawing the page ---- */

/* A level's op beside its letter (p2's "Y +", "X √x"), when its record is on the page, it's no typed number or ALG line,
   and the value at the scale it's drawn at leaves room. Unit 098: the one source for what's drawn and screen_page's
   levelop: level i (0 X .. 3 T) of k's page, its op's text into t, and whether it's drawn. draw_page's own conditions are
   here too: no op in ALG or above the levels drawn, none on Y as a prompt, and X's only on its text line as a value with
   its letter (not drawn in 2D), its cells counting the ≈ */
static bool level_op_text(const ab_calc *c, const composed *k, int i, char *t, int tsz)
{
    ab_row r;
    int max, cells, s;
    t[0] = '\0';
    if (!k->page || k->alg || i < 0 || i >= k->levels) return false;
    if (i == 0) {
        if (k->xe_top || !k->x_letter || k->xk != SCREEN_VALUE) return false;
        max = 4;
        cells = k->x.n + (k->xmark && k->x.n < LINE_MAX_CP);   /* (as draw_xline returns) */
    } else {
        if (i == 1 && k->prompt) return false;
        const line *ll[4] = {&k->x, &k->y, &k->z, &k->t};
        max = 2;
        cells = ll[i]->n;
    }
    uint32_t at = k->lvl_at[i];
    if (at == UINT32_MAX || !ab_rows_parse(c->rows + at, c->rows_len - at, &r)) return false;
    if (r.op == AB_ROW_OP_NUM || r.op == AB_ROW_OP_ALG || ab_op_text(c, (int)r.op, r.arg, t, tsz) <= 0) {
        t[0] = '\0';
        return false;
    }
    s = max;
    while (s > 2 && span(cells, s) > NUM_R - NUM_X) s--;
    if (NUM_X + 2 + span(screen_cells(t), 2) + 12 > NUM_R - span(cells, s)) {
        t[0] = '\0';
        return false;
    }
    return true;
}

static void level_op(ls027_frame *f, const ab_calc *c, const composed *k, int i)
{
    char t[32];
    if (level_op_text(c, k, i, t, sizeof t)) screen_text(f, NUM_X + 2, k->lvl_bot[i] - 14, 2, t, true);
}

/* One of the page's lines into l: its text at the left or its value at the right, as part says. Unit 102: returns the
   left's kind, screen_page's pagekind ('D' the dropped line; a two-line row's value line '-', its left above its kind) */
static char pg_line_text(const ab_calc *c, const screen_ui *ui, const composed *k, int i, char *left, int lsz, char *val,
                         int vsz)
{
    left[0] = val[0] = '\0';
    if (k->pg[i].part == 3) {
        snprintf(left, (size_t)lsz, "%ld OLDER ROWS DROPPED", k->pg_top);
        return 'D';
    }
    char kind = pg_texts(c, ui, k->pg[i].at, left, lsz, val, vsz);
    if (k->pg[i].part == 1) val[0] = '\0';
    if (k->pg[i].part == 2) left[0] = '\0', kind = '-';
    return kind;
}

/* Unit 096: X's line at bot, with the mark before its number when it has one (≈, one cell, fitted as part of the line,
   so a long number takes the mark into its fit); the cells drawn */
static int draw_xline(ls027_frame *f, int bot, const composed *k)
{
    draw_line_lead(f, bot, 4, &k->x, k->x_left, k->xmark ? 0x2248u : 0);
    return k->x.n + (k->xmark && k->x.n < LINE_MAX_CP);
}

static void draw_page(ls027_frame *f, const ab_calc *c, const screen_ui *ui, composed *k)
{
    if (k->alg) {
        draw_line(f, k->lvl_bot[1], 2, &k->y, true);
        draw_line(f, PG_XBOT, 4, &k->x, k->x_left);
    } else {
        line *ll[4] = {&k->x, &k->y, &k->z, &k->t};
        static const char *const lb[4] = {"X", "Y", "Z", "T"};
        for (int i = k->levels - 1; i >= 1; i--) {
            bool prompt = i == 1 && k->prompt;
            if (!prompt) draw_label(f, k->lvl_bot[i], lb[i]);
            draw_line(f, k->lvl_bot[i], 2, ll[i], prompt);
            level_op(f, c, k, i);
        }
        if (!k->xe_top || !draw_xexpr(f, c)) {
            if (k->x_letter) draw_label(f, PG_XBOT, "X");
            draw_xline(f, PG_XBOT, k);
            level_op(f, c, k, 0);
        }
    }
    if (k->sel) {                               /* unit 093: the selected row inverted, the rows it links to dotted */
        for (int i = 0; i < k->pg_n; i++) {
            int b0 = k->pg_bot0 - i * PG_PITCH;
            if (k->pg[i].mark == 'S')
                for (int y = b0 - 16; y < b0 + 2; y++)
                    for (int x = 0; x < LS027_ROW_BYTES; x++) f->px[y][x] ^= 0xFF;
            else if (k->pg[i].mark == 'L') screen_fill(f, 13, b0 - 9, 4, 4, true);
        }
        for (int i = 0; i < k->levels; i++) {
            int b0 = k->lvl_bot[i], h = i == 0 ? (k->xe_top ? PG_XBOT - k->xe_top : 28) : 14;
            if (k->lvl_mark[i] == 'S')
                for (int y = b0 - h - 2; y < b0 + 2 && y < H; y++)
                    for (int x = 0; x < LS027_ROW_BYTES; x++) f->px[y][x] ^= 0xFF;
            else if (k->lvl_mark[i] == 'L') screen_fill(f, 13, b0 - (i == 0 ? 16 : 9), 4, 4, true);
        }
    }
    if (k->pg_n > 0)                            /* the rule between the page and the levels */
        for (int x = 0; x < W; x += 3) put(f, x, k->pg_bot0 + 3, true);
    (void)ui;                                   /* (the page's lines were drawn by its plan: pg_draw) */
}

bool screen_drawn(const ab_calc *c, const screen_ui *ui, char *out, int size)
{
    int top;
    compose(c, ui, &comp);
    if (comp.textbook) return screen_drawn_text(c, out, size);
    if (!comp.xexpr || !xexpr_fit(c, &top)) return false;
    if (tb_text(&tb_screen, false, out, size) < 0) snprintf(out, (size_t)size, "%s", ab_expr_text(c, &c->x));
    ind_text(out, false);                       /* unit 104: STU's (i) */
    return true;
}

void screen_lines(const ab_calc *c, const screen_ui *ui, screen_page *out)
{
    composed *k = &comp;
    screen_status *st = &out->status;
    compose(c, ui, k);
    memset(out, 0, sizeof *out);
    out->mated_on = k->mated;                   /* unit 108: compose wrote no line for either (abacus #24603) */
    out->eigpage_on = k->eigp;
    /* unit 106 (found by its drawn check): a line no branch below fills (T, Z and Y beside STU's area) has no cursor,
       -1 as screen.h says, not the memset's 0, which told a host its cursor was at cell 0 of an empty line */
    out->t.cursor = out->z.cursor = out->y.cursor = out->x.cursor = -1;
    if (k->textbook) {                          /* unit 080: the area is drawn in the frame; X keeps the equation's text,
                                                   and the drawn text is beside it (tutor #10917) */
        out->textbook_on = true;
        page_line(&out->x, &k->x, k->xk, k->x_left, NULL);
        if (k->yk == SCREEN_LABEL) page_line(&out->y, &k->y, SCREEN_LABEL, true, NULL);    /* its label's text, as before */
        screen_drawn_text(c, out->drawn, sizeof out->drawn);
    } else if (k->table || k->show) {
        page_line(&out->t, &k->t, SCREEN_VALUE, true, NULL);
        page_line(&out->z, &k->z, SCREEN_VALUE, true, NULL);
        page_line(&out->y, &k->y, SCREEN_VALUE, true, NULL);
        page_line(&out->x, &k->x, SCREEN_VALUE, true, NULL);
    } else if (k->view) {
        out->view = true;
        out->steps_on = k->steps;               /* unit 103: the steps view, which the phone draws from the frame */
        page_line(&out->t, &k->t, SCREEN_MESSAGE, true, NULL);
        page_line(&out->z, &k->z, SCREEN_MESSAGE, true, NULL);
        page_line(&out->y, &k->y, SCREEN_MESSAGE, true, NULL);
        page_line(&out->x, &k->x, SCREEN_MESSAGE, true, NULL);
    } else if (k->alg) {
        page_line(&out->t, &k->t, SCREEN_EQN, true, NULL);
        page_line(&out->z, &k->z, SCREEN_VALUE, false, NULL);
        page_line(&out->y, &k->y, SCREEN_EQN, true, NULL);
        page_line(&out->x, &k->x, k->xk, k->x_left, NULL);
    } else {
        page_line(&out->t, &k->t, SCREEN_VALUE, false, k->eqn_screen ? NULL : "T");    /* 083: no letters */
        page_line(&out->z, &k->z, SCREEN_VALUE, false, k->eqn_screen ? NULL : "Z");
        page_line(&out->y, &k->y, k->yk, k->prompt, k->prompt || k->eqn_screen ? NULL : "Y");
        page_line(&out->x, &k->x, k->xk, k->x_left, k->x_letter ? "X" : NULL);
        int top;
        if (k->xexpr && xexpr_fit(c, &top)) {   /* 082: X's expression drawn in the frame (rows 21-205, as 080's area);
                                                   the lines keep their text, the drawn form beside them */
            out->textbook_on = true;
            if (tb_text(&tb_screen, false, out->drawn, sizeof out->drawn) < 0)
                snprintf(out->drawn, sizeof out->drawn, "%s", ab_expr_text(c, &c->x));
        }
    }
    if (c->gr_on && ui->graph) {               /* a graph's text (unit 033b) */
        out->graph_on = true;
        screen_graph_texts(c, ui, &out->graph);
    }
    /* the status band, as status_band draws it */
    st->shift = ui->shift == 1 || ui->shift == 2 ? ui->shift : 0;
    st->angle = c->angle == AB_ANGLE_RAD ? "RAD" : c->angle == AB_ANGLE_GRAD ? "GRAD" : NULL;
    st->base = c->base == 16 ? "HEX" : c->base == 8 ? "OCT" : c->base == 2 ? "BIN" : NULL;
    st->hyp = ui->hyp;                          /* unit 073 */
    st->prgm = c->prgm;
    st->entry = c->stu && !c->prgm ? (c->alg ? "ALG" : c->sel_row ? "SEL" : "RPN") : NULL;     /* (093: SEL) */
    st->eqn = c->eqn_mode;
    st->frac = k->ind > 0 ? 1 : k->ind < 0 ? -1 : 0;
    int nf = 0;
    for (int n = 0; n <= 4; n++)
        if (ab_flag(c, n)) st->flags[nf++] = (char)('0' + n);
    st->model = c->stu ? "STU" : c->m35 ? "35" : "33";
    st->battery = ui->battery;
    st->charging = ui->charging;
    const char *parts[10];
    int np = 0;
    st->clock = ui->clock[0] ? ui->clock : NULL;
    if (st->shift) parts[np++] = st->shift == 1 ? "GOLD" : "BLUE";
    else if (st->clock) parts[np++] = st->clock;
    if (st->angle) parts[np++] = st->angle;
    if (st->base) parts[np++] = st->base;
    else if (st->hyp) parts[np++] = "HYP";     /* unit 073 */
    if (c->tbl_on) parts[np++] = "TABLE";      /* unit 032 */
    else if (c->gr_on) parts[np++] = "GRAPH";  /* unit 033 */
    else if (st->prgm) parts[np++] = "PRGM";
    else if (st->entry) parts[np++] = st->entry;
    if (st->eqn && !c->tbl_on && !c->gr_on) parts[np++] = "EQN";
    if (st->frac) parts[np++] = st->frac > 0 ? "\xe2\x96\xb2" : "\xe2\x96\xbc";
    if (nf) parts[np++] = st->flags;
    parts[np++] = st->model;
    for (int i = 0; i < np; i++) {
        size_t len = strlen(st->text);
        snprintf(st->text + len, sizeof st->text - len, "%s%s", i ? " " : "", parts[i]);
    }
    for (int i = 0; i < SCREEN_SOFT; i++) {
        out->soft[i] = ui->soft[i];
        out->soft_on[i] = ui->soft_on[i];
        out->soft_sub[i] = ui->soft_sub[i];
        out->soft_dim[i] = ui->soft_dim[i];
    }
    out->pagetop = -1;                          /* unit 090: the worksheet */
    if (k->page) {
        out->page_on = true;
        snprintf(out->levels, sizeof out->levels, "%s", k->alg ? "-" : &"TZYX"[4 - k->levels]);
        out->page_n = k->pg_n;
        for (int i = 0; i < k->pg_n; i++)        /* (unit 102: each line's kind with its text) */
            out->pagekind[i] = pg_line_text(c, ui, k, i, out->page[i].left, sizeof out->page[i].left, out->page[i].value,
                                            sizeof out->page[i].value);
        out->pagetop = k->pg_top;
        out->sel = k->sel;                      /* unit 093 */
        for (int i = 0; i < k->pg_n; i++) out->pagemark[i] = k->pg[i].mark;
        for (int i = 0; i < 4; i++) out->levelmark[i] = k->alg ? '?' : i < k->levels ? k->lvl_mark[i] : '?';
        for (int i = 0; i < 4; i++) level_op_text(c, k, i, out->levelop[i], sizeof out->levelop[i]);    /* unit 098 */
    }
    snprintf(out->xmark, sizeof out->xmark, "%s", k->xmark ? "\xe2\x89\x88" : "");    /* unit 096: ≈ */
}

void screen_page_window(const ab_calc *c, uint32_t *top, uint32_t *bottom)
{
    screen_ui ui;
    composed *k = &comp;
    *top = *bottom = 0;
    screen_ui_default(&ui);
    compose(c, &ui, k);
    for (int i = 0; i < k->pg_n; i++) {
        if (k->pg[i].part == 3) continue;
        uint32_t sr = rd32(c->rows + k->pg[i].at + 2);
        if (!*bottom) *bottom = sr;
        *top = sr;
    }
}

void screen_level_bottoms(const ab_calc *c, int bot[4])
{
    screen_ui ui;
    composed *k = &comp;
    screen_ui_default(&ui);
    compose(c, &ui, k);
    for (int i = 0; i < 4; i++) bot[i] = k->page && !k->alg && i < k->levels ? k->lvl_bot[i] : -1;
}

/* T415: one render, each line asked for filled as draw_line_lead fits it; one not drawn as a line keeps scale 0 */
static int lines_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit *out, int want)
{
    int drawn = 0;
    for (int i = 0; i < 4; i++)
        if (want >> i & 1) out[i].scale = out[i].cells = 0, out[i].text[0] = '\0';
    fit_seen = out;
    fit_want = (unsigned char)want;
    screen_render(c, ui, f);
    fit_seen = NULL;
    fit_want = 0;
    for (int i = 0; i < 4; i++)
        if ((want >> i & 1) && out[i].scale != 0) drawn |= 1 << i;
    return drawn;
}

int screen_lines_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit out[4])
{
    return lines_fit(c, ui, f, out, 15);
}

bool screen_x_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit *out)
{
    return lines_fit(c, ui, f, out, 1) != 0;
}

/* T371 (work/matrix-screen.md §3, mock-4): the matrix editor in the stack's place. The first line MATRIX r×c (SIZE _×_
   while it asks); the grid at scale 2 in brackets, each cell cut to 6 characters with an ellipsis (a cell never typed
   shows 0), the cursor's cell dark; under it RnCm, and the cursor's cell whole on X's line at scale 3 (2 when wider),
   its _ while it is typed */
#define ME_TOP 56
static void me_cell(const char *t, char *out, int size)
{
    int g = 0, cut = 0;
    if (!t[0]) {
        snprintf(out, (size_t)size, "0");
        return;
    }
    for (int i = 0; t[i]; i++)
        if (((unsigned char)t[i] & 0xC0) != 0x80) {
            if (g == 5) cut = i;
            g++;
        }
    if (g <= 6) snprintf(out, (size_t)size, "%s", t);
    else snprintf(out, (size_t)size, "%.*s\xe2\x80\xa6", cut, t);
}

/* s cut to at most cells cells, its last a … when cut (T371, #24544 items 2 and 3) */
static void eig_cut(const char *s, int cells, char *out, int size)
{
    int n = (int)strlen(s);
    if (cells_in(s, n, false) <= cells) {
        snprintf(out, (size_t)size, "%s", s);
        return;
    }
    int k = 0;
    for (int i = 1; i <= n; i++)
        if (i == n || ((unsigned char)s[i] & 0xC0) != 0x80) {
            if (cells_in(s, i, false) + 1 > cells) break;
            k = i;
        }
    snprintf(out, (size_t)size, "%.*s\xe2\x80\xa6", k, s);
}

/* T371 (§10, mock-5): an EIGVC vector page. Line 1: λ= and the eigenvalue by tbook at 2 (1 when wider), the page
   k/n on the right; line 2: (MULT k)  g VECTORS (or NO VECTOR: DEGREE n); below, the vectors side by side, each a
   column by tbook at 2 (1 when they don't fit side by side), the chosen one boxed when there are two or more.
   abacus #24544: tbook reads casim's aib (0i1) here, so complex vectors are columns too (item 2); λ stays clear of k/n,
   as text cut with a … when even scale 1 is too wide (item 3); vectors that don't fit side by side at 1 are a window
   holding the chosen one, a … on the side where more are (item 2) */
static void draw_eig(ls027_frame *f, const ab_calc *c)
{
    char lam[AB_EQN_LEN], head[64], t[24], v[AB_EQN_LEN];
    int g = ab_eig_page(c, lam, sizeof lam, head, sizeof head), top = 24, x = 2 + 12 * 2, y;
    snprintf(t, sizeof t, "%d/%d", c->step_k + 1, c->step_n);
    int pw = cells_in(t, (int)strlen(t), false) * 12, room = NUM_R - pw - 12;     /* (λ's right edge, clear of k/n) */
    screen_text(f, NUM_R - pw, 28, 2, t, true);
    tb_screen.aib = true;
    int w = -1;
    if (tb_parse(&tb_screen, lam) == 0 && ((w = tb_layout_at(&tb_screen, 2)) < 0 || x + w > NUM_R - 60))
        w = tb_layout_at(&tb_screen, 1);
    if (w >= 0 && x + w <= room) {
        int axis = tb_screen.n[tb_screen.root].axis, h = tb_screen.n[tb_screen.root].h;
        screen_text(f, 2, top + axis - 7, 2, "\xce\xbb=", true);
        tb_draw(&tb_screen, f, x, top, SOFT_Y, 0);
        y = top + (h > 14 ? h : 14) + 4;
    } else {                                    /* (λ's text at 1, cut clear of k/n) */
        screen_text(f, 2, top, 2, "\xce\xbb=", true);
        eig_cut(lam, (room - x) / 6, v, sizeof v);
        screen_text(f, x, top + 4, 1, v, true);
        y = top + 18;
    }
    screen_text(f, 2, y, 2, head, true);
    y += 20;
    int ws[8], hs[8], sum = 0, n = g < 8 ? g : 8;
    bool ok = true;
    for (int sc = 2; sc >= 1; sc--) {
        sum = 0;
        ok = true;
        for (int i = 0; i < n && ok; i++) {
            ok = ab_eig_vec(c, i, v, sizeof v) && tb_parse(&tb_screen, v) == 0 && (ws[i] = tb_layout_at(&tb_screen, sc)) >= 0;
            hs[i] = ok ? tb_screen.n[tb_screen.root].h : 0;
            sum += ws[i] + 16;
            ok = ok && y + hs[i] + 4 <= SOFT_Y;
        }
        if (ok && 2 + sum <= NUM_R) {
            for (int i = 0, vx = 6; i < n; vx += ws[i] + 16, i++) {
                ab_eig_vec(c, i, v, sizeof v);
                tb_parse(&tb_screen, v);
                tb_layout_at(&tb_screen, sc);
                tb_draw(&tb_screen, f, vx, y + 2, SOFT_Y, 0);
                if (n > 1 && i == c->step_vec) frame_box(f, vx - 4, y - 1, ws[i] + 8, hs[i] + 6);
            }
            tb_screen.aib = false;
            return;
        }
    }
    int ch = c->step_vec;                       /* (none fits side by side: a window at 1 holding the chosen one) */
    if (n > 0 && ok && ch < n && 6 + ws[ch] + 18 <= NUM_R) {
        int lo = ch, hi = ch, span = ws[ch] + 16;   /* (from the chosen one, leftward first, then rightward) */
        while (lo > 0 && 18 + span + ws[lo - 1] + 16 <= NUM_R - 18) span += ws[--lo] + 16;
        while (hi + 1 < n && 18 + span + ws[hi + 1] + 16 <= NUM_R - 18) span += ws[++hi] + 16;
        if (lo > 0) screen_text(f, 2, y + 2, 1, "\xe2\x80\xa6", true);
        for (int i = lo, vx = 18; i <= hi; vx += ws[i] + 16, i++) {
            ab_eig_vec(c, i, v, sizeof v);
            tb_parse(&tb_screen, v);
            tb_layout_at(&tb_screen, 1);
            tb_draw(&tb_screen, f, vx, y + 2, SOFT_Y, 0);
            if (n > 1 && i == ch) frame_box(f, vx - 4, y - 1, ws[i] + 8, hs[i] + 6);
            if (i == hi && hi + 1 < n) screen_text(f, vx + ws[i] + 8, y + 2, 1, "\xe2\x80\xa6", true);
        }
    } else if (ab_eig_vec(c, ch, v, sizeof v)) {    /* (it alone is too wide or too tall: its text at 1, cut) */
        char cut[AB_EQN_LEN + 4];
        eig_cut(v, (NUM_R - 2) / 6, cut, sizeof cut);
        screen_text(f, 2, y, 1, cut, true);
    }
    tb_screen.aib = false;
}

static void draw_mated(ls027_frame *f, const ab_calc *c)
{
    char t[AB_MAT_CELL + 24], cell[16][AB_MAT_CELL + 4];
    int s = 2, cw[4] = {0}, nr = c->mat_rows, nc = c->mat_cols, rh = 7 * s;
    if (c->mat_ed == 1) {
        snprintf(t, sizeof t, "MATRIX SIZE %c\xc3\x97%c", c->mat_nsz > 0 ? '0' + c->mat_sz[0] : '_',
                 c->mat_nsz > 1 ? '0' + c->mat_sz[1] : '_');
        screen_text(f, 2, 28, 2, t, true);
        return;
    }
    snprintf(t, sizeof t, "MATRIX %d\xc3\x97%d", nr, nc);
    screen_text(f, 2, 28, 2, t, true);
    for (int r = 0; r < nr; r++)
        for (int k = 0; k < nc; k++) {
            me_cell(c->mat_cell[r * 4 + k], cell[r * 4 + k], sizeof cell[0]);
            int w = cells_in(cell[r * 4 + k], (int)strlen(cell[r * 4 + k]), false) * 6 * s;
            if (w > cw[k]) cw[k] = w;
        }
    int mw = 8 * s + 12 * s * (nc - 1), mh = 4 * s + nr * rh + 3 * s * (nr - 1);
    for (int k = 0; k < nc; k++) mw += cw[k];
    int x = NUM_R - mw < 40 ? NUM_R - mw : 40;
    for (int side = 0; side < 2; side++) {      /* the brackets, 1 rule s wide with 4s serifs (tbook's) */
        int xb = side ? x + mw - s : x, sx = side ? xb - 3 * s : xb;
        screen_fill(f, xb, ME_TOP, s, mh, true);
        screen_fill(f, sx, ME_TOP, 4 * s, s, true);
        screen_fill(f, sx, ME_TOP + mh - s, 4 * s, s, true);
    }
    for (int r = 0, y = ME_TOP + 2 * s; r < nr; r++, y += rh + 3 * s)
        for (int k = 0, cx = x + 4 * s; k < nc; cx += cw[k] + 12 * s, k++) {
            bool cur = r == c->mat_r && k == c->mat_k;
            if (cur) screen_fill(f, cx - 2 * s, y - s, cw[k] + 4 * s, rh + 2 * s, true);
            screen_text(f, cx, y, s, cell[r * 4 + k], !cur);
        }
    snprintf(t, sizeof t, "R%dC%d", c->mat_r + 1, c->mat_k + 1);
    screen_text(f, 2, 160, 2, t, true);
    const char *e = c->mat_cell[c->mat_r * 4 + c->mat_k];
    snprintf(t, sizeof t, "%s%s", e[0] || c->mat_typing ? e : "0", c->mat_typing ? "_" : "");
    int sc = cells_in(t, (int)strlen(t), false) * 6 * 3 <= NUM_R - 2 ? 3 : 2;
    screen_text(f, NUM_R - cells_in(t, (int)strlen(t), false) * 6 * sc, 171 - 7 * sc, sc, t, true);
}

void screen_render(const ab_calc *c, const screen_ui *ui, ls027_frame *f)
{
    composed *k = &comp;
    screen_clear(f);
    if (ui->blank) return;                      /* 068: the soft off */
    pg_draw = f;                                /* (unit 090: the page drawn as it's planned) */
    compose(c, ui, k);
    pg_draw = NULL;
    status_band(f, c, ui, k->ind);
    if (c->gr_on && ui->graph) {                /* a graph in place of the stack (unit 033) */
        draw_graph(f, c, ui);
        return;
    }
    if (k->textbook) {                          /* unit 080: the shown STU equation in 2D, in the stack's place */
        draw_textbook(f, c, ui);
        soft_band(f, ui);
        return;
    }
    if (k->table) {                             /* a table: four rows at scale 2 (unit 032) */
        draw_line(f, BOT_T, 2, &k->t, true);
        draw_line(f, BOT_Z, 2, &k->z, true);
        draw_line(f, BOT_Y, 2, &k->y, true);
        draw_line(f, BOT_X, 2, &k->x, true);
        soft_band(f, ui);
        return;
    }
    if (k->show) {                              /* SHOW: Y and X at scale 3 (18 cells hold a sign and 17
                                                   digits), T and Z at 2 */
        draw_line(f, BOT_T, 2, &k->t, true);
        draw_line(f, BOT_Z, 2, &k->z, true);
        draw_line(f, BOT_Y, 3, &k->y, true);
        draw_line(f, BOT_X, 3, &k->x, true);
        soft_band(f, ui);
        return;
    }
    if (k->eigp) {                              /* T371: an EIGVC vector page */
        draw_eig(f, c);
        soft_band(f, ui);
        return;
    }
    if (k->mated) {                             /* T371: the matrix editor */
        draw_mated(f, c);
        soft_band(f, ui);
        return;
    }
    if (k->steps) {                             /* unit 095: the status, then the page in rows of PG_CELLS at 2 */
        draw_line(f, PG_TOP + PG_PITCH, 2, &k->t, true);
        for (int r = 0, at = 0; at < k->x.n && PG_TOP + PG_PITCH * (r + 2) <= SOFT_Y; r++) {
            int n = steps_row(k->x.cp + at, k->x.n - at);
            draw_cps(f, NUM_X, PG_TOP + PG_PITCH * (r + 2) - 14, 2, k->x.cp + at, n, true);
            at += n;
            if (at < k->x.n && (k->x.cp[at] & CP_MASK) == ' ') at++;     /* (a row doesn't start with the blank) */
        }
        soft_band(f, ui);
        return;
    }
    if (k->view) {                              /* SYS's view: four lines at scale 2 */
        draw_line(f, BOT_T, 2, &k->t, true);
        draw_line(f, BOT_Z, 2, &k->z, true);
        draw_line(f, BOT_Y, 2, &k->y, true);
        draw_line(f, BOT_X, 2, &k->x, true);
        soft_band(f, ui);
        return;
    }
    if (k->page) {                              /* unit 090: STU's home, the worksheet (RPN and ALG) */
        draw_page(f, c, ui, k);
        soft_band(f, ui);
        return;
    }
    if (k->alg) {                               /* STU's ALG: no letters; the lines' own sides */
        draw_line(f, BOT_T, 2, &k->t, true);
        draw_line(f, BOT_Z, 2, &k->z, false);
        draw_line(f, BOT_Y, 2, &k->y, true);
        draw_line(f, BOT_X, 4, &k->x, k->x_left);
        soft_band(f, ui);
        return;
    }
    if (!k->eqn_screen) draw_label(f, BOT_T, "T");     /* 083: Equation mode's own screen, no letters */
    draw_line(f, BOT_T, 2, &k->t, false);
    if (!k->eqn_screen) draw_label(f, BOT_Z, "Z");
    draw_line(f, BOT_Z, 2, &k->z, false);
    if (!k->prompt && !k->eqn_screen) draw_label(f, BOT_Y, "Y");
    draw_line(f, BOT_Y, k->prompt ? 3 : 2, &k->y, k->prompt);
    if (k->xexpr && draw_xexpr(f, c)) {         /* 082: X's expression in 2D */
        soft_band(f, ui);
        return;
    }
    if (k->x_letter) draw_label(f, BOT_X, "X");     /* only when the line is X */
    draw_xline(f, BOT_X, k);
    soft_band(f, ui);
}
