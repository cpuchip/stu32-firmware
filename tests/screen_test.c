/* screen_test: layout v0 against its own description (screen.h), then the frames (unit 018
 * acceptance: "renderer frames checked in as images").
 *
 *     build/screen_test tests/frames            the checks, and every frame compared with its file
 *     build/screen_test --write tests/frames    the checks, and the frames written there
 *
 * The checks are written from screen.h's layout: where each line sits, at which scale, what the
 * status band shows; a glyph is checked cell by cell against the face's own bits, drawn here by a
 * loop of the test's own. The frames are PNG images, 400 x 240, one bit a pixel, written here with
 * no compressor (stored deflate blocks); they are reviewed by eye when first written and are
 * regression references after that. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "screen.h"
#include "tbook.h"
#include "state.h"
#include "rows.h"
#include "casim.h"              /* (T371: CASIM_MATRIX, frames 88-89's constructed pages) */

static int bad, checks;

static void expect(int ok, const char *what)
{
    checks++;
    if (!ok && bad++ < 40) printf("screen_test: %s\n", what);
}

static int px(const ls027_frame *f, int x, int y)
{
    return f->px[y][x / 8] >> (x % 8) & 1;
}

/* the glyph for cp, at scale s, with its top left at (x, y): every pixel of its 5 x 7 cells */
static int glyph_at(const ls027_frame *f, int x, int y, int s, uint32_t cp, int dark)
{
    const font_glyph *g = screen_glyph(cp);
    if (!g) return 0;
    for (int r = 0; r < 7 * s; r++)
        for (int col = 0; col < 5 * s; col++) {
            int lit = g->rows[r / s] >> (4 - col / s) & 1;
            if (x + col >= LS027_W || y + r >= LS027_H) return 0;
            if (px(f, x + col, y + r) != (lit ? dark : !dark)) return 0;
        }
    return 1;
}

/* ASCII text from (x, y) at scale s */
static int text_at(const ls027_frame *f, int x, int y, int s, const char *t, int dark)
{
    for (int i = 0; t[i]; i++)
        if (!glyph_at(f, x + i * 6 * s, y, s, (unsigned char)t[i], dark)) return 0;
    return 1;
}

/* unit 081: the row a label stands on, right-aligned in the textbook area (ending at x 396), at 2; 0 when it isn't */
static int label_row(const ls027_frame *f, const char *t)
{
    int w = 12 * (int)strlen(t) - 2;
    for (int y = 22; y < 204; y++)
        if (text_at(f, 396 - w, y, 2, t, 1)) return y;
    return 0;
}

/* the x where cp first stands on the line whose top is y, at scale s; -1 if nowhere */
static int find_glyph(const ls027_frame *f, int y, int s, uint32_t cp)
{
    for (int x = 0; x + 5 * s <= LS027_W; x++)
        if (glyph_at(f, x, y, s, cp, 1)) return x;
    return -1;
}

static int dark_in(const ls027_frame *f, int x0, int y0, int w, int h)
{
    int n = 0;
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) n += px(f, x, y);
    return n;
}

static ab_op key_op(const char *k)
{
    static const struct { const char *name; ab_op op; } K[] = {
        {".", AB_KPOINT}, {"E", AB_KE}, {"CHS", AB_KCHS}, {"BKSP", AB_KBKSP}, {"ENTER", AB_ENTER},
        {"+", AB_ADD}, {"-", AB_SUB}, {"*", AB_MUL}, {"/", AB_DIV}, {"I", AB_KI}, {"THETA", AB_KTHETA},
        {"[", AB_KVEC}, {",", AB_KCOMMA}, {"RAD", AB_RAD}, {"GRAD", AB_GRAD}, {"HEX", AB_HEX},
        {"FDISP", AB_FDISP}, {"PRGM", AB_PRGM}, {"RTA", AB_RTA}, {"SQRT", AB_SQRT}, {"EQN", AB_EQN},
        {"PI", AB_PI}, {"INV", AB_INV}, {"SQ", AB_SQ}, {"BIN", AB_BIN} /* 098 */};
    if (k[0] >= '0' && k[0] <= '9' && !k[1]) return (ab_op)(AB_K0 + k[0] - '0');
    for (size_t i = 0; i < sizeof K / sizeof K[0]; i++)
        if (strcmp(K[i].name, k) == 0) return K[i].op;
    fprintf(stderr, "screen_test: no key %s\n", k);
    exit(2);
}

/* keys separated by blanks; a run of digits is typed one digit at a time */
static void keys(ab_calc *c, const char *s)
{
    char buf[512];
    snprintf(buf, sizeof buf, "%s", s);
    for (char *k = strtok(buf, " "); k; k = strtok(NULL, " ")) {
        if (k[0] >= '0' && k[0] <= '9') {
            for (char *d = k; *d; d++) {
                char one[2] = {*d, '\0'};
                ab_do(c, key_op(one));
            }
        } else {
            ab_do(c, key_op(k));
        }
    }
}

/* the face's holes in a message; a line break counts as one, as every message is one line (#3822) */
static int holes_in(const char *m)
{
    return screen_missing(m) + (strchr(m, '\n') != NULL);
}

/* the text of program line i (1-based in the order keyed), "?" for none */
static const char *line_text(const ab_calc *c, int i)
{
    static char buf[AB_EQN_LEN + 8];
    if (ab_prog_line(c, i, NULL, buf, sizeof buf) < 0) snprintf(buf, sizeof buf, "?");
    return buf;
}

/* Unit 106 (work/drawn-text.md R3; abacus #17960): a line's drawn string against its text. As many cells in each
   (screen_cells), the cursor's cell a '_' in both, since a host places the cursor in drawn by that cell count; and the
   cells decoded from both the same, but where text has a token's ( or ) and drawn its own ⟮ or ⟯ (a combining mark is
   in its base's cell either way, so ŷ precomposed and y with its mark decode alike). Empty both, or the check fails */
static int drawn_agrees(const screen_line *l)
{
    static uint32_t a[SCREEN_TEXT_MAX], b[SCREEN_TEXT_MAX];
    int na = screen_decode(l->text, a, SCREEN_TEXT_MAX), nb = screen_decode(l->drawn, b, SCREEN_TEXT_MAX);
    if (na != nb || screen_cells(l->text) != screen_cells(l->drawn) || na != screen_cells(l->text)) return 0;
    if (l->cursor >= 0 && (l->cursor >= na || (a[l->cursor] & 0xFFFFFFu) != '_' || (b[l->cursor] & 0xFFFFFFu) != '_'))
        return 0;
    for (int i = 0; i < na; i++) {
        uint32_t x = a[i] & 0x7FFFFFFFu, y = b[i] & 0x7FFFFFFFu;
        if (x != y && !(x == '(' && y == 0x27EE) && !(x == ')' && y == 0x27EF)) return 0;
    }
    return 1;
}

static void expect_line(const ab_calc *c, int i, const char *want, const char *what)
{
    char m[256];
    const char *got = line_text(c, i);
    snprintf(m, sizeof m, "%s: line %d reads '%s', the guide '%s'", what, i + 1, got, want);
    expect(strcmp(got, want) == 0, m);
}

/* ---- the frames ---- */

static void be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static int png_chunk(FILE *o, const char *type, const uint8_t *data, size_t n)
{
    static uint8_t buf[4 + 16384];
    uint8_t len[4], crc[4];
    if (n > sizeof buf - 4) return 0;
    memcpy(buf, type, 4);
    if (n) memcpy(buf + 4, data, n);
    be32(len, (uint32_t)n);
    be32(crc, ab_crc32(buf, 4 + n));
    return fwrite(len, 1, 4, o) == 4 && fwrite(buf, 1, 4 + n, o) == 4 + n && fwrite(crc, 1, 4, o) == 4;
}

/* The frame as a PNG: greyscale, one bit a pixel (1 white), each row filter 0, the image data a
   zlib stream of one stored deflate block, so no compressor is needed and the bytes are fixed. */
static int write_png(const char *path, const ls027_frame *f)
{
    enum { ROW = 1 + LS027_ROW_BYTES, RAW = ROW * LS027_H };
    static uint8_t z[2 + 5 + RAW + 4];
    uint8_t hdr[13] = {0};
    uint32_t a = 1, b = 0;
    be32(hdr, LS027_W);
    be32(hdr + 4, LS027_H);
    hdr[8] = 1;                                 /* bit depth; colour type 0, the rest 0 */
    z[0] = 0x78;                                /* zlib: deflate, 32K window, no dictionary */
    z[1] = 0x01;
    z[2] = 0x01;                                /* the final block, stored */
    z[3] = (uint8_t)(RAW & 0xFF);
    z[4] = (uint8_t)(RAW >> 8);
    z[5] = (uint8_t)~z[3];
    z[6] = (uint8_t)~z[4];
    for (int y = 0; y < LS027_H; y++) {
        uint8_t *r = z + 7 + y * ROW;
        r[0] = 0;
        for (int i = 0; i < LS027_ROW_BYTES; i++) {     /* the leftmost pixel in the top bit */
            uint8_t v = f->px[y][i], o = 0;
            for (int k = 0; k < 8; k++) o |= (uint8_t)((~v >> k & 1) << (7 - k));
            r[1 + i] = o;
        }
    }
    for (int i = 0; i < RAW; i++) {             /* Adler-32 of the raw rows */
        a = (a + z[7 + i]) % 65521;
        b = (b + a) % 65521;
    }
    be32(z + 7 + RAW, b << 16 | a);
    FILE *o = fopen(path, "wb");
    if (!o) return 0;
    int ok = fwrite("\x89PNG\r\n\x1a\n", 1, 8, o) == 8 && png_chunk(o, "IHDR", hdr, sizeof hdr) &&
             png_chunk(o, "IDAT", z, sizeof z) && png_chunk(o, "IEND", NULL, 0);
    return fclose(o) == 0 && ok;
}

static int same_file(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    int same = fa && fb;
    while (same) {
        int ca = fgetc(fa), cb = fgetc(fb);
        if (ca != cb) same = 0;
        if (ca == EOF || cb == EOF) break;
    }
    if (fa) fclose(fa);
    if (fb) fclose(fb);
    return same;
}

static int frames, frames_ok;
static const char *frame_dir;
static int writing;

static void frame(const char *name, const ab_calc *c, const screen_ui *ui)
{
    static ls027_frame f;
    char mine[256], ref[256];
    screen_render(c, ui, &f);
    snprintf(mine, sizeof mine, "build/frames/%s.png", name);
    snprintf(ref, sizeof ref, "%s/%s.png", frame_dir, name);
    frames++;
    if (!write_png(mine, &f)) {
        printf("screen_test: cannot write %s\n", mine);
        return;
    }
    if (writing) {
        frames_ok += write_png(ref, &f);
    } else if (same_file(mine, ref)) {
        frames_ok++;
    } else {
        printf("screen_test: frame %s differs from %s\n", name, ref);
    }
}

#define TB_CRC_22 0x43FC116CUL    /* unit 080: 22-tb-stu3's rows 21-205, the frame looked at before it was kept (tally #10916); 081: a wheel now,
                                     re-pinned (080's was 9A4A7D8C) */

/* Unit 098 (work/level-op-export.md, abacus #14703): screen_page's levelop judged against screen_render's pixels, apart
   from screen.c's level_op_text. The place is this test's own: x 22 (NUM_X + 2), 14 rows ending at the level's bottom,
   scale 2. want[i] (X, Y, Z, T) the op expected, "" none. A named op must be there pixel for pixel, as screen_text draws
   it alone on a blank frame, with the 12 columns after it blank; a level with none, where room has its bit, must have
   its first two cells blank there (an op drawn but not told) */
static void level_ops(const ab_calc *c, const char *name, const char *const want[4], int room)
{
    static ls027_frame f, g;
    static screen_page pg;
    screen_ui ui;
    int bot[4];
    char m[160];
    screen_ui_default(&ui);
    screen_render(c, &ui, &f);
    screen_lines(c, &ui, &pg);
    screen_level_bottoms(c, bot);
    for (int i = 0; i < 4; i++) {
        const char *op = pg.levelop[i];
        snprintf(m, sizeof m, "098 %s: level %c's op '%s', expected '%s'", name, "XYZT"[i], op, want[i]);
        expect(!strcmp(op, want[i]), m);
        if (bot[i] < 0) {
            snprintf(m, sizeof m, "098 %s: level %c not drawn, no op told", name, "XYZT"[i]);
            expect(!op[0], m);
            continue;
        }
        if (op[0]) {
            int w = screen_cells(op) * 12 - 2, same = 1;
            screen_clear(&g);
            screen_text(&g, 22, bot[i] - 14, 2, op, true);
            for (int y = bot[i] - 14; y < bot[i]; y++)
                for (int x = 22; x < 22 + w; x++) same &= px(&f, x, y) == px(&g, x, y);
            snprintf(m, sizeof m, "098 %s: level %c's '%s' drawn as told, the 12 columns after it blank", name, "XYZT"[i], op);
            expect(same && dark_in(&f, 22, bot[i] - 14, w, 14) > 0 && dark_in(&f, 22 + w, bot[i] - 14, 12, 14) == 0, m);
        } else if (room & (1 << i)) {
            snprintf(m, sizeof m, "098 %s: level %c, no op told, none drawn", name, "XYZT"[i]);
            expect(dark_in(&f, 22, bot[i] - 14, 22, 14) == 0, m);
        }
    }
}

int main(int argc, char **argv)
{
    static ab_calc c;
    static ls027_frame f;
    screen_ui ui;
    if (argc == 3 && strcmp(argv[1], "--write") == 0) {
        writing = 1;
        frame_dir = argv[2];
    } else if (argc == 2) {
        frame_dir = argv[1];
    } else {
        fprintf(stderr, "usage: screen_test [--write] DIR\n");
        return 2;
    }

    /* the face: ascending code points (the binary search), each glyph lit but the blank, none a
       copy of another but the minus sign of the hyphen */
    for (int i = 0; i < FONT5X7_COUNT; i++) {
        int lit = 0;
        for (int r = 0; r < 7; r++) lit |= FONT5X7[i].rows[r] & ~0x1F ? 0x100 : FONT5X7[i].rows[r];
        expect(lit < 0x100, "a glyph row wider than five columns");
        expect(i == 0 || FONT5X7[i].cp > FONT5X7[i - 1].cp, "glyphs not ascending");
        expect((lit != 0) == (FONT5X7[i].cp != ' '), "a glyph blank, or the blank lit");
        for (int j = 0; j < i; j++) {
            int same = memcmp(FONT5X7[i].rows, FONT5X7[j].rows, 7) == 0;
            int alias = FONT5X7[j].cp == '-' && FONT5X7[i].cp == 0x2212;
            expect(!same || alias, "two glyphs alike");
        }
        expect(screen_glyph(FONT5X7[i].cp) == &FONT5X7[i], "a glyph not found by its code point");
    }
    /* the characters a number is written with differ by 3 pixels at least, so none reads as another
       (a theta that differed from 8 by two corners did) */
    {
        static const uint32_t NUM[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D',
                                       'E', 'F', 'h', 'o', 'b', 'd', 'i', '.', ',', '-', '/', '[', ']',
                                       0x03B8, 0x25B2, 0x25BC, 0x2026};
        int n = (int)(sizeof NUM / sizeof NUM[0]);
        for (int i = 0; i < n; i++)
            for (int j = 0; j < i; j++) {
                const font_glyph *a = screen_glyph(NUM[i]), *b = screen_glyph(NUM[j]);
                int d = 0;
                for (int r = 0; a && b && r < 7; r++)
                    for (uint8_t v = (uint8_t)(a->rows[r] ^ b->rows[r]); v; v &= (uint8_t)(v - 1)) d++;
                char what[80];
                snprintf(what, sizeof what, "U+%04X and U+%04X differ by %d pixels", (unsigned)NUM[i],
                         (unsigned)NUM[j], d);
                expect(a && b && d >= 3, what);
            }
    }
    /* unit 105 (work/token-parentheses.md; abacus #17900 R4: the face check pins where %LOOK's difference is): the
       indirect tokens' own pair, ⟮ and ⟯, shares no dot with ( and ), and each is lit in the column against the letter
       (⟮'s column 4, bit 0; ⟯'s column 0, bit 4), where no plain parenthesis is: tighter, and of its own */
    {
        const font_glyph *o = screen_glyph(0x27EE), *e = screen_glyph(0x27EF), *po = screen_glyph('('),
                         *pe = screen_glyph(')');
        int shared = 0, inner = 0, plain_inner = 0;
        for (int r = 0; o && e && po && pe && r < 7; r++) {
            shared |= (o->rows[r] & po->rows[r]) | (e->rows[r] & pe->rows[r]);
            inner |= (o->rows[r] & 0x01 ? 1 : 0) | (e->rows[r] & 0x10 ? 2 : 0);
            plain_inner |= (po->rows[r] & 0x01) | (pe->rows[r] & 0x10);
        }
        expect(o && e && po && pe && !shared && inner == 3 && !plain_inner,
               "105: the tokens' pair shares no dot with ( ), and is lit against the letter where ( ) aren't");
    }
    expect(screen_glyph(0x4E00) == NULL && screen_glyph(0) == NULL, "a glyph found that is not drawn");
    /* what the core's formatter and the layout write */
    expect(screen_missing("0123456789ABCDEF.,-+E i[]/:?=()_ !^#%x") == 0, "the formatter's characters");
    expect(screen_missing("GOLD BLUE RAD GRAD HEX OCT BIN PRGM TOP EQN LIST \xe2\x96\xb2\xe2\x96\xbc\xe2\x80\xa6") == 0,
           "the layout's own words");
    expect(screen_missing("\xce\xb8\xce\xa3\xc2\xb2\xe2\x88\xab\xcb\xa3\xe2\x88\x9a\xcf\x80\xc3\xb7\xc3\x97") == 0,
           "theta, sigma, squared, integral, superscript x, root, pi, divide, times");
    /* UTF-8: code points counted, a malformed byte taken alone */
    expect(screen_cells("a\xce\xb8\xe2\x88\xab") == 3, "UTF-8 counted by code point");
    expect(screen_cells("x\xcc\x84w y\xcc\x82") == 4, "a combining mark takes no cell");
    screen_clear(&f);
    screen_text(&f, 10, 10, 1, "y\xcc\x82", 1);
    expect(dark_in(&f, 10, 9, 5, 2) > 0 && dark_in(&f, 10, 11, 5, 1) == 0,
           "y-hat: the hat one row above the glyph's rows, a clear row before the y");
    {
        /* the y itself is unchanged under its hat: its rows 2..6 as the face draws them */
        const font_glyph *gy = screen_glyph('y');
        int same = gy != NULL;
        for (int r = 2; gy && r < 7; r++)
            for (int col = 0; col < 5; col++)
                if (px(&f, 10 + col, 10 + r) != (gy->rows[r] >> (4 - col) & 1)) same = 0;
        expect(same, "y-hat: the y's own rows unchanged");
    }
    expect(screen_cells("\xce" "A") == 2, "a broken sequence: its lead byte alone");
    expect(screen_missing("\xe4\xb8\x80") == 1, "a code point the face lacks");

    /* every message the core can show is in the face: each status's, and the specific texts over
       every op, argument form, X sign and the SOLVE or integral running */
    long holes = 0;
    int wide = 0;
    for (int st = 0; st <= ABN_STATUS_LAST; st++) {
        const char *m = ab_status_message((abn_status)st);
        if (m) holes += holes_in(m);
        /* unit 056 (#5630 rule 3): each status's message is shown whole on X's line, at scale 3 or larger (20 cells,
           the rule the clipping checks below show) */
        if (m && screen_cells(m) > 20) {
            wide++;
            printf("screen_test: message %d \"%s\" is %d cells, past 20\n", st, m, screen_cells(m));
        }
    }
    expect(wide == 0, "a status message past 20 cells (not whole at scale 3)");
    {
        static const int ARGS[] = {0, AB_VAR_IND_I, AB_VAR_IND_J, AB_TGT_IND_I, AB_TGT_IND_J};
        static const char *const XS[] = {"-2", "0", "2"};
        static const int ACT[] = {0, AB_SOLVE, AB_INTEG};
        ab_init(&c);
        c.msg = true;
        for (int st = 1; st <= ABN_STATUS_LAST; st++)
            for (int op = 0; op <= AB_OP_LAST; op++)
                for (int a = 0; a < 5; a++)
                    for (int xs = 0; xs < 3; xs++)
                        for (int ac = 0; ac < 3; ac++) {
                            c.err_status = (abn_status)st;
                            c.err_op = op;
                            c.err_arg = ARGS[a];
                            c.err_active = ACT[ac];
                            c.err_x.kind = AB_REAL;
                            abn_from_text(&c.err_x.re, XS[xs]);
                            const char *m = ab_error_message(&c);
                            if (m) holes += holes_in(m);
                        }
        for (int op = 0; op <= AB_OP_LAST; op++) {
            const char *m = ab_busy_message((ab_op)op);
            if (m) holes += holes_in(m);
        }
    }
    expect(holes == 0, "a message with a character the face lacks");

    /* clipping: drawing off the frame touches nothing and does not fault (ASan watches) */
    screen_clear(&f);
    screen_text(&f, -40, -20, 4, "88", 1);
    screen_text(&f, 390, 230, 4, "88", 1);
    screen_fill(&f, -10, -10, 5, 5, 1);
    expect(dark_in(&f, 0, 0, LS027_W, LS027_H) == dark_in(&f, 0, 0, 8, 8) + dark_in(&f, 390, 230, 10, 10),
           "a clipped draw left pixels away from its corner");

    /* ---- the layout (screen.h) ---- */
    screen_ui_default(&ui);
    ab_init(&c);
    screen_render(&c, &ui, &f);
    expect(dark_in(&f, 0, 19, LS027_W, 2) == 2 * LS027_W, "the rule under the status band");
    expect(text_at(&f, 338, 2, 2, "33", 1), "the mode: 33, the default (unit 017 rule 1)");
    expect(dark_in(&f, 0, 0, 338, 18) == 0 && dark_in(&f, 360, 0, 6, 18) == 0,
           "a fresh calculator's status band shows nothing but the mode and the battery");
    expect(dark_in(&f, 366, 2, 33, 14) > 0, "the battery outline");
    expect(glyph_at(&f, 378, 5, 1, '?', 1), "the battery not read: a question mark in it");
    /* X: 0 at scale 4, right aligned to 398, its bottom at 156; its letter at scale 2 */
    expect(glyph_at(&f, 378, 128, 4, '0', 1), "X = 0 at scale 4, right aligned");
    expect(text_at(&f, 2, 142, 2, "X", 1), "the X letter");
    expect(glyph_at(&f, 388, 38, 2, '0', 1) && glyph_at(&f, 388, 66, 2, '0', 1) && glyph_at(&f, 388, 94, 2, '0', 1),
           "T, Z, Y = 0 at scale 2, right aligned");
    expect(text_at(&f, 2, 38, 2, "T", 1) && text_at(&f, 2, 66, 2, "Z", 1) && text_at(&f, 2, 94, 2, "Y", 1),
           "the T, Z, Y letters");
    expect(dark_in(&f, 0, 157, LS027_W, LS027_H - 157) == 0, "no soft labels: the bottom empty");

    /* the number being typed: left at 20, with its cursor */
    keys(&c, "12");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "12_", 1), "typing 12: '12_' at scale 4 from x = 20");
    keys(&c, ". 5 E CHS 3");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "12.5E-3_", 1), "the point, E and the exponent's sign as typed");
    ui.radix = ',';
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "12,5E-3_", 1), "the device's radix mark in the entry");
    ui.radix = '.';
    keys(&c, "ENTER");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 398 - (6 * 24 - 4), 128, 4, "0.0125", 1), "the entry ended: X in ALL, right aligned");
    ab_do(&c, AB_ENGR);                         /* unit 041 C (B4): ALL's 0.0125 is E0, three digits: ENG→ E-3 */
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 398 - (7 * 24 - 4), 128, 4, "12.5E-3", 1), "041 C: ENG\xe2\x86\x92's view on X's line");
    ui.radix = ',';
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 398 - (7 * 24 - 4), 128, 4, "12,5E-3", 1), "041 C: the view with the device's radix mark");
    ui.radix = '.';
    ab_do(&c, AB_ENTER);
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 398 - (6 * 24 - 4), 128, 4, "0.0125", 1), "041 C: the next key: X in ALL again");

    /* 20 cells take scale 3, 25 scale 2, and 40 a window */
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "1234567890123456789");          /* 19 digits and the cursor */
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 135, 3, "1234567890123456789_", 1), "20 cells at scale 3");
    keys(&c, "01234");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 142, 2, "123456789012345678901234_", 1), "25 cells at scale 2");
    keys(&c, "I 123456789012345");                /* 24 + 1 + 15 + the cursor: 41 cells */
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 20, 142, 2, 0x2026, 1), "a line past 31 cells: the cut start marked");
    expect(text_at(&f, 20 + 30 * 12, 142, 2, "_", 1), "the window ends at the cursor");
    expect(text_at(&f, 20 + 15 * 12, 142, 2, "123456789012345", 1), "the window's last digits");

    /* unit 079: SOLVE's report as drawn, casim's line put in place (tests/079-soroban.txt makes it through casim):
       the largest count's row is 31 cells, whole, with no ellipsis; PARTIAL's note on the row under its status */
    ab_init(&c);
    snprintf(c.cas_rep, sizeof c.cas_rep, "%s", "SOLVED, 10 CPLX: X=-SQRT(2); X=SQRT(2)");
    c.cas_row = 0;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 142, 2, "SOLVED, 10 CPLX ROOTS NOT SHOWN", 1) && find_glyph(&f, 142, 2, 0x2026) < 0,
           "079: SOLVED, 10 CPLX ROOTS NOT SHOWN, all 31 cells, no ellipsis");
    snprintf(c.cas_rep, sizeof c.cas_rep, "%s", "PARTIAL, DEGREE 3 LEFT, 2 CPLX: X=3");
    c.cas_row = 1;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 94, 2, "PARTIAL, DEGREE 3 LEFT", 1) && text_at(&f, 20, 142, 2, "2 CPLX ROOTS NOT SHOWN", 1),
           "079: PARTIAL's status on Y, its note on X under it");
    c.cas_rep[0] = '\0';

    /* the status band */
    ab_init(&c);
    keys(&c, "RAD HEX PRGM");
    ui.shift = 1;
    ui.battery = 50;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 72, 2, 2, "RAD", 1), "RAD at 72 (unit 027: after the clock)");
    {
        /* unit 027: the clock at the left, its a/p half size after it; the shift held covers it */
        screen_ui u2 = ui;
        u2.shift = 0;
        snprintf(u2.clock, sizeof u2.clock, "12:59");
        u2.ampm = 'p';
        screen_render(&c, &u2, &f);
        expect(text_at(&f, 3, 2, 2, "12:59", 1) && glyph_at(&f, 63, 9, 1, 'p', 1), "the clock 12:59 p at the left");
        u2.shift = 1;
        screen_render(&c, &u2, &f);
        expect(text_at(&f, 3, 2, 2, "GOLD", 0) && !text_at(&f, 3, 2, 2, "12:59", 1), "the shift held covers the clock");
        u2.shift = 0;
        u2.view[0] = "BATT 87%";
        u2.view[3] = "3.92 V";
        screen_render(&c, &u2, &f);
        {
            int bx = find_glyph(&f, 52 - 14, 2, 'B');      /* the T line's row (its bottom at 52) */
            expect(bx >= 0 && text_at(&f, bx, 52 - 14, 2, "BATT 87%", 1), "a SYS view's first line at scale 2, in T's row");
        }
        screen_page pv;
        screen_lines(&c, &u2, &pv);
        expect(!strcmp(pv.t.text, "BATT 87%") && pv.t.left && !pv.t.label && !strcmp(pv.x.text, "3.92 V") && !pv.x.label &&
                   !strncmp(pv.status.text, "12:59", 5),
               "screen_lines: the view's lines, no letters; the status text starts with the clock");
        screen_render(&c, &ui, &f);
    }
    expect(text_at(&f, 124, 2, 2, "HEX", 1), "HEX at 124");
    expect(text_at(&f, 164, 2, 2, "PRGM", 1), "PRGM at 164");
    expect(text_at(&f, 3, 2, 2, "GOLD", 0), "the gold shift: GOLD light on dark");
    expect(dark_in(&f, 0, 0, 2, 18) == 36 && dark_in(&f, 50, 0, 2, 18) == 36, "the shift's box, 52 wide");
    expect(dark_in(&f, 368, 4, 13, 10) == 130 && dark_in(&f, 381, 4, 13, 10) == 0, "half charged: 13 of 26 columns");
    expect(text_at(&f, 20, 128, 4, "PRGM TOP", 1), "program entry at the top: PRGM TOP");
    ui.shift = 2;
    ui.charging = true;
    keys(&c, "PRGM GRAD");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 3, 2, 2, "BLUE", 0), "the blue shift");
    expect(text_at(&f, 72, 2, 2, "GRAD", 1), "GRAD at 72");
    {
        /* 50 % charged: the plus at 378..382 light where the charge is (to 380), dark past it */
        const font_glyph *g = screen_glyph('+');
        int ok = g != NULL;
        for (int r = 0; g && r < 7; r++)
            for (int col = 0; col < 5; col++) {
                int lit = g->rows[r] >> (4 - col) & 1, x = 378 + col, y = 5 + r;
                int under = x <= 380 && y >= 4 && y <= 13;
                if (px(&f, x, y) != (lit ? !under : under)) ok = 0;
            }
        expect(ok, "charging: a plus over the battery, inverted over the charge");
    }
    expect(dark_in(&f, 164, 2, 48, 14) == 0, "program entry off: no PRGM");
    screen_ui_default(&ui);

    /* a message takes X, left at 20; the stack stays */
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* Y's 1 one glyph wide, in ALL (a new calculator shows FIX 4, unit 067) */
    keys(&c, "1 ENTER 0 /");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "DIVIDE BY 0", 1), "DIVIDE BY 0 in the X line");
    expect(glyph_at(&f, 388, 94, 2, '1', 1), "Y = 1 still shown");
    /* the op running takes X before all else */
    ui.busy = AB_SOLVE;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "SOLVING", 1), "SOLVING while a SOLVE runs");
    screen_ui_default(&ui);

    /* an op waiting for its argument takes X, after the op running and before a message */
    ab_init(&c);
    keys(&c, "1 ENTER 0 /");
    ui.prompt = "STO _";
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "STO _", 1), "a prompt: 'STO _' in the X line, before the message");
    expect(dark_in(&f, 2, 142, 10, 14) == 0, "a prompt: no X letter");
    ui.busy = AB_XEQ;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "RUNNING", 1), "the op running comes before a prompt");
    screen_ui_default(&ui);

    /* unit 056: while a bound of ∫AB is typed, Y says which, as a prompt ("∫X FROM", then "∫X TO"), and the bound is
       on X; a cancel takes the label away */
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
    ab_eqn_add(&c, "X^2");
    ab_do_arg(&c, AB_CASDEF, 23);
    ab_do(&c, AB_K1);
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 38, 87, 3, "X FROM", 1) && dark_in(&f, 20, 87, 18, 21) > 0,
           "∫AB: '∫X FROM' on Y while the lower bound is typed (∫ in the first cell)");
    ab_do(&c, AB_ENTER);
    ab_do(&c, AB_K2);
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 38, 87, 3, "X TO", 1) && dark_in(&f, 20, 87, 18, 21) > 0, "∫AB: '∫X TO' while the upper bound is typed");
    ab_do(&c, AB_CANCEL);
    screen_render(&c, &ui, &f);
    expect(!text_at(&f, 38, 87, 3, "X TO", 1), "∫AB cancelled: no label left");

    /* unit 057: QUOT's g typed shows "÷ BY" on Y; a label shows above its equation on Y ("QUOTIENT"), +C beside */
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
    ab_eqn_add(&c, "X^2-1");
    ab_do_arg(&c, AB_CASQUOT, 23);
    ab_do(&c, AB_K2);
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 56, 87, 3, "BY", 1) && dark_in(&f, 20, 87, 18, 21) > 0, "QUOT: '÷ BY' on Y while g is typed");
    ab_do(&c, AB_ENTER);
    screen_render(&c, &ui, &f);
    expect(label_row(&f, "QUOTIENT") > 0, "QUOT: its q shown with QUOTIENT above it");   /* unit 080: in STU, in the area at
                                                   2 (screen_lines keeps it on Y); 081: right-aligned above the centre */
    ab_do(&c, AB_SST);
    screen_render(&c, &ui, &f);
    expect(label_row(&f, "REMAINDER") > 0, "QUOT: r with REMAINDER above it");
    {   /* tally #5786, abacus #5789: the page says a label is a label, and an error an error: two kinds */
        screen_page pg;
        screen_lines(&c, &ui, &pg);
        expect(pg.y.kind == SCREEN_LABEL && !strcmp(pg.y.text, "REMAINDER"), "a label on Y: SCREEN_LABEL");
        ab_do_arg(&c, AB_CASQUOT, 23);
        ab_do(&c, AB_K0);
        ab_do(&c, AB_ENTER);                    /* r by 0: UNDEFINED */
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "UNDEFINED") && pg.y.kind != SCREEN_LABEL,
               "an error: SCREEN_MESSAGE on X, no label kind");
    }

    /* a prompt takes Y, at scale 3, with no letter */
    ab_init(&c);
    c.stop = AB_STOP_INPUT;
    c.stop_var = 1;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 87, 3, "B?", 1), "INPUT B: 'B?' in the Y line at scale 3");
    expect(dark_in(&f, 2, 94, 10, 14) == 0, "a prompt: no Y letter");
    c.stop_var = 26;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 87, 3, "i?", 1), "INPUT i: 'i?' (unit 025)");
    c.var[26] = c.x;
    c.stop = AB_STOP_VIEW;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 87, 3, "i=0", 1), "VIEW i: 'i=0' (unit 025)");

    /* the soft keys: a box over each key, the label centred */
    ab_init(&c);
    ui.soft[0] = "SOLVE";
    ui.soft[2] = "x";
    screen_render(&c, &ui, &f);
    expect(dark_in(&f, 2, 206, 64, 1) == 64 && dark_in(&f, 2, 235, 64, 1) == 64, "the first key's box");
    expect(text_at(&f, 2 + 3, 214, 2, "SOLVE", 1), "SOLVE centred in its box");
    expect(glyph_at(&f, 134 + 27, 214, 2, 'x', 1), "a one-cell label centred");
    expect(dark_in(&f, 68, 206, 64, 30) == 0, "an empty soft key: nothing drawn");
    /* a label marked as the setting in effect (unit 019: MODE) is drawn inverted */
    ui.soft_on[2] = true;
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 134 + 27, 214, 2, 'x', 0) && dark_in(&f, 134, 206, 64, 30) > 64 * 30 - 100,
           "a marked label: light on a dark box");
    expect(text_at(&f, 2 + 3, 214, 2, "SOLVE", 1), "an unmarked label beside it unchanged");
    /* a label that opens a submenu has its box marked (abacus #3958: in place of a trailing arrow) */
    ui.soft_on[2] = false;
    ui.soft_sub[2] = true;
    screen_render(&c, &ui, &f);
    int sub = dark_in(&f, 134, 206, 64, 30);
    ui.soft_sub[2] = false;
    screen_render(&c, &ui, &f);
    expect(sub > dark_in(&f, 134, 206, 64, 30) + 20 && glyph_at(&f, 134 + 27, 214, 2, 'x', 1),
           "a submenu's box is marked, its label as before");
    screen_ui_default(&ui);

    /* the gaps a first mutation sweep showed */
    ab_init(&c);
    keys(&c, "1 2 CHS");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "-12_", 1), "a negative number being typed: its sign first");
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);
    keys(&c, "E 3 ENTER");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 338, 2, 2, "35", 1), "the 35 mode shown");
    expect(text_at(&f, 20, 128, 4, "SYNTAX ERROR", 1), "35 mode, E 3 ENTER: SYNTAX ERROR, one line (#3822)");
    expect(dark_in(&f, 2, 142, 10, 14) == 0, "a message: no X letter");
    keys(&c, "ENTER");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "_E3", 1), "after the message: the cursor before the E (unit 017 rule 3)");
    ab_init(&c);
    for (int q = 0; q < c.eqn_count; q++)
        if (c.eqn[q][0] == '\x01') c.eqn_cur = q;
    c.eqn_mode = true;
    {
        long before = screen_missed;
        screen_render(&c, &ui, &f);
        expect(screen_missed == before, "a built-in solver: its mark not drawn");
        int len = screen_cells(c.eqn[c.eqn_cur] + 1);
        int sc = len <= 15 ? 4 : len <= 21 ? 3 : 2;
        expect(glyph_at(&f, 20, 156 - 7 * sc, sc, (unsigned char)c.eqn[c.eqn_cur][1], 1), "a built-in: its name from x = 20");
        expect(text_at(&f, 216, 2, 2, "EQN", 1), "Equation mode: EQN at 216");
        screen_text(&f, 0, 0, 1, "\xe4\xb8\x80", 1);
        expect(screen_missed == before + 1, "a hollow box counted");
    }
    ab_init(&c);
    keys(&c, "FDISP 2 ENTER 3 /");
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 255, 2, 2, 0x25B2, 1), "2/3 shown above its 34 digits: up");
    ab_do_arg(&c, AB_SF, 8);
    ab_do_arg(&c, AB_SF, 9);
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 398 - (11 * 24 - 4), 128, 4, "0 2730/4095", 1), "flags 8 and 9: the fixed denominator 4095");
    ab_init(&c);
    keys(&c, "FDISP 1 ENTER 3 /");
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 255, 2, 2, 0x25BC, 1), "1/3 shown below its 34 digits: down");
    ab_init(&c);
    ab_do_arg(&c, AB_SF, 1);
    ab_do_arg(&c, AB_SF, 3);
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 280, 2, 2, '1', 1) && glyph_at(&f, 304, 2, 2, '3', 1), "flags 1 and 3 at their places");
    expect(dark_in(&f, 268, 2, 10, 14) == 0 && dark_in(&f, 292, 2, 10, 14) == 0 && dark_in(&f, 316, 2, 10, 14) == 0,
           "flags 0, 2, 4 clear: nothing");
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "[ 4 , 5");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "[4,5_]", 1), "a vector being typed, closed after the cursor");
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "3 I 4 ENTER RTA");
    screen_render(&c, &ui, &f);
    expect(find_glyph(&f, 156 - 28, 4, 0x03B8) > 0 || find_glyph(&f, 156 - 21, 3, 0x03B8) > 0, "polar: theta in X");
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "[ 1 E CHS 300 , 2 E CHS 300 , 3 E CHS 300 ENTER");
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 388, 142, 2, ']', 1), "a vector too wide at 21 cells: the wide form at scale 2");
    ab_init(&c);
    c.eqn_mode = true;
    c.eqn_typing = true;
    snprintf(c.ebuf, sizeof c.ebuf, "\xe2\x88\x9a(A+B)");
    c.ecur = 4;
    screen_render(&c, &ui, &f);
    expect(glyph_at(&f, 20 + 2 * 24, 128, 4, '_', 1) && glyph_at(&f, 20 + 3 * 24, 128, 4, 'A', 1),
           "an equation being typed: the cursor at its byte offset");
    ab_init(&c);
    keys(&c, "7");
    ab_do_arg(&c, AB_STO, 2);
    c.stop = AB_STOP_VIEW;
    c.stop_var = 2;
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 87, 3, "C=7", 1), "VIEW C: 'C=7' in the Y line");
    ui.battery = 100;
    screen_render(&c, &ui, &f);
    expect(dark_in(&f, 368, 4, 26, 10) == 260, "full: all 26 columns");
    ui.battery = 0;
    screen_render(&c, &ui, &f);
    expect(dark_in(&f, 368, 4, 26, 10) == 0, "empty: none");
    screen_ui_default(&ui);

    /* ---- program lines as program entry lists them (UG Appendix G, ch.13-14 listings) ---- */
    ab_init(&c);
    keys(&c, "PRGM");
    ab_do_arg(&c, AB_LBL, 0);
    ab_do(&c, AB_SQ);
    ab_do(&c, AB_PI);
    ab_do(&c, AB_MUL);
    ab_do(&c, AB_RTN);
    expect(c.prog_len == 5, "13-8's area program keyed: five lines");
    expect_line(&c, 0, "LBL A \xc2\xb7" "33", "13-8, the label stamped with its mode (unit 025)");
    expect_line(&c, 1, "x\xc2\xb2", "13-8");
    expect_line(&c, 2, "\xcf\x80", "13-8");
    expect_line(&c, 3, "\xc3\x97", "13-8");
    expect_line(&c, 4, "RTN", "13-8");
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "A005 RTN", 1), "PRGM: the pointer's address and its line");
    c.pc = 0;                                   /* on the LBL line: its mode drawn after a raised dot */
    screen_render(&c, &ui, &f);
    {
        int dot = find_glyph(&f, 128, 4, 0xB7);
        expect(dot > 0 && text_at(&f, dot + 24, 128, 4, "33", 1), "the LBL line draws its mode: \xc2\xb7" "33");
    }
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, 35);   /* the 35s guide's listings: XEQ and GTO to line numbers (unit 041 A, rule 3.2) */
    keys(&c, "PRGM");
    ab_do_arg(&c, AB_LBL, 'Q' - 'A');
    ab_do_arg(&c, AB_INPUT, 'R' - 'A');
    ab_do_arg(&c, AB_STOADD, 'X' - 'A');
    ab_do_arg(&c, AB_RCLSUB, 'B' - 'A');
    ab_do_arg(&c, AB_FS, 0);
    ab_do_arg(&c, AB_TEST, AB_TEST_LT);
    ab_do(&c, AB_SQRT);
    ab_do_arg(&c, AB_VIEW, 'X' - 'A');
    ab_do_arg(&c, AB_DSE, 'A' - 'A');
    ab_do_arg(&c, AB_XEQ, ('Q' - 'A') * 1000 + 1);
    ab_do_arg(&c, AB_GTO, ('Q' - 'A') * 1000 + 4);
    ab_do(&c, AB_BIN);
    expect_line(&c, 1, "INPUT R", "13-13");
    expect_line(&c, 2, "STO+ X", "14-8 (T010)");
    expect_line(&c, 3, "RCL- B", "14-17");
    expect_line(&c, 4, "FS? 0", "14-13");
    expect_line(&c, 5, "x<y?", "14-8");
    expect_line(&c, 6, "\xe2\x88\x9ax", "14-3");
    expect_line(&c, 7, "VIEW X", "13-17");
    expect_line(&c, 8, "DSE A", "14-17");
    expect_line(&c, 9, "XEQ Q001", "14-3");
    expect_line(&c, 10, "GTO Q004", "14-5");
    expect_line(&c, 11, "BIN", "13-25");
    /* a typed number in the base shown: 10 with DEC set, 10b with BIN set (13-25) */
    ab_init(&c);
    keys(&c, "PRGM 1 0 ENTER");
    expect_line(&c, 0, "10", "13-25, DEC");
    ab_init(&c);
    ab_do(&c, AB_BIN);                          /* BIN set, then program entry: BIN, 10 */
    keys(&c, "PRGM");
    ab_do(&c, AB_BIN);
    keys(&c, "1 0 ENTER");
    expect_line(&c, 1, "10b", "13-25, BIN");
    /* (I) and (J) as arguments, an equation line (13-9: C004 is pi*R^2*H), a typed number as typed
       under FIX 4 (14-19 lists 1.01) */
    ab_init(&c);
    ab_memory_clear(&c);                        /* FIX 4 */
    ab_do_arg(&c, AB_MODEL, 35);                /* the 35s guide's (I) and (J) (unit 025) */
    keys(&c, "PRGM");
    ab_do_arg(&c, AB_LBL, 'C' - 'A');
    ab_do_arg(&c, AB_STO, AB_VAR_IND_I);
    ab_do_arg(&c, AB_RCLMUL, AB_VAR_IND_J);
    ab_do_arg(&c, AB_XEQ, AB_TGT_IND_I);
    ab_eqn_add(&c, "\xcf\x80\xc3\x97R^2\xc3\x97H");
    keys(&c, "1 . 0 1 ENTER");
    expect_line(&c, 1, "STO (I)", "14-21");
    expect_line(&c, 2, "RCL\xc3\x97 (J)", "14-21");
    expect_line(&c, 3, "XEQ (I)", "14-21");
    expect_line(&c, 4, "\xcf\x80\xc3\x97R^2\xc3\x97H", "13-9");
    expect_line(&c, 6, "ENTER", "the ENTER that ended the number");
    ab_do(&c, AB_BST);                          /* the pointer back on the number */
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "C006 1.01", 1) && dark_in(&f, 20 + 9 * 24, 128, LS027_W - 20 - 9 * 24, 28) == 0,
           "14-19: a typed number lists as typed under FIX 4 (1.01, nothing after)");
    ui.radix = ',';
    screen_render(&c, &ui, &f);
    expect(text_at(&f, 20, 128, 4, "C006 1,01", 1), "a typed number listed with the device's radix mark");
    ui.radix = '.';
    expect_line(&c, 0, "LBL C \xc2\xb7" "35", "13-9, the label stamped with its mode (unit 025)");

    /* the tests, in the menu's order (14-7) */
    ab_init(&c);
    keys(&c, "PRGM");
    for (int t = 0; t < 12; t++) ab_do_arg(&c, AB_TEST, t);
    {
        static const char *const T[12] = {"x\xe2\x89\xa0y?", "x\xe2\x89\xa4y?", "x<y?", "x>y?", "x\xe2\x89\xa5y?", "x=y?",
                                          "x\xe2\x89\xa0" "0?", "x\xe2\x89\xa4" "0?", "x<0?", "x>0?", "x\xe2\x89\xa5" "0?", "x=0?"};
        for (int t = 0; t < 12; t++) expect_line(&c, t, T[t], "14-7's tests");
    }
    /* unit 041 C: the 33s's cube and cube root list by their keys' names (33s p.4-2) */
    ab_init(&c);
    keys(&c, "PRGM");
    ab_do(&c, AB_CUBE);
    ab_do(&c, AB_CBRT);
    expect_line(&c, 0, "x\xc2\xb3", "041 C: x cubed lists as x³");
    expect_line(&c, 1, "\xe2\x88\x9bx", "041 C: the cube root lists as ∛x");
    /* every op the core takes as a line has a name the face can draw */
    {
        static const int ARGS[] = {0, 1, 4, 'Z' - 'A', AB_VAR_IND_I, AB_VAR_IND_J, 1001, AB_TGT_IND_I, 40, -1, 26000};
        static uint8_t img[1 << 16];
        int lines = 0, named = 0, kept = 0;
        for (int op = 0; op <= AB_OP_LAST; op++)
            for (int a = 0; a < 11; a++) {
                ab_init(&c);
                keys(&c, "PRGM");
                ab_do_arg(&c, AB_LBL, 1);       /* B, for a target B001 */
                int before = c.prog_len;
                ab_do_arg(&c, (ab_op)op, ARGS[a]);
                if (c.prog_len <= before || c.pc < 0) continue;
                lines++;
                char got[AB_EQN_LEN + 8], m[160];
                int n = ab_prog_line(&c, c.pc, NULL, got, sizeof got);
                /* "?" alone, or as an argument, is the mark of a line with no name */
                bool ok = n > 0 && strcmp(got, "?") != 0 && !strstr(got, " ?") && screen_missing(got) == 0;
                named += ok;
                if (!ok) {
                    snprintf(m, sizeof m, "op %d arg %d: a line with no drawable name ('%.40s')", op, ARGS[a], got);
                    expect(0, m);
                }
                /* and the core loads what it recorded: a line its own image refuses would cost a
                   MEMORY CLEAR at the next load */
                size_t n2 = ab_state_save(&c, img, sizeof img);
                bool back = n2 > 0 && n2 <= sizeof img && ab_state_load(&c, img, n2) == ABN_OK;
                kept += back;
                if (!back) {
                    snprintf(m, sizeof m, "op %d arg %d: the line '%.40s' recorded, its image refused", op, ARGS[a], got);
                    expect(0, m);
                }
            }
        char m[80];
        snprintf(m, sizeof m, "lines keyed %d, all named", lines);
        expect(lines > 100 && named == lines, m);
        snprintf(m, sizeof m, "lines keyed %d, all loaded back", lines);
        expect(kept == lines, m);
    }
    expect(ab_prog_line(&c, -1, NULL, (char[8]){0}, 8) == -1 && ab_prog_line(&c, 99999, NULL, (char[8]){0}, 8) == -1,
           "no such line: -1");

    /* ---- the frames ---- */
    screen_missed = 0;
    ab_init(&c);
    frame("01-fresh", &c, &ui);
    ab_memory_clear(&c);
    keys(&c, "1 ENTER 2 ENTER 3 ENTER 4");
    frame("02-stack-fix4", &c, &ui);
    keys(&c, "ENTER 1 2 . 5 E CHS 3");
    frame("03-typing", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ab_do_arg(&c, AB_MODEL, 35);
    keys(&c, "E 3 ENTER");
    frame("04-syntax-35", &c, &ui);
    keys(&c, "ENTER");
    frame("05-syntax-35-after", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "1 ENTER 0 /");
    frame("06-divide-by-0", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "RAD HEX 2 5 5 ENTER 1 6");
    ab_do_arg(&c, AB_SF, 1);
    ab_do_arg(&c, AB_SF, 3);
    ui.shift = 1;
    ui.battery = 72;
    ui.charging = true;
    frame("07-status-band", &c, &ui);
    screen_ui_default(&ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "FDISP 1 ENTER 3 / 2 ENTER 3 /");
    frame("08-fractions", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "3 I 4 ENTER 5 THETA 3 0");
    frame("09-complex-typing", &c, &ui);
    keys(&c, "ENTER RTA");
    frame("10-complex-polar", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "[ 1 , 2 , 3 ENTER [ 4 , 5");
    frame("11-vectors", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "1 ENTER 7 / PI 2 SQRT");
    frame("12-all-digits", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ab_do_arg(&c, AB_MODEL, 35);   /* complex and vector entry are 35s mode's (unit 041 A, decision 58) */
    keys(&c, "1234567890123456789012345 I 123456789012345");
    frame("13-window", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ab_eqn_add(&c, "A\xc3\x97" "B=C+SQRT(D)");     /* it turns Equation mode on */
    frame("14-equation", &c, &ui);
    c.eqn_typing = true;
    snprintf(c.ebuf, sizeof c.ebuf, "\xe2\x88\x9a(A+B)");
    c.ecur = 4;
    frame("15-equation-typing", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "4 2");
    c.stop = AB_STOP_INPUT;
    c.stop_var = 0;
    frame("16-prompt", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    ui.busy = AB_INTEG;
    ui.battery = 5;
    frame("17-integrating", &c, &ui);
    screen_ui_default(&ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "PRGM");
    ab_do_arg(&c, AB_LBL, 0);
    frame("18-program-entry", &c, &ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    {
        static const char *const SOFT[] = {"SOLVE", "\xe2\x88\xab", "PRGM", "x?y", "FLAGS", "\xe2\x88\xa1MODE"};
        for (int k = 0; k < SCREEN_SOFT; k++) ui.soft[k] = SOFT[k];
        ui.battery = 100;
    }
    frame("19-soft-keys", &c, &ui);
    screen_ui_default(&ui);
    ab_init(&c);
    ab_do_arg(&c, AB_SETALL, 0);   /* the frames were drawn in ALL; a new calculator shows FIX 4 (unit 067) */
    keys(&c, "PRGM");
    ab_do_arg(&c, AB_LBL, 'S' - 'A');
    ab_do(&c, AB_SIGMAPLUS);
    ab_do(&c, AB_PSX);
    ab_do(&c, AB_XWBAR);
    ab_do(&c, AB_YHAT);
    frame("20-listing-marks", &c, &ui);
    screen_ui_default(&ui);
    ab_init(&c);
    {
        /* unit 069: SYS VER's four lines, the 4th the longest a view has drawn (27 characters): it fits whole at scale 2,
           in X's row, from the left */
        static const char *const VER[4] = {"VER 0.69", "CORE 385ca62", "BUILT Oct 14 2026", "CASIM 4b91739 GAMES 60e775c"};
        for (int i = 0; i < 4; i++) ui.view[i] = VER[i];
        ui.battery = 100;
        ls027_frame vf;
        screen_render(&c, &ui, &vf);
        int bx = find_glyph(&vf, 156 - 14, 2, 'C');
        expect(bx >= 0 && bx + 27 * 12 <= 400 && text_at(&vf, bx, 156 - 14, 2, VER[3], 1),
               "069 SYS VER: CASIM 4b91739 GAMES 60e775c whole at scale 2 in X's row");
    }
    frame("21-sys-ver", &c, &ui);

    /* unit 080: STU's shown equation drawn as a textbook sets it (work/080-textbook-display.md), each frame looked at before
       it was kept; a store that refuses the text (the stress nest nests too deep for the parser, unit 047) is put in the
       list as a CAS answer would be */
    {
        static const struct { const char *name, *text; int note, line; } TB[] = {
            {"22-tb-stu3", "3\xc3\x97" "X^2-4", 0, 0},
            {"23-tb-fractions", "7\xc3\xb7" "(9\xc3\x97" "(3\xc3\x97" "X-2)^2)+55\xc3\xb7" "(9\xc3\x97" "(3\xc3\x97" "X-2)^3)", 0, 0},
            {"24-tb-wrapped", "1\xc3\xb7" "2+K\xc3\x97" "X\xc3\xb7" "2+X^2\xc3\x97" "(K^2-1)\xc3\xb7" "4-X^3\xc3\x97" "(K-K^3\xc3\xb7" "3)\xc3\xb7" "4-X^4\xc3\x97" "(K^2-K^4\xc3\xb7" "6-1)\xc3\xb7" "8+X^5\xc3\x97" "(K-K^3\xc3\xb7" "3+K^5\xc3\xb7" "30)\xc3\xb7" "8+X^6\xc3\x97" "(K^2-K^4\xc3\xb7" "6+K^6\xc3\xb7" "90-1)\xc3\xb7" "16-X^7\xc3\x97" "(K-K^3\xc3\xb7" "3+K^5\xc3\xb7" "30-K^7\xc3\xb7" "630)\xc3\xb7" "16", 0, 0},
            {"25-tb-tall", "3\xc3\x97" "LN(X+X^2+1)\xc3\xb7" "26+7\xc3\x97" "LN(-X+2\xc3\x97" "X^2+3)\xc3\xb7" "52+\xcf\x80" "\xc3\x97" "ATAN(X)\xc3\xb7" "180+\xcf\x80" "\xc3\x97" "ATAN(2\xc3\x97" "(X+1\xc3\xb7" "2)\xc3\xb7" "SQRT(3))\xc3\xb7" "468\xc3\xb7" "SQRT(3)-29\xc3\x97" "\xcf\x80" "\xc3\x97" "ATAN(4\xc3\x97" "(X-1\xc3\xb7" "4)\xc3\xb7" "SQRT(23))\xc3\xb7" "936\xc3\xb7" "SQRT(23)", 0, 0},
            {"26-tb-tall-scrolled", "3\xc3\x97" "LN(X+X^2+1)\xc3\xb7" "26+7\xc3\x97" "LN(-X+2\xc3\x97" "X^2+3)\xc3\xb7" "52+\xcf\x80" "\xc3\x97" "ATAN(X)\xc3\xb7" "180+\xcf\x80" "\xc3\x97" "ATAN(2\xc3\x97" "(X+1\xc3\xb7" "2)\xc3\xb7" "SQRT(3))\xc3\xb7" "468\xc3\xb7" "SQRT(3)-29\xc3\x97" "\xcf\x80" "\xc3\x97" "ATAN(4\xc3\x97" "(X-1\xc3\xb7" "4)\xc3\xb7" "SQRT(23))\xc3\xb7" "936\xc3\xb7" "SQRT(23)", 0, 1},
            {"27-tb-too-wide", "-0.0005\xc3\x97" "(\xcf\x80" "+1000\xc3\x97" "LOG(-4))\xc3\x97" "(SGN(X)-2000)\xc3\xb7" "EXP(7)", 0, 0},
            {"28-tb-past-depth", "X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^(X^X))))))))))))))))))))))))))))))))))))))))))", 0, 0},
            {"29-tb-label", "(X+1)\xc3\x97" "(X^3-2\xc3\x97" "X-5)", AB_NOTE_MORE, 0},
            {"30-tb-plus-c", "-COS(X)\xc3\x97" "X+SIN(X)", AB_NOTE_PLUSC, 0},
            {"31-tb-minus-fractions", "EXP(X)\xc3\x97" "SIN(X)\xc3\xb7" "2-EXP(X)\xc3\x97" "COS(X)\xc3\xb7" "2", 0, 0},
            {"32-tb-radical-bars", "LN(ABS(3\xc3\x97" "X-2))\xc3\xb7" "729+SQRT(X+1)", 0, 0},
        };
        static ls027_frame tf;
        for (unsigned i = 0; i < sizeof TB / sizeof TB[0]; i++) {
            screen_ui_default(&ui);
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            if (ab_eqn_add(&c, TB[i].text) != ABN_OK) {
                snprintf(c.eqn[0], sizeof c.eqn[0], "%s", TB[i].text);
                c.eqn_model[0] = AB_MODEL_STU, c.eqn_count = 1, c.eqn_cur = 0, c.eqn_mode = true;
            }
            c.eqn_note[c.eqn_cur] = (uint8_t)TB[i].note;
            ui.tb_line = TB[i].line;
            frame(TB[i].name, &c, &ui);
            if (i == 0) {           /* tally #10916: one textbook frame by its CRC, for the app's check */
                screen_render(&c, &ui, &tf);
                /* the area's rows only, 21-205: what the app draws from the frame; the band's battery and clock differ */
                uint32_t crc = ab_crc32((const uint8_t *)tf.px[21], (205 - 21 + 1) * LS027_ROW_BYTES);
                printf("screen_test: 22-tb-stu3 (STU, \"3\xc3\x97X^2-4\" shown) rows 21-205 CRC %08lX\n", (unsigned long)crc);
                expect(crc == TB_CRC_22, "080: 22-tb-stu3's frame CRC is the one the app checks");
            }
        }
        {   /* abacus #11101 (Michael's first look, tally #11099): ∫'s +C on the line's own rows, not centred on a box that
               holds an exponent: 5X+3X^2 +C, the + of +C on the 5's rows */
            static tb_tree pt;
            screen_ui_default(&ui);
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            ab_eqn_add(&c, "5\xc3\x97X+3\xc3\x97X^2");
            c.eqn_note[c.eqn_cur] = AB_NOTE_PLUSC;
            frame("34-tb-plus-c-power", &c, &ui);
            screen_render(&c, &ui, &tf);
            int ps = tb_parse(&pt, "5\xc3\x97X+3\xc3\x97X^2") == 0 ? tb_fit(&pt, 380 - 36, 182) : 0;
            /* (081: the centre's block centred in rows 22-204, from x 16) */
            int lh = pt.n[pt.root].h, row = 22 + (182 - lh) / 2 + pt.n[pt.root].axis - 3 * ps;   /* the line's main row */
            expect(ps > 0 && text_at(&tf, 16, row, ps, "5", 1), "080: 5X+3X^2's 5 on its row (the check's own footing)");
            expect(ps > 0 && text_at(&tf, 16 + pt.n[pt.root].w + 3 * ps, row, ps, "+C", 1),
                   "080: +C on the line's rows, beside its last glyph, not raised by the exponent (abacus #11101)");
        }
        /* abacus #11109 (Michael's ask): EQN LIST TOP and a built-in solver's entry, in STU, on a clean screen */
        screen_ui_default(&ui);
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
        ab_eqn_add(&c, "3\xc3\x97X^2-4");
        c.eqn_cur = -1;
        frame("35-tb-list-top", &c, &ui);
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
        ab_eqn_add(&c, "3\xc3\x97X^2-4");
        ab_do(&c, AB_SST);                          /* the list's next entry: the built-in 2*2 solver */
        expect(c.eqn_cur >= 0 && c.eqn[c.eqn_cur][0] == '\x01', "080: SST from the typed equation shows a built-in solver");
        frame("36-tb-builtin", &c, &ui);
        /* unit 081: the list as a wheel (work/081-equation-wheel.md): five entries typed in STU, the centre the third; 37 has
           distinct neighbours above and below (the reversed-order mutant's frame) */
        {
            static const struct { const char *name, *eq[5]; int cur, stamp; } WH[] = {
        {"37-wh-size3", {"X^2+1", "2\xc3\x97X-5", "3\xc3\x97X^2-4", "SIN(X)+1", "X^3-8"}, 2, 0},
        {"38-wh-size2", {"X^2+1", "2\xc3\x97X-5", "12\xc3\x97X^2+(12\xc3\x97Y+8)\xc3\x97X+(-43\xc3\x97Y-192)", "SIN(X)+1", "X^3-8"}, 2, 0},
        {"39-wh-one-one", {"X^2+1", "2\xc3\x97X-5", "14\xc3\x97(X\xc3\xb7" "7)^(3\xc3\xb7" "2)\xc3\xb7" "3", "SIN(X)+1", "X^3-8"}, 2, 0},
        {"40-wh-stamp35", {"X^2+1", "2\xc3\x97X-5", "2^3^2+X", "SIN(X)+1", "X^3-8"}, 2, 35},
        {"41-wh-cut", {"X^2+1", "1\xc3\xb7" "2+K\xc3\x97X\xc3\xb7" "2+X^2\xc3\x97(K^2-1)\xc3\xb7" "4-X^3\xc3\x97(K-K^3\xc3\xb7" "3)\xc3\xb7" "4-X^4\xc3\x97(K^2-K^4\xc3\xb7" "6-1)\xc3\xb7" "8+X^5\xc3\x97(K-K^3\xc3\xb7" "3+K^5\xc3\xb7" "30)\xc3\xb7" "8+X^6\xc3\x97(K^2-K^4\xc3\xb7" "6+K^6\xc3\xb7" "90-1)\xc3\xb7" "16-X^7\xc3\x97(K-K^3\xc3\xb7" "3+K^5\xc3\xb7" "30-K^7\xc3\xb7" "630)\xc3\xb7" "16", "3\xc3\x97X^2-4", "SIN(X)+1", "X^3-8"}, 2, 0},
            };
            for (unsigned i = 0; i < sizeof WH / sizeof WH[0]; i++) {
                screen_ui_default(&ui);
                ab_init(&c);
                ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
                for (int e = 0; e < 5; e++) ab_eqn_add(&c, WH[i].eq[e]);
                c.eqn_cur = WH[i].cur;
                if (WH[i].stamp) c.eqn_model[c.eqn_cur] = (uint8_t)WH[i].stamp;
                frame(WH[i].name, &c, &ui);
            }
        }
        c.eqn_typing = true;        /* typing stays one line in STU too */
        snprintf(c.ebuf, sizeof c.ebuf, "3\xc3\x97X^2-4");
        c.ecur = (int)strlen(c.ebuf);
        frame("33-tb-typing-stu", &c, &ui);
    }
    /* unit 082: X's expression in 2D under Y (a proposal for Michael's look); T, Z and Y's expressions and names as
       quoted text; X's too tall for the rows under Y as text; NOT A NUMBER and MEMORY FULL */
    {
        static const struct { const char *name, *x, *y, *z; int t; } XE[] = {
            {"42-xe-short", "3\xc3\x97X^2-4", NULL, NULL, 1},
            {"43-xe-fraction", "(X+1)\xc3\xb7(X-1)", "SIN(A)+B", "", 0},
            {"44-xe-wrapped", "12\xc3\x97X^5+(12\xc3\x97Y+8)\xc3\x97X^4+(-43\xc3\x97Y-192)\xc3\x97X^3+7\xc3\x97X^2-11\xc3\x97X+5", NULL,
             NULL, 1},
            {"45-xe-too-tall", "1\xc3\xb7(1+1\xc3\xb7(1+1\xc3\xb7(1+1\xc3\xb7(1+X))))", "2", NULL, 1},
        };
        static screen_page pg;
        for (unsigned i = 0; i < sizeof XE / sizeof XE[0]; i++) {
            ab_val v;
            screen_ui_default(&ui);
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            keys(&c, "1 ENTER 2 ENTER 3 ENTER 4");
            c.entry.active = false;                 /* (X a value, as an op leaves it) */
            if (!XE[i].t) c.t = c.z;
            if (XE[i].z && !XE[i].z[0]) {           /* the name A */
                memset(&c.z, 0, sizeof c.z);
                c.z.kind = AB_NAME;
            }
            if (XE[i].y && ab_expr_new(&c, XE[i].y, &v) == ABN_OK) c.y = v;
            if (ab_expr_new(&c, XE[i].x, &v) == ABN_OK) c.x = v;
            frame(XE[i].name, &c, &ui);
            screen_lines(&c, &ui, &pg);
            if (i == 0)
                expect(pg.textbook_on && !strcmp(pg.drawn, "3X^2-4") && !strcmp(pg.x.text, "'3\xc3\x97X^2-4'") &&
                           !strcmp(pg.y.text, "3.0000"),
                       "082: X's expression drawn (textbook_on, the drawn text), its line its quoted text, Y a number");
            if (i == 1)
                expect(pg.textbook_on && !strcmp(pg.y.text, "'SIN(A)+B'") && !strcmp(pg.z.text, "'A'"),
                       "082: Y's expression and Z's name as quoted text");
            {
                char dr[256];
                bool on = screen_drawn(&c, &ui, dr, sizeof dr);
                expect(on == pg.textbook_on && (!on || !strcmp(dr, pg.drawn)),
                       "082: screen_drawn (the console's drawn=) agrees with the page's textbook_on and drawn");
            }
            if (i == 3)
                expect(!pg.textbook_on && !strcmp(pg.y.text, "'2'"),
                       "082: X too tall for the rows under Y: its text; an expression 2 in quotes, not the number");
        }
        /* T371 (work/matrix-screen.md §4, Michael's A286: A3 and A4 as recommended): a matrix on X by tbook's grid, at 3, 2
           or 1 as it fits X's rows, INVERSE's ÷d a stacked 1 over d before it; a matrix on Y, Z or T on one line, its size
           and first row. These frames replace the blueprint's mockups (work/matrix-screen-evidence/mockups/) */
        static const struct { const char *name, *x, *y, *ytext, *drawn; int s; } MX[] = {
            {"74-mat-x-2x2", "[[1,2],[3,4]]", NULL, "5.0000", "[[1,2],[3,4]]", 3},
            {"75-mat-x-inverse-y-matrix", "[[-4,2],[3,-1]]\xc3\xb7" "2", "[[1,2],[3,4]]", "[2\xc3\x97" "2] [1,2]\xe2\x80\xa6",
             "[[-4,2],[3,-1]]\xc3\xb7" "2", 3},
            {"76-mat-x-3x3-fractions", "[[1\xc3\xb7" "7,2\xc3\xb7" "7,3\xc3\xb7" "7],[4\xc3\xb7" "7,5\xc3\xb7" "7,6\xc3\xb7" "7],[1,8\xc3\xb7" "7,10\xc3\xb7" "7]]",
             NULL, "5.0000", "[[1\xc3\xb7" "7,2\xc3\xb7" "7,3\xc3\xb7" "7],[4\xc3\xb7" "7,5\xc3\xb7" "7,6\xc3\xb7" "7],[1,8\xc3\xb7" "7,10\xc3\xb7" "7]]", 1},
            {"77-mat-x-4x4-inverse", "[[-6,2,-2,12],[-30,10,8,-12],[6,10,-10,-12],[21,-13,4,12]]\xc3\xb7" "36", "[[1,2,3,4],[5,6,7,8],[2,6,4,8],[3,1,1,2]]",
             "[4\xc3\x97" "4] [1,2,3,4]\xe2\x80\xa6", "[[-6,2,-2,12],[-30,10,8,-12],[6,10,-10,-12],[21,-13,4,12]]\xc3\xb7" "36", 2},
        };
        for (unsigned i = 0; i < sizeof MX / sizeof MX[0]; i++) {
            ab_val v;
            char what[1400];
            screen_ui_default(&ui);
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            keys(&c, "5 ENTER");
            c.entry.active = false;
            if (MX[i].y && ab_expr_new(&c, MX[i].y, &v) == ABN_OK) c.y = v;
            if (ab_expr_new(&c, MX[i].x, &v) == ABN_OK) c.x = v;
            frame(MX[i].name, &c, &ui);
            screen_lines(&c, &ui, &pg);
            int s = tb_parse(&tb_screen, MX[i].x) == 0 ? tb_fit(&tb_screen, 378, 92) : 0;
            snprintf(what, sizeof what, "T371 %s: X drawn as a grid at scale %d (%d), Y's line %s (%s), the drawn text %s (%s)",
                     MX[i].name, MX[i].s, s, MX[i].ytext, pg.y.text, MX[i].drawn, pg.drawn);
            expect(pg.textbook_on && s == MX[i].s && !strcmp(pg.y.text, MX[i].ytext) && !strcmp(pg.drawn, MX[i].drawn), what);
        }
        {   /* T371 (work/matrix-screen.md §3, A2, mock-4): the matrix editor in the stack's place. 78 is the mockup's state
               (a 2×3, the cursor on row 2 column 2 typing 3÷4, the last cell never typed: 0); 79 NEW's size prompt
               after one digit; 80 a 4×4 whose long cell is cut to 6 with an ellipsis, shown whole at scale 2 below */
            static const char *const BAR[6] = {"\xe2\x97\x80", "\xe2\x96\xb6", "\xe2\x96\xb2", "\xe2\x96\xbc", "DONE",
                                               "\xe2\x96\xb8"};
            static const ab_op TYPE78[] = {AB_K1, AB_ENTER, AB_K2, AB_KCHS, AB_ENTER, AB_KPOINT, AB_K5, AB_ENTER, AB_K4,
                                           AB_ENTER, AB_K3, AB_DIV, AB_K4};
            screen_ui_default(&ui);
            for (int i = 0; i < 6; i++) ui.soft[i] = BAR[i];
            ui.soft_sub[5] = true;
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            ab_do(&c, AB_MATNEW);
            ab_do(&c, AB_K2);
            ab_do(&c, AB_K3);
            for (unsigned i = 0; i < sizeof TYPE78 / sizeof TYPE78[0]; i++) ab_do(&c, TYPE78[i]);
            expect(c.mat_ed == 2 && c.mat_r == 1 && c.mat_k == 1 && c.mat_typing && !strcmp(c.mat_cell[5], "3\xc3\xb7" "4") &&
                       !strcmp(c.mat_cell[1], "-2") && !strcmp(c.mat_cell[2], "0.5") && !c.mat_cell[6][0],
                   "T371 78: the mockup's 2×3, the cursor on R2C2 typing 3÷4");
            frame("78-mat-editor-2x3", &c, &ui);
            screen_ui_default(&ui);
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            ab_do(&c, AB_MATNEW);
            ab_do(&c, AB_K3);
            expect(c.mat_ed == 1 && c.mat_nsz == 1, "T371 79: the size prompt after one digit");
            frame("79-mat-size-prompt", &c, &ui);
            for (int i = 0; i < 6; i++) ui.soft[i] = BAR[i];
            ui.soft_sub[5] = true;
            ab_do(&c, AB_K4);
            for (int i = 0; i < 11; i++) {
                ab_do(&c, AB_K1 + i % 9);
                if (i % 4 == 1) ab_do(&c, AB_DIV), ab_do(&c, AB_K7);
                ab_do(&c, AB_ENTER);
            }
            for (int i = 0; i < 12; i++) ab_do(&c, AB_K1 + i % 9);
            expect(c.mat_ed == 2 && c.mat_rows == 3 && c.mat_cols == 4 && c.mat_r == 2 && c.mat_k == 3 &&
                       strlen(c.mat_cell[11]) == 12, "T371 80: a 3×4, the last cell 12 digits long");
            frame("80-mat-editor-long-cell", &c, &ui);
        }
        {   /* T371 (§10, mock-5): EIGVC's pages. 81 page 1, EIGENVALUES's line as the pager shows a long step; 82 mock-5's
               vector page (the 4×4 of two 2×2 blocks, λ=(5-√33)/2 with two vectors), the second chosen */
            static const char *const BAR[6] = {"\xe2\x96\xb2", "\xe2\x96\xbc", "\xe2\x97\x80", "\xe2\x96\xb6", "EVAL", NULL};
            ab_val v;
            screen_ui_default(&ui);
            for (int i = 0; i < 6; i++) ui.soft[i] = BAR[i];
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
            expect(ab_expr_new(&c, "[[1,2,0,0],[3,4,0,0],[0,0,1,2],[0,0,3,4]]", &v) == ABN_OK, "T371 81: a matrix made");
            c.x = v;
            expect(ab_do(&c, AB_MATEIGVC) == ABN_OK && ab_steps_open(&c) && c.step_k == 0 && c.step_n == 3,
                   "T371 81: EIGVC opens page 1 of 3");
            frame("81-eigvc-first-page", &c, &ui);
            screen_lines(&c, &ui, &pg);
            expect(!strcmp(pg.t.text, "PAGE 1 OF 3"), "T371 81: its header PAGE 1 OF 3");
            ab_do(&c, AB_SST);
            ab_do(&c, AB_KRIGHT);
            char lam[AB_EQN_LEN], head[64];
            expect(ab_eig_page(&c, lam, sizeof lam, head, sizeof head) == 2 && c.step_vec == 1 &&
                       !strcmp(lam, "(5-SQRT(33))\xc3\xb7" "2") && !strcmp(head, "(MULT 2)  2 VECTORS"),
                   "T371 82: page 2, λ=(5-SQRT(33))÷2, (MULT 2)  2 VECTORS, the second chosen");
            frame("82-eigvc-vector-page", &c, &ui);
        }
        {   /* T371, abacus #24544: 83 a complex 4×4's vector page, its vectors columns with casim's 0i1 (item 2); 84 a long
               complex λ clear of k/n, on a NO VECTOR page (items 3, 4); 85 a real NO VECTOR page, its degree shown (item
               4); 86 a vector page past 191 B once its message is dismissed (item 6); 87 page 1 with no real root and
               CPLX off, EIGEN's hint (item 7) */
            static const char *const BAR[6] = {"\xe2\x96\xb2", "\xe2\x96\xbc", "\xe2\x97\x80", "\xe2\x96\xb6", "EVAL", NULL};
            static const struct { const char *name, *m; bool cplx; int down; const char *head; } P[] = {
                {"83-eigvc-complex-columns", "[[1,-7,0,0],[2,1,0,0],[0,0,1,-7],[0,0,2,1]]", true, 1, "(MULT 2)  2 VECTORS"},
                {"84-eigvc-long-lambda", "[[0,0,2],[1,0,0],[0,1,0]]", true, 2, "NO VECTOR: DEGREE 3"},
                {"85-eigvc-no-vector", "[[0,0,2],[1,0,0],[0,1,0]]", false, 1, "NO VECTOR: DEGREE 3"},
                {"86-eigvc-too-long-page", "[[7524,278,19967,6],[-432,-28,-1144,-19],[-2819,-104,-7481,-2],[-88,31,-240,39]]",
                 false, 2, NULL},
                {"87-eigvc-no-real-roots", "[[0,-1],[1,0]]", false, 0, NULL},
            };
            for (int i = 0; i < (int)(sizeof P / sizeof P[0]); i++) {
                ab_val v;
                char lam[AB_EQN_LEN], head[64], w[96];
                screen_ui_default(&ui);
                for (int k = 0; k < 6; k++) ui.soft[k] = BAR[k];
                ab_init(&c);
                ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
                if (P[i].cplx) ab_do(&c, AB_CASCPLX);
                expect(ab_expr_new(&c, P[i].m, &v) == ABN_OK, "T371 #24544: a matrix made");
                c.x = v;
                ab_do(&c, AB_MATEIGVC);
                for (int k = 0; k < P[i].down; k++) ab_do(&c, AB_SST);
                snprintf(w, sizeof w, "T371 #24544 %s: its page's header", P[i].name);
                int g = ab_eig_page(&c, lam, sizeof lam, head, sizeof head);
                expect(P[i].head ? g >= 0 && !strcmp(head, P[i].head) : g < 0, w);
                frame(P[i].name, &c, &ui);
            }
        }
        {   /* T371, abacus #24544 items 2, 3: draw_eig's two safety nets, on page texts made here (no casim answer within
               its 191 B and 2^62 reaches them, so these are constructed, not casim's): 88 four vectors too wide side by
               side even at 1, a window holding the chosen one (the third) with a … each side where more are; 89 a λ too wide even
               at 1, its text cut clear of k/n with a … */
            static const char *const BAR[6] = {"\xe2\x96\xb2", "\xe2\x96\xbc", "\xe2\x97\x80", "\xe2\x96\xb6", "EVAL", NULL};
            static const struct { const char *name, *page; int vec; } P[] = {
                {"88-eigvc-window", "X=1 (MULT 4), 4 VECTORS: [[123456789012345678],[1],[0],[0]], "
                                    "[[0],[123456789012345678],[1],[0]], [[0],[0],[123456789012345678],[1]], "
                                    "[[1],[0],[0],[123456789012345678]]", 2},
                {"89-eigvc-lambda-cut", "X=1234567890123456789-1234567890123456789\xc3\x97" "0i1+1234567890123456789"
                                        "\xc3\x97" "0i1, 1 VECTOR: [[1],[0]]", 0},
            };
            for (int i = 0; i < 2; i++) {
                screen_ui_default(&ui);
                for (int k = 0; k < 6; k++) ui.soft[k] = BAR[k];
                ab_init(&c);
                ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
                c.step_op = CASIM_MATRIX + 1;
                c.step_open = true;
                c.step_k = 1, c.step_n = 3;
                c.step_vec = (int8_t)P[i].vec;
                snprintf(c.step_page, sizeof c.step_page, "%s", P[i].page);
                char w[96];
                snprintf(w, sizeof w, "T371 #24544 %s: a vector page", P[i].name);
                expect(ab_eig_page(&c, NULL, 0, NULL, 0) >= 1, w);
                frame(P[i].name, &c, &ui);
            }
        }
        ab_val v;
        screen_ui_default(&ui);
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
        keys(&c, "5 ENTER");
        if (ab_expr_new(&c, "3\xc3\x97X^2-4", &v) == ABN_OK) c.x = v;
        expect(ab_do(&c, AB_SIGMAPLUS) == ABN_NOT_NUMBER, "082: Σ+ of X's expression: NOT A NUMBER (SIN until 084)");
        frame("46-xe-not-number", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "NOT A NUMBER") && !pg.textbook_on,
               "082: the message on X's line, not the drawing");
        c.err_status = ABN_EXPR_FULL;
        frame("47-xe-memory-full", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "MEMORY FULL"), "082: MEMORY FULL on X's line");
        /* 4C (Michael's s3-old-firmware): a newer firmware's image (tests/golden-v29-4c.img: Y, Z and T kinds this build
           doesn't know) loads with them 0 and OLDER FIRMWARE on X's line */
        static uint8_t img[4096];
        FILE *gf = fopen("tests/golden-v29-4c.img", "rb");
        size_t gn = gf ? fread(img, 1, sizeof img, gf) : 0;
        if (gf) fclose(gf);
        screen_ui_default(&ui);
        ab_init(&c);
        expect(gn == 1206 && ab_state_load(&c, img, gn) == ABN_OK, "082 4C: tests/golden-v29-4c.img loads");
        frame("48-older-firmware", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "OLDER FIRMWARE"), "082 4C: OLDER FIRMWARE on X's line");
    }
    /* unit 090 (work/worksheet-2-page.md): STU's home is the worksheet, the levels at the bottom (B′: the bare ones at the
       top hidden) and the page above; frames reviewed by eye when first written (the prototype's seven cases and more) */
    {
        static screen_page pg;
        screen_ui_default(&ui);
#define STU0() (ab_init(&c), ab_do_arg(&c, AB_MODEL, AB_MODEL_STU))
#define PAGE(i) (pg.page[(i)].left[0] ? pg.page[(i)].left : "_"), (pg.page[(i)].value[0] ? pg.page[(i)].value : "_")
        char m[512];
        STU0();
        keys(&c, "3 ENTER 4 * 5 + 2 / SQRT");
        frame("49-ws-chain", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.page_on && !strcmp(pg.levels, "X") && pg.page_n == 7 && !strcmp(pg.page[0].left, "\xc3\xb7") &&
                   !strcmp(pg.page[0].value, "8.5000") && !pg.page[6].left[0] && !strcmp(pg.page[6].value, "3.0000"),
               "090: the chain: X alone, seven rows above it, the newest lowest");
        STU0();
        keys(&c, "2 ENTER 3 ENTER 4 * 1 + 7 SQRT");
        frame("50-ws-held-far-back", &c, &ui);
        screen_lines(&c, &ui, &pg);
        snprintf(m, sizeof m, "090: Z holds the first 2: drawn in Z, not above (levels %s, %d lines, lowest %s|%s)", pg.levels,
                 pg.page_n, PAGE(0));
        expect(!strcmp(pg.levels, "ZYX") && pg.page_n == 5 && !strcmp(pg.page[0].value, "7.0000") &&
                   !strcmp(pg.page[4].value, "3.0000"), m);
        STU0();
        keys(&c, "1 ENTER 2 ENTER 3 ENTER 4 +");
        frame("51-ws-t-copy-down", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.levels, "TZYX") && !strcmp(pg.t.text, "1.0000") && !strcmp(pg.z.text, "1.0000"),
               "090: T's copy-down: Z and T each their own line, one row");
        STU0();
        keys(&c, "3 ENTER 4 * 5 + 2");
        frame("52-ws-typing", &c, &ui);
        STU0();
        keys(&c, "6 ENTER 7 *");
        c.rows_dropped = 230;
        frame("53-ws-dropped", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.page_n == 3 && pg.pagetop == 230 && !strcmp(pg.page[2].left, "230 OLDER ROWS DROPPED"),
               "090: the dropped line above the oldest row");
        STU0();
        ab_do_arg(&c, AB_ENTRYM, 1);
        keys(&c, "2 + 3 ENTER");
        ab_do(&c, AB_ANS);
        keys(&c, "* 4 ENTER SQRT");
        ab_do(&c, AB_ANS);
        keys(&c, "ENTER 7");
        frame("54-ws-alg", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.levels, "-") && pg.page_n == 3 && !strcmp(pg.page[2].left, "2+3"), "090: ALG's lines on the page");
        ab_do(&c, AB_CANCEL);
        ab_do(&c, AB_HUP);
        ab_do(&c, AB_HUP);
        frame("55-ws-alg-shown", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.y.text, "ANS\xc3\x97" "4") && pg.page_n == 1 && !strcmp(pg.page[0].left, "2+3"),
               "090: ▲ twice: the line shown in Y's place, the rows before it above");
        STU0();
        keys(&c, "9 ENTER 16 +");
        ab_do_arg(&c, AB_ENTRYM, 1);
        ab_do(&c, AB_ANS);
        keys(&c, "/ 5 ENTER");
        frame("56-ws-mixed", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.page_n == 3 && !strcmp(pg.page[0].left, "+"), "090: RPN's rows in ALG, the line shown not again above");
        STU0();
        keys(&c, "3 ENTER 4 * 0 /");
        frame("57-ws-error", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && pg.page_n >= 1, "090: a message in X's place, the page kept above");
        STU0();
        keys(&c, "4");
        ab_do_arg(&c, AB_STO, 0);
        keys(&c, "2");
        ab_do_arg(&c, AB_STOADD, 0);
        frame("58-ws-sto-add", &c, &ui);
        screen_lines(&c, &ui, &pg);
        snprintf(m, sizeof m, "090: STO+ A's row on the page (lowest %s|%s)", PAGE(0));
        expect(!strcmp(pg.page[0].left, "STO+ A") && !strcmp(pg.page[0].value, "6.0000"), m);
        /* unit 093: selecting a row: the selected line inverted, the rows it links to dotted; scrolled; a level; a view */
        ab_rows_set_window(screen_page_window);
        STU0();
        keys(&c, "3 ENTER 4 * 5 + 2 / SQRT");
        ab_do(&c, AB_SEL);
        frame("59-sel-newest", &c, &ui);
        ab_do(&c, AB_K8);
        ab_do(&c, AB_K8);
        frame("60-sel-older", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.sel == 5 && pg.pagemark[2] == 'S' && pg.pagemark[3] == 'L' && pg.pagemark[4] == 'L' &&
                   !strcmp(pg.status.text + strlen(pg.status.text) - 7, "SEL STU"), "093: + 17 selected, × 12 and 5 linked");
        ab_do(&c, AB_ROWINFO);
        frame("61-sel-info", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_VIEW && !strcmp(pg.x.text, "+ OF 12.0000, 5.0000"), "093: INFO in X's place");
        ab_do(&c, AB_K5);
        ab_do(&c, AB_K2);
        frame("62-sel-level-x", &c, &ui);
        STU0();
        keys(&c, "1 ENTER 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 +");
        ab_do(&c, AB_SEL);
        for (int i = 0; i < 8; i++) ab_do(&c, AB_K8);
        frame("63-sel-scrolled", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.page_n == 7 && pg.pagemark[6] == 'S', "093: scrolled, the selected row on the top line");
        /* unit 095: the steps view: STEP k OF n, then the page wrapped in rows of 31 cells at 2 (one, three, five rows) */
        STU0();
        ab_do(&c, AB_RAD);
        ab_eqn_add(&c, "X^2\xc3\x97" "SIN(X)");
        ab_do_arg(&c, AB_CASD, 23);
        ab_do(&c, AB_CASSTEPS);
        frame("64-steps-one-row", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.t.text, "STEP 1 OF 3") && !strcmp(pg.x.text, "\xc2\xb7" "POWER: d/dX(X^2) = 2\xc3\x97X"),
               "095: STEP 1 OF 3, POWER at depth 1 (one dot)");
        STU0();
        ab_do(&c, AB_RAD);
        ab_eqn_add(&c, "1\xc3\xb7((X-1)\xc3\x97(X-2)\xc3\x97(X-3)\xc3\x97(X-4))");
        ab_do_arg(&c, AB_CASINT, 23);
        ab_do(&c, AB_CASSTEPS);
        for (int i = 0; i < c.step_n && strncmp(c.step_page, "FORM: ", 6); i++) ab_do(&c, AB_SST);
        frame("65-steps-three-rows", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(strstr(pg.x.text, "FORM: ") && screen_cells(pg.x.text) > 62 && screen_cells(pg.x.text) <= 93,
               "095: the partial fractions' FORM, three rows");
        STU0();
        ab_do(&c, AB_RAD);
        ab_eqn_add(&c, "X^3\xc3\x97" "SIN(X)\xc3\x97" "EXP(X)\xc3\x97" "LN(X)");
        ab_do_arg(&c, AB_CASD, 23);
        ab_do(&c, AB_CASSTEPS);
        ab_do(&c, AB_BST);
        frame("66-steps-long-page", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.t.text, "STEP 5 OF 5") && screen_cells(pg.x.text) > 124,
               "095: the product's answer, the longest page (broken after its operators: six rows)");
        /* unit 097: NORM's bar (its labels as the keymap writes them; keymap_test pins those), after 1.96 and \xce\xa6 */
        STU0();
        keys(&c, "1 . 9 6");
        ab_do(&c, AB_NCDF);
        {
            static const char *const NORM[6] = {"\xce\xa6", "1\xe2\x88\x92\xce\xa6", "\xce\xa6\xe2\x81\xbb\xc2\xb9", "ERF",
                                                "ERFC", "\xe2\x96\xb8"};
            for (int k = 0; k < 6; k++) ui.soft[k] = NORM[k];
            ui.soft_sub[5] = true;
            frame("67-norm-menu", &c, &ui);
            screen_lines(&c, &ui, &pg);
            expect(!strcmp(pg.x.text, "0.9750"), "097: \xce\xa6(1.96) at FIX 4 under NORM's bar");
            for (int k = 0; k < 6; k++) ui.soft[k] = NULL;
            ui.soft_sub[5] = false;
        }
        /* unit 103 (work/glyphs-steps.md, tally #17478): the face's five characters, none a hollow box now (screen_missed
           is checked over every frame below), and the steps view's flag */
        STU0();
        ab_do(&c, AB_RAD);
        ab_eqn_add(&c, "X^2\xc3\x97" "SIN(X)");
        ab_do_arg(&c, AB_CASD, 23);
        ab_do(&c, AB_CASSTEPS);
        screen_lines(&c, &ui, &pg);
        expect(pg.view && pg.steps_on, "103: the steps view sets steps_on with view");
        STU0();
        ab_do(&c, AB_CASCPLX);
        ab_eqn_add(&c, "X^3=2");
        ab_do_arg(&c, AB_CASSOLVE, 23);
        screen_lines(&c, &ui, &pg);
        expect(pg.view && !pg.steps_on, "103: SOLVE's report is a view, not the steps view");
        ab_do(&c, AB_CASSTEPS);
        ab_do(&c, AB_BST);
        ab_do(&c, AB_BST);
        frame("68-steps-semicolon", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(pg.steps_on && strstr(pg.x.text, "X=2^(1\xc3\xb7" "3);"), "103: ';' on the PURE POWER page, its glyph drawn");
        STU0();
        ab_eqn_add(&c, "\xe2\x92\xa4+\xe2\x92\xa5\xc3\x97" "2");
        frame("69-eqn-indirect", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!pg.steps_on, "103: the equation list is no steps view");
        /* unit 108 (abacus #24603): the matrix editor and an EIGVC vector page each say so; compose writes no line for
           either, so the four lines are empty and the flag is what tells a host to draw the frame */
        STU0();
        ab_do(&c, AB_MATNEW);
        screen_lines(&c, &ui, &pg);
        expect(pg.mated_on && !pg.eigpage_on && !pg.view && !pg.t.text[0] && !pg.z.text[0] && !pg.y.text[0] &&
               !pg.x.text[0], "108: the matrix editor sets mated_on, its lines empty");
        STU0();
        ab_eqn_add(&c, "[[2,1],[1,2]]");
        ab_do(&c, AB_EQDROP);
        ab_do(&c, AB_MATEIGVC);
        screen_lines(&c, &ui, &pg);
        expect(!pg.eigpage_on && pg.steps_on, "108: EIGVC's first page (its eigenvalues) is the steps view, not a vector page");
        ab_do(&c, AB_SST);
        screen_lines(&c, &ui, &pg);
        expect(pg.eigpage_on && !pg.mated_on && !pg.steps_on && !pg.t.text[0] && !pg.z.text[0] && !pg.y.text[0] &&
               !pg.x.text[0], "108: a vector page sets eigpage_on, its lines empty");
        ab_do(&c, AB_CANCEL);
        screen_lines(&c, &ui, &pg);
        expect(!pg.eigpage_on && !pg.mated_on, "108: the pages closed, neither flag");
        STU0();
        ab_eqn_add(&c, "\xc5\xb7(2)+\xc8\xb3");
        frame("70-eqn-yhat-ybar", &c, &ui);
        /* unit 104 (work/indirect-three-cells.md): the tokens as three cells under 35, (I); nine typed, the window at scale
           2 drops the token its cut would split; an equation line in a 35s program, as its STO (I) */
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, 35);
        ab_do(&c, AB_EQN);
        for (int r = 0; r < 9; r++) {
            if (r) ab_do(&c, AB_ADD);
            ab_do_arg(&c, AB_RCL, AB_VAR_IND_I);
        }
        frame("71-eqn-indirect-window", &c, &ui);
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, 35);
        ab_do(&c, AB_PRGM);
        ab_do_arg(&c, AB_LBL, 0);
        ab_do(&c, AB_EQN);
        ab_do_arg(&c, AB_RCL, AB_VAR_IND_I);
        ab_do(&c, AB_ADD);
        ab_do(&c, AB_K1);
        ab_do(&c, AB_ENTER);
        frame("72-prgm-eqn-indirect", &c, &ui);
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.x.text, "A002 (I)+1"), "104: a 35s program's equation line writes (I), as its STO (I)");
        {   /* unit 105 (contract 3): the screen draws an equation line from its equation, so its text must still be the
               listing's: the address, a space, ab_prog_line's text, byte for byte; under a 35s label and a 33s one */
            char t[AB_EQN_LEN + 16], w[AB_EQN_LEN + 32];
            ab_prog_line(&c, c.pc, NULL, t, sizeof t);
            snprintf(w, sizeof w, "A002 %s", t);
            expect(!strcmp(pg.x.text, w), "105: a 35s program's equation line, the screen's text the listing's");
            ab_init(&c);
            ab_do_arg(&c, AB_MODEL, 33);
            ab_do(&c, AB_PRGM);
            ab_do_arg(&c, AB_LBL, 0);
            ab_do(&c, AB_EQN);
            ab_do_arg(&c, AB_RCL, AB_VAR_IND_I);
            ab_do(&c, AB_ADD);
            ab_do_arg(&c, AB_RCL, AB_VAR_IND_J);
            ab_do(&c, AB_ENTER);
            screen_lines(&c, &ui, &pg);
            ab_prog_line(&c, c.pc, NULL, t, sizeof t);
            snprintf(w, sizeof w, "A002 %s", t);
            expect(!strcmp(pg.x.text, w) && !strcmp(t, "(i)+(J)"), "105: a 33s program's, (i)+(J), the listing's");
        }
        /* the cursor's cell is the '_''s cell in the text, counted in cells, the token three (screen.h): A+(I)x2 with the
           cursor moved left 1 to 4 times, ◀ crossing the token in one key */
        {
            static const int want[4] = {6, 5, 2, 5};
            for (int t = 0; t < 4; t++) {
                ab_init(&c);
                ab_do_arg(&c, AB_MODEL, 35);
                ab_do(&c, AB_EQN);
                ab_do_arg(&c, AB_RCL, 0);
                ab_do(&c, AB_ADD);
                ab_do_arg(&c, AB_RCL, AB_VAR_IND_I);
                ab_do(&c, AB_MUL);
                ab_do(&c, AB_K2);
                for (int m = 0; m < (t < 3 ? t + 1 : 3); m++) ab_do(&c, AB_KLEFT);
                if (t == 3) ab_do(&c, AB_KRIGHT);
                screen_lines(&c, &ui, &pg);
                const char *u = strchr(pg.x.text, '_');
                expect(u && pg.x.cursor == want[t] && screen_cells_n(pg.x.text, (int)(u - pg.x.text)) == want[t],
                       "104: the cursor's cell, the token counted as three");
            }
        }
        /* the textbook's text (its parser takes no token, a known limit): a long STU equation of tokens wrapped at 2, each
           line within the area, no token split across lines */
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
        {
            char t[AB_EQN_LEN] = "";
            for (int r = 0; r < 15; r++) strcat(t, r ? "+\xe2\x92\xa4" : "\xe2\x92\xa4");
            ab_eqn_add(&c, t);
        }
        frame("73-tb-indirect-wrap", &c, &ui);
        /* unit 106: each of T, Z, Y and X's drawn string agrees with its text (drawn_agrees), on pages with a token beside
           typed parentheses and the cursor inside the line (35), a program line with a token over the stack's values, ŷ
           and ȳ in STU's list, x̂, and a plain value; and the token pages do differ, ⟮ in drawn where text has ( */
        {
            int pages = 0, ok = 0, pair = 0;
            for (int p = 0; p < 5; p++) {
                ab_init(&c);
                if (p == 0) {
                    ab_do_arg(&c, AB_MODEL, 35);
                    ab_do(&c, AB_EQN);
                    ab_do_arg(&c, AB_RCL, AB_VAR_IND_I);
                    ab_do(&c, AB_ADD);
                    ab_do(&c, AB_KPAREN);
                    ab_do_arg(&c, AB_RCL, AB_VAR_A + 8);
                    ab_do(&c, AB_KRIGHT);
                    ab_do(&c, AB_KLEFT);
                    ab_do(&c, AB_KLEFT);
                } else if (p == 1) {
                    ab_do_arg(&c, AB_MODEL, 35);
                    keys(&c, "7 ENTER 8 ENTER 9");
                    ab_do(&c, AB_PRGM);
                    ab_do_arg(&c, AB_LBL, 0);
                    ab_do(&c, AB_EQN);
                    ab_do_arg(&c, AB_RCL, AB_VAR_IND_J);
                    ab_do(&c, AB_ADD);
                    ab_do(&c, AB_K1);
                    ab_do(&c, AB_ENTER);
                } else if (p == 2) {
                    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
                    ab_eqn_add(&c, "\xc5\xb7(2)+\xc8\xb3");
                } else if (p == 3) {
                    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
                    ab_eqn_add(&c, "x\xcc\x82+1");
                } else {
                    keys(&c, "1 ENTER 2 ENTER 3 ENTER 45");
                }
                screen_lines(&c, &ui, &pg);
                const screen_line *L[4] = {&pg.t, &pg.z, &pg.y, &pg.x};
                for (int i = 0; i < 4; i++) {
                    pages++;
                    ok += drawn_agrees(L[i]);
                    pair += strstr(L[i]->drawn, "\xe2\x9f\xae") != NULL;
                }
            }
            expect(ok == pages, "106: each line's drawn string has its text's cells, the cursor the same cell in both");
            expect(pair == 2, "106: the two token pages draw ⟮ in drawn (35's typing and the program line)");
            /* the sizes, on any data model (abacus #18028: 12,312 was LP64's page, and primer's wasm32 build read less):
               text and drawn are SCREEN_TEXT_MAX each; the rest of a line (its int, enum, bool and pointer) is under 64 B;
               the page beyond its four lines is under 8 KB (LP64 4,024 B, ILP32 measured in work/106-evidence/), so a
               later string in each line, or a field that doubles the page, shows */
            expect(sizeof(((screen_line *)0)->text) == SCREEN_TEXT_MAX && sizeof(((screen_line *)0)->drawn) == SCREEN_TEXT_MAX,
                   "106: a line's text and drawn are SCREEN_TEXT_MAX each");
            expect(sizeof(screen_line) - 2 * SCREEN_TEXT_MAX < 64, "106: a line beyond its two strings is under 64 B");
            expect(sizeof(screen_page) - 4 * sizeof(screen_line) < 8192, "106: the page beyond its four lines is under 8 KB");
        }
#undef STU0
#undef PAGE
    }
    expect(screen_missed == 0, "a frame drew a character the face lacks");

    /* abacus #3971: the screen as text, by screen_render's rules */
    {
        static screen_page pg;
        screen_ui_default(&ui);
        ab_init(&c);
        keys(&c, "12 . 5 E CHS 3");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_ENTRY && !strcmp(pg.x.text, "12.5E-3_") && pg.x.cursor == 7 && pg.x.left &&
                   pg.x.label && !strcmp(pg.x.label, "X"), "text: the entry 12.5E-3_ with its cursor, X");
        ui.radix = ',';
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.x.text, "12,5E-3_"), "text: the device's radix in the entry");
        ui.radix = '.';
        keys(&c, "ENTER");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_VALUE && !strcmp(pg.x.text, "0.0125") && !pg.x.left && pg.x.cursor == -1 &&
                   !strcmp(pg.y.text, "0.0125") && !strcmp(pg.y.label, "Y") && !strcmp(pg.t.label, "T"),
               "text: X and Y values, right aligned, their letters");
        ab_init(&c);
        ab_do_arg(&c, AB_SETALL, 0);       /* the stack's text in ALL (a new calculator shows FIX 4, unit 067) */
        keys(&c, "1 ENTER 0 /");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "DIVIDE BY 0") && !pg.x.label && pg.x.left &&
                   !strcmp(pg.y.text, "1"), "text: the message, no letter; Y still 1");
        ui.prompt = "STO _";
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_PROMPT && !strcmp(pg.x.text, "STO _"), "text: a prompt before the message");
        ui.busy = AB_XEQ;
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_MESSAGE && !strcmp(pg.x.text, "RUNNING"), "text: the op running before a prompt");
        screen_ui_default(&ui);
        ab_init(&c);
        c.stop = AB_STOP_INPUT;
        c.stop_var = 1;
        screen_lines(&c, &ui, &pg);
        expect(pg.y.kind == SCREEN_PROMPT && !strcmp(pg.y.text, "B?") && pg.y.left && !pg.y.label, "text: INPUT B? in Y");
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, 35);
        keys(&c, "E 3 ENTER ENTER");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_ENTRY && !strcmp(pg.x.text, "_E3") && pg.x.cursor == 0, "text: the cursor before the E");
        ab_init(&c);
        keys(&c, "PRGM");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_PROGRAM && !strcmp(pg.x.text, "PRGM TOP"), "text: PRGM TOP");
        ab_init(&c);
        keys(&c, "EQN");
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_EQN && !strcmp(pg.x.text, "EQN LIST TOP") && pg.status.eqn, "text: EQN LIST TOP, EQN on");
        /* a keyboard VIEW: Variable=Value in X, left, no letter (abacus #3979); drawn there too */
        ab_init(&c);
        ab_do_arg(&c, AB_SETALL, 0);       /* VIEW's text in ALL (a new calculator shows FIX 4, unit 067) */
        keys(&c, "5");
        ab_do_arg(&c, AB_STO, 0);
        keys(&c, "7");
        ab_do_arg(&c, AB_VIEW, 0);
        screen_lines(&c, &ui, &pg);
        expect(pg.x.kind == SCREEN_VIEW && !strcmp(pg.x.text, "A=5") && pg.x.left && !pg.x.label,
               "text: VIEW A, A=5 in X");
        screen_render(&c, &ui, &f);
        expect(text_at(&f, 20, 128, 4, "A=5", 1) && dark_in(&f, 2, 142, 10, 14) == 0, "VIEW A drawn: A=5 in the X line, no letter");
        /* the status band */
        ab_init(&c);
        ab_do_arg(&c, AB_SF, 1);                /* before PRGM, where SF would be a line */
        ab_do_arg(&c, AB_SF, 3);
        keys(&c, "RAD HEX PRGM");
        ui.shift = 1;
        ui.battery = 80;
        screen_lines(&c, &ui, &pg);
        expect(pg.status.shift == 1 && !strcmp(pg.status.angle, "RAD") && !strcmp(pg.status.base, "HEX") && pg.status.prgm &&
                   !strcmp(pg.status.flags, "13") && !strcmp(pg.status.model, "33") && pg.status.battery == 80 &&
                   !strcmp(pg.status.text, "GOLD RAD HEX PRGM 13 33"), "text: the status band, in order");
        /* the soft labels, as screen_ui gives them */
        ui.soft[0] = "SINH";
        ui.soft_sub[4] = true;
        screen_lines(&c, &ui, &pg);
        expect(pg.soft[0] && !strcmp(pg.soft[0], "SINH") && pg.soft_sub[4] && !pg.soft_on[0], "text: the soft labels");
        screen_ui_default(&ui);
    }

    /* unit 098: the op beside each level, told as drawn (level_ops) */
    {
        static screen_page pg;
#define STU0() (ab_init(&c), ab_do_arg(&c, AB_MODEL, AB_MODEL_STU))
#define OPS(n, x, y, z, t, room) do { static const char *const w_[4] = {x, y, z, t}; level_ops(&c, n, w_, room); } while (0)
        STU0();
        keys(&c, "2 SQRT");
        OPS("2 SQRT", "\xe2\x88\x9ax", "", "", "", 1);
        STU0();
        keys(&c, "2 ENTER 3 * 4");
        OPS("x by Y, a typed X (left, so no room judged)", "", "\xc3\x97", "", "", 2);
        STU0();
        keys(&c, "2 SQRT 4 ENTER");
        OPS("a typed number ENTERed: no op by X or Y", "", "", "\xe2\x88\x9ax", "", 7);
        STU0();
        keys(&c, "2 SQRT 3 ENTER 4 + 5 ENTER 6 * 7 ENTER 8 -");
        OPS("all four, T's copy", "-", "\xc3\x97", "+", "+", 15);
        STU0();
        ab_do(&c, AB_PRGM);
        ab_do_arg(&c, AB_LBL, 19);
        keys(&c, "5");
        ab_do(&c, AB_RTN);
        ab_do(&c, AB_PRGM);
        ab_do_arg(&c, AB_XEQ, 19 * 1000);
        OPS("XEQ T", "XEQ T", "", "", "", 1);
        STU0();
        keys(&c, "1 ENTER 3 /");
        screen_lines(&c, &ui, &pg);
        expect(pg.xmark[0], "098: 1/3 is marked");
        OPS("1/3 with the mark", "\xc3\xb7", "", "", "", 1);
        STU0();
        keys(&c, "2 ENTER 3 * 4");
        c.stop = AB_STOP_INPUT;
        c.stop_var = 1;
        screen_lines(&c, &ui, &pg);
        expect(!strcmp(pg.y.text, "B?"), "098: Y the prompt B?");
        OPS("Y a prompt", "", "", "", "", 0);
        STU0();
        ab_eqn_add(&c, "X");
        ab_do(&c, AB_EQDROP);
        keys(&c, "2 *");
        screen_lines(&c, &ui, &pg);
        expect(pg.textbook_on, "098: X's expression drawn in 2D");
        OPS("X in 2D", "", "", "", "", 0);
        STU0();
        keys(&c, "4 SQRT SQ BIN 1");
        OPS("x\xc2\xb2 by a short Y", "", "x\xc2\xb2", "", "", 2);
        STU0();
        keys(&c, "1073741824 SQRT SQ BIN 1");
        OPS("x\xc2\xb2 by a long Y: no room", "", "", "", "", 0);
        STU0();
        ab_do_arg(&c, AB_ENTRYM, 1);
        keys(&c, "2 + 3 ENTER");
        OPS("ALG", "", "", "", "", 0);
        ab_init(&c);
        keys(&c, "2 SQRT");
        OPS("33s", "", "", "", "", 0);
        ab_init(&c);
        ab_do_arg(&c, AB_MODEL, 35);
        keys(&c, "2 SQRT");
        OPS("35s", "", "", "", "", 0);
#undef OPS
#undef STU0
    }

    printf("screen_test: %d/%d checks, %d/%d frames %s %s\n", checks - bad, checks, frames_ok, frames,
           writing ? "written to" : "match", frame_dir);
    return bad == 0 && frames_ok == frames ? 0 : 1;
}
