/* vectors: runs a work unit's acceptance vectors against the core.
 *
 *   build/vectors work/001-vectors.txt
 *
 * Line format: ID | source | keys | expectations. Every vector starts from ab_init().
 * Numbers in expectations are compared by this file's own normalizer (sign, significant
 * digits, exponent of the leading digit), not by the engine's parser, so a parser bug
 * cannot hide itself. "=" is exact equality; "~" compares after rounding both sides to
 * 12 significant digits (half away from zero, on the digit strings); "^" means within 8
 * units in the 34th significant digit of the value (unit 003 amendment 1). The expectation
 * ERR means at least one operation in the vector must return an error; without it, any
 * error fails the vector.
 *
 * Exit status: 0 when every expectation passes, 1 when any fails, 2 on a malformed file.
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"

#include "calc.h"
#include "state.h"
#include "store.h"
#include "eqn.h"
#include "norm.h"
#include "rows.h"
#ifdef AB_CASIM
#include "casim.h"          /* (unit 095: %STEPRULE, the rule's name) */
#endif
#include "opnames.h"
#ifndef AB_DEVICE
#include "screen.h"   /* %XDRAWN (082): the console's drawn=, from the screen's compose */
#include "ls027.h"    /* %BOXES (103): a frame to draw */
#include "keymap.h"   /* %SOFT-n (093): the row menu's labels */
#endif

#define LINE_MAX_ 16384
static const struct { const char *name; ab_op op; } NAMED[] = {
    {"E", AB_KE}, {"CHS", AB_KCHS}, {"BKSP", AB_KBKSP}, {"ENTER", AB_ENTER},
    {"RDN", AB_RDN}, {"RUP", AB_RUP}, {"XY", AB_XY}, {"LASTX", AB_LASTX},
    {"CLX", AB_CLX}, {"CLSTK", AB_CLSTK},
    {"+", AB_ADD}, {"-", AB_SUB}, {"*", AB_MUL}, {"/", AB_DIV},
    {"EXP", AB_EXP}, {"LN", AB_LN}, {"TENX", AB_TENX}, {"LOG", AB_LOG},
    {"IDIV", AB_IDIV}, {"RMDR", AB_RMDR},
    {"SQ", AB_SQ}, {"SQRT", AB_SQRT}, {"INV", AB_INV}, {"POW", AB_POW}, {"XROOT", AB_XROOT},
    {"PI", AB_PI}, {"DEG", AB_DEG}, {"RAD", AB_RAD}, {"GRAD", AB_GRAD},
    {"SIN", AB_SIN}, {"COS", AB_COS}, {"TAN", AB_TAN},
    {"ASIN", AB_ASIN}, {"ACOS", AB_ACOS}, {"ATAN", AB_ATAN},
    {"SINH", AB_SINH}, {"COSH", AB_COSH}, {"TANH", AB_TANH},
    {"ASINH", AB_ASINH}, {"ACOSH", AB_ACOSH}, {"ATANH", AB_ATANH},
    {"PCT", AB_PCT}, {"PCTCHG", AB_PCTCHG},
    {"HMS", AB_HMS}, {"HMSINV", AB_HMSINV}, {"TODEG", AB_TODEG}, {"TORAD", AB_TORAD},
    {"TOKG", AB_TOKG}, {"TOLB", AB_TOLB}, {"TOC", AB_TOC}, {"TOF", AB_TOF},
    {"TOCM", AB_TOCM}, {"TOIN", AB_TOIN}, {"TOL", AB_TOL}, {"TOGAL", AB_TOGAL},
    {"TOKM", AB_TOKM}, {"TOMILE", AB_TOMILE}, {"FACT", AB_FACT}, {"NCR", AB_NCR}, {"NPR", AB_NPR},
    {"RAND", AB_RAND}, {"SEED", AB_SEED}, {"IP", AB_IP}, {"FP", AB_FP}, {"INTG", AB_INTG},
    {"RND", AB_RND}, {"ABS", AB_ABS}, {"SGN", AB_SGN}, {"TOPOL", AB_TOPOL}, {"TOREC", AB_TOREC},
    {"ALL", AB_SETALL},
    {"DEC", AB_DEC}, {"HEX", AB_HEX}, {"OCT", AB_OCT}, {"BIN", AB_BIN},
    {"HA", AB_KA}, {"HB", AB_KB}, {"HC", AB_KC}, {"HD", AB_KD}, {"HE", AB_KE_HEX}, {"HF", AB_KF},
    {"CI", AB_KI}, {"CA", AB_KTHETA}, {"XIY", AB_XIY}, {"RTA", AB_RTA}, {"ARG", AB_ARG},
    {"[", AB_KVEC}, {",", AB_KCOMMA},
    {"PRGM", AB_PRGM}, {"RTN", AB_RTN}, {"RS", AB_RS}, {"PSE", AB_PSE}, {"SST", AB_SST},
    {"BST", AB_BST}, {"CLPGM", AB_CLPGM}, {"C", AB_CANCEL},
    {"EQN", AB_EQN}, {"EQDROP", AB_EQDROP}, {"EQSTORE", AB_EQSTORE} /* 082 */, {"EQTOP", AB_EQTOP} /* EQN LIST's NEW (tutor #4941) */, {"SPACE", AB_KSPACE}, {"=", AB_KEQ}, {"INF", AB_KINF} /* 070: ∞ */, {"()", AB_KPAREN}, {"<", AB_KLEFT}, {">", AB_KRIGHT},
    {"AND", AB_AND}, {"XOR", AB_XOR}, {"OR", AB_OR}, {"NOT", AB_NOT}, {"NAND", AB_NAND}, {"NOR", AB_NOR},
    {"SIGMA+", AB_SIGMAPLUS}, {"SIGMA-", AB_SIGMAMINUS}, {"CLSIGMA", AB_CLSIGMA},
    {"XBAR", AB_XBAR}, {"YBAR", AB_YBAR}, {"XWBAR", AB_XWBAR}, {"SX", AB_SX}, {"SY", AB_SY},
    {"PSX", AB_PSX}, {"PSY", AB_PSY}, {"XHAT", AB_XHAT}, {"YHAT", AB_YHAT}, {"CORR", AB_CORR},
    {"SLOPE", AB_SLOPE}, {"YINT", AB_YINT}, {"NSUM", AB_NSUM}, {"SUMX", AB_SUMX},
    {"SUMY", AB_SUMY}, {"SUMX2", AB_SUMX2}, {"SUMY2", AB_SUMY2}, {"SUMXY", AB_SUMXY},
    {"CUBE", AB_CUBE}, {"CBRT", AB_CBRT}, {"ENGL", AB_ENGL}, {"ENGR", AB_ENGR}, {"EXPM1", AB_EXPM1}, {"LN1P", AB_LN1P}, {"TWOX", AB_TWOX}, {"LOG2", AB_LOG2},
    {"CLALL", AB_CLALL}, {"CLEQN", AB_CLEQN}, {"BEEP", AB_BEEP},
    {"ANS", AB_ANS}, {"HUP", AB_HUP}, {"HDOWN", AB_HDOWN},     /* unit 029 */
    {"SHOW", AB_SHOW},                                          /* unit 030 */
    {"SEL", AB_SEL}, {"ROWCOPY", AB_COPY}, {"ROWSHOW", AB_ROWSHOW}, {"ROWFRAC", AB_ROWFRAC}, {"ROWINFO", AB_ROWINFO},
    {"ROWEDIT", AB_ROWEDIT},                                    /* unit 093 */
    {"CASEVAL", AB_CASEVAL},                                    /* unit 094: EVAL on SOLVE's report (abacus #14168) */
    {"CASSTEPS", AB_CASSTEPS},                                  /* unit 095: STEPS (abacus #14239) */
    {"MATNEW", AB_MATNEW}, {"MATEDIT", AB_MATEDIT}, {"MATDET", AB_MATDET}, {"MATTRN", AB_MATTRN},  /* T371: MATRIX's keys */
    {"MATINV", AB_MATINV}, {"MATRANK", AB_MATRANK}, {"MATRREF", AB_MATRREF}, {"MATLSOLVE", AB_MATLSOLVE},
    {"MATDOT", AB_MATDOT}, {"MATCROSS", AB_MATCROSS}, {"MATNORM", AB_MATNORM}, {"MATPROJ", AB_MATPROJ},
    {"MATEIGEN", AB_MATEIGEN}, {"MATEIGVC", AB_MATEIGVC},
    {"ERF", AB_ERF}, {"ERFC", AB_ERFC}, {"NCDF", AB_NCDF}, {"NCDFC", AB_NCDFC}, {"NCDFINV", AB_NCDFINV},    /* unit 097 (#14274) */
    {"TABLE", AB_TABLE}, {"TSTART", AB_TSTART}, {"TSTEP", AB_TSTEP}, {"TUP", AB_TUP}, {"TDOWN", AB_TDOWN},   /* 032 */
    {"GRAPH", AB_GRAPH}, {"XMIN", AB_XMIN}, {"XMAX", AB_XMAX}, {"YMIN", AB_YMIN}, {"YMAX", AB_YMAX},       /* 033 */
    {"AUTO", AB_GAUTO}, {"GLEFT", AB_GLEFT}, {"GRIGHT", AB_GRIGHT},
};

/* The last error any key returned in the current vector, for %ERR (unit 012). */
static abn_status last_err;
/* X as SAVEX found it, for %SAMEX (unit 014: an equation against the keyboard path). */
static ab_val saved_x;

/* Unit 016's harness switches: AB_SAVELOAD=1 saves and loads after every key (and checks that
   save, load, save gives the same bytes); AB_SLICE=n runs every program in slices of n lines. */
static int env_saveload;
static long env_slice;
static bool drawn_census;           /* unit 103: AB_DRAWN_CENSUS, every key's frame drawn and its boxes printed */
static uint8_t *img;            /* the image SAVE made (grown as needed: a device has little RAM) */
static size_t img_len, img_cap;
static uint8_t *mark;           /* a second image, MARK's, for %SAMEMARK */
static size_t mark_len;

static uint8_t *himg;           /* the harness switches' own image, apart from SAVE's (abacus's
                                   016/017 review: sharing one let the switch overwrite SAVE's) */
static size_t himg_len, himg_cap;

static bool buf_save(const ab_calc *c, uint8_t **buf, size_t *len, size_t *cap)
{
    size_t n = ab_state_save(c, NULL, 0);
    if (n == 0) return false;
    if (n > *cap) {
        uint8_t *b = realloc(*buf, n);
        if (!b) return false;
        *buf = b;
        *cap = n;
    }
    *len = ab_state_save(c, *buf, *cap);
    return *len == n;
}

static bool img_save(const ab_calc *c)
{
    return buf_save(c, &img, &img_len, &img_cap);
}

/* Unit 018: with a store, the harness's images go through its two slots (store.h) and must come
   back byte for byte, and what is loaded is what came back: on the device its flash partition
   (device_main sets vectors_flash), on the host with AB_STORE=1 a flash in memory. */
const ab_flash *vectors_flash;
static uint8_t *simg;           /* an image as the store gave it back */
static size_t simg_cap;

static const uint8_t *through_store(const uint8_t *b, size_t n)
{
    if (!vectors_flash) return b;
    if (n > simg_cap) {
        uint8_t *g = realloc(simg, n);
        if (!g) return NULL;
        simg = g;
        simg_cap = n;
    }
    if (ab_store_save(vectors_flash, b, (uint32_t)n) != 0) return NULL;
    uint32_t got = ab_store_load(vectors_flash, simg, (uint32_t)simg_cap);
    return got == n && memcmp(simg, b, n) == 0 ? simg : NULL;
}

#ifndef AB_DEVICE
/* the host's flash for AB_STORE: two 64 KB slots of NOR (an erase sets 0xFF, a write clears bits) */
static uint8_t ram_flash[2 * 64 * 1024];

static int rf_erase(void *ctx, uint32_t off, uint32_t len)
{
    (void)ctx;
    if (off + len > sizeof ram_flash) return -1;
    memset(ram_flash + off, 0xFF, len);
    return 0;
}

static int rf_write(void *ctx, uint32_t off, const void *src, uint32_t len)
{
    (void)ctx;
    if (off + len > sizeof ram_flash) return -1;
    for (uint32_t i = 0; i < len; i++) ram_flash[off + i] &= ((const uint8_t *)src)[i];
    return 0;
}

static int rf_read(void *ctx, uint32_t off, void *dst, uint32_t len)
{
    (void)ctx;
    if (off + len > sizeof ram_flash) return -1;
    memcpy(dst, ram_flash + off, len);
    return 0;
}

static const ab_flash host_flash = {NULL, 4096, sizeof ram_flash / 2, rf_erase, rf_write, rf_read, NULL};
#endif

/* The harness's save and load: its own buffer, through the store when there is one. */
static bool harness_saveload(ab_calc *c)
{
    const uint8_t *back;
    uint16_t beeps = c->beeps;      /* the BEEP count is the device's to read, not state (unit 027) */
    uint8_t dropped = c->load_dropped;  /* unit 112: what the line's own LOAD dropped, kept for %DROPPED; this round
                                       trip's load must drop nothing: keys leave no stale position (true from 113 on: 112's edits
                                       and RTN, GTO, XEQ under a waiting SOLVE did; load_fuzz's walk, 14 starts) */
    bool ok = buf_save(c, &himg, &himg_len, &himg_cap) && (back = through_store(himg, himg_len)) != NULL &&
              ab_state_load(c, back, himg_len) == ABN_OK && !c->load_dropped;
    c->beeps = beeps;
    c->load_dropped = dropped;
    return ok;
}

static ab_calc calc;            /* 106 KB: off the stack, and the only one on a device */

#ifdef AB_DEVICE
/* A file the vectors name, from the device's flash bundle (tests/device/main/device_main.c). */
bool device_file(const char *path, const uint8_t **data, size_t *len);
#endif

#ifdef AB_DEVICE
/* The runner's calculator, for the device test's other steps (a device has room for one). */
ab_calc *vectors_calc(void)
{
    return &calc;
}
#endif

static abn_status do1(ab_calc *c, ab_op op, int arg)
{
    abn_status st = ab_do_arg(c, op, arg);
    while (env_slice > 0 && c->stop == AB_STOP_SLICE) {
        /* the device's loop; with AB_SAVELOAD too, a save and load at every slice stop (a device
           that sleeps mid-run) */
        if (env_saveload && !harness_saveload(c)) return ABN_BAD_IMAGE;
        st = ab_continue(c);
    }
    if (st != ABN_OK) last_err = st;
    return st;
}

static const char *const STATUS_NAMES[] = {"OK", "DIV_ZERO", "RANGE", "BAD_TEXT", "DOMAIN", "INEXACT",
                                           "CLAMPED", "NONEXISTENT", "XEQ_OVERFLOW", "DUP_LABEL",
                                           "MEMORY_FULL", "NONPROGRAMMABLE", "BUDGET", "NO_ROOT",
                                           "SELECT_FN", "NESTED", "SYNTAX", "INVALID_VAR",
                                           "NO_SOLUTION", "MULT_SOLUTION", "INTERRUPTED",
                                           "BAD_IMAGE", "OVERFLOW", "UNDERFLOW", "RPN_ONLY", "STU_ONLY",
                                           "NO_EQN", "NO_VAR", "CAS_TOO_LONG", "CAS_NO_ROOM", "CAS_UNSUPPORTED",
                                           "CAS_COPY", "TOO_DEEP", "CAS_NOT_POLY", "CAS_NOT_NUMERIC",
                                           "CAS_NOT_INTEGRABLE", "CAS_EXPR_ONLY", "CAS_IMPROPER", "CAS_UNDEFINED",
                                           "CAS_BOUND_LETTER", "CAS_BOUND_REAL", "CAS_UNDECIDED", "CAS_NO_CLOSED",
                                           "CAS_BAD_BOUND", "CAS_WHERE", "NOT_IN_EQN", "EXPR_FULL", "NOT_NUMBER", "OLDER_FW",
                                           "CAS_CONDITION", "NO_REGISTER",   /* (099) */
                                           "MAT_SIZE", "MAT_SINGULAR", "MAT_UNLIKE", "MAT_NOT_NUMERIC"};   /* (T371) */
_Static_assert(sizeof STATUS_NAMES / sizeof STATUS_NAMES[0] == ABN_STATUS_LAST + 1, "a name for every status (056)");

/* Applies one key token. Returns 0, or -1 for an unknown token. */
static int apply_token(ab_calc *c, const char *tok, int *errors)
{
    for (size_t i = 0; i < sizeof NAMED / sizeof NAMED[0]; i++) {
        if (strcmp(tok, NAMED[i].name) == 0) {
            if (do1(c, NAMED[i].op, 0) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    static const struct { const char *prefix; ab_op op; } STORE[] = {
        {"STO:", AB_STO}, {"RCL:", AB_RCL}, {"STO+:", AB_STOADD}, {"STO-:", AB_STOSUB},
        {"STO*:", AB_STOMUL}, {"STO/:", AB_STODIV}, {"RCL+:", AB_RCLADD}, {"RCL-:", AB_RCLSUB},
        {"RCL*:", AB_RCLMUL}, {"RCL/:", AB_RCLDIV}, {"XVAR:", AB_XVAR}, {"VIEW:", AB_VIEW},
        {"INPUT:", AB_INPUT}, {"SOLVE:", AB_SOLVE}, {"INTEG:", AB_INTEG}, {"TVAR:", AB_TVAR},
        {"ROWSTO:", AB_ROWSTO}};                /* (093) */
    for (size_t i = 0; i < sizeof STORE / sizeof STORE[0]; i++) {
        size_t n = strlen(STORE[i].prefix);
        if (strncmp(tok, STORE[i].prefix, n) == 0) {
            const char *v = tok + n;
            int code;
            if (v[0] >= 'A' && v[0] <= 'Z' && v[1] == '\0') code = AB_VAR_A + (v[0] - 'A');
            else if (strcmp(v, "(I)") == 0) code = AB_VAR_IND_I;
            else if (strcmp(v, "(J)") == 0) code = AB_VAR_IND_J;
            else if (strcmp(v, "i") == 0) code = AB_VAR_SI;             /* unit 025: the 33s's i */
            else if (strcmp(v, "(i)") == 0) code = AB_VAR_IND_I;        /* (i): the index in 33s mode */
            else return -1;
            if (do1(c, STORE[i].op, code) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    static const struct { const char *name; ab_op op; int arg; } FRACT[] = {
        {"FDISP", AB_FDISP, 0}, {"/C", AB_SETC, 0}, {"RCL/C", AB_RCLC, 0},
        {"MATLEFT", AB_MATMOVE, 0}, {"MATRIGHT", AB_MATMOVE, 1}, {"MATUP", AB_MATMOVE, 2},       /* T371: the editor's bar */
        {"MATDOWN", AB_MATMOVE, 3}, {"MATDONE", AB_MATDONE, 0}, {"MAT+ROW", AB_MATSIZE, 0}, {"MAT+COL", AB_MATSIZE, 1},
        {"MAT-ROW", AB_MATSIZE, 2}, {"MAT-COL", AB_MATSIZE, 3}};
    for (size_t i = 0; i < sizeof FRACT / sizeof FRACT[0]; i++) {
        if (strcmp(tok, FRACT[i].name) == 0) {
            if (do1(c, FRACT[i].op, FRACT[i].arg) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    /* unit 040: the open graph's tools: the zooms by their 50g names, GMOVE:n (a numpad digit, +10 for ten
       pixels), GTRACE, GMARK, ZFACT:n, and the function tools */
    {
        static const char *const Z[AB_Z_N] = {"ZIN", "ZOUT", "BOXZ", "CNTR", "ZAUTO", "HZIN", "HZOUT", "VZIN", "VZOUT",
                                              "ZLAST", "ZDFLT", "ZDECI", "ZINTG", "ZSQR", "ZTRIG"};
        static const char *const F[AB_F_N] = {"ROOT", "GSLOPE", "EXTR", "AREA", "F(X)", "TANL"};   /* GSLOPE: SLOPE is L.R.'s */
        for (int k = 0; k < AB_Z_N; k++)
            if (!strcmp(tok, Z[k])) {
                if (do1(c, AB_GZOOM, k) != ABN_OK) (*errors)++;
                return 0;
            }
        for (int k = 0; k < AB_F_N; k++)
            if (!strcmp(tok, F[k])) {
                if (do1(c, AB_GFCN, k) != ABN_OK) (*errors)++;
                return 0;
            }
        if (!strcmp(tok, "GTRACE") || !strcmp(tok, "GMARK")) {
            if (do1(c, tok[1] == 'T' ? AB_GTRACE : AB_GMARK, 0) != ABN_OK) (*errors)++;
            return 0;
        }
        if (!strncmp(tok, "GMOVE:", 6) || !strncmp(tok, "ZFACT:", 6)) {
            if (do1(c, tok[0] == 'G' ? AB_GMOVE : AB_GFACT, atoi(tok + 6)) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    /* unit 039: CMPLX:op, the 33s's CMPLX prefix then the operator (by the runner's own name for it) */
    if (strncmp(tok, "CMPLX:", 6) == 0) {
        static const char *const CXP[AB_CXP_N] = {"+", "-", "*", "/", "POW", "CHS", "INV", "LN", "EXP", "SIN", "COS", "TAN"};
        for (int k = 0; k < AB_CXP_N; k++) {
            if (strcmp(tok + 6, CXP[k]) == 0) {
                if (do1(c, AB_CMPLX, k) != ABN_OK) (*errors)++;
                return 0;
            }
        }
        return -1;
    }
    /* unit 011: program keys. LBL:A; XEQ:A or XEQ:A005; GTO:A or GTO:A005; GTO.:A005 (the
       pointer-only form); GTO.. (PRGM TOP); SF:n CF:n FS?:n; ISG:A DSE:(I); X<Y? X=0? etc. */
    {
        static const struct { const char *prefix; ab_op op; } TGT[] = {
            {"XEQ:", AB_XEQ}, {"GTO.:", AB_GTOPOS}, {"GTO:", AB_GTO}};
        for (size_t i = 0; i < sizeof TGT / sizeof TGT[0]; i++) {
            size_t n = strlen(TGT[i].prefix);
            if (strncmp(tok, TGT[i].prefix, n) == 0) {
                const char *v = tok + n;
                if (strcmp(v, "(I)") == 0 || strcmp(v, "(J)") == 0 || strcmp(v, "(i)") == 0) {
                    /* XEQ (I), GTO (I): the label the index names (unit 012); (i) in 33s mode */
                    if (do1(c, TGT[i].op, v[1] == 'J' ? AB_TGT_IND_J : AB_TGT_IND_I) != ABN_OK) (*errors)++;
                    return 0;
                }
                if (v[0] < 'A' || v[0] > 'Z') return -1;
                int line = v[1] ? atoi(v + 1) : 0;
                if (v[1] && (strlen(v + 1) != 3 || line < 1)) return -1;
                if (do1(c, TGT[i].op, (v[0] - 'A') * 1000 + line) != ABN_OK) (*errors)++;
                return 0;
            }
        }
        if (strncmp(tok, "REG:", 4) == 0 && tok[4] && strchr("XYZT", tok[4]) && !tok[5]) {
            /* in an equation: R-down's menu, the register chosen (unit 015) */
            if (do1(c, AB_KREG, (int)(strchr("XYZT", tok[4]) - "XYZT")) != ABN_OK) (*errors)++;
            return 0;
        }
        /* unit 016: the state image and the device's calls */
        if (strcmp(tok, "SAVE") == 0) {
            if (!img_save(c)) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "SAVEROWS") == 0) {     /* unit 089: the device's save, the page with it (LOAD reads it back) */
            size_t n = ab_state_save_rows(c, NULL, 0);
            uint8_t *b = n ? realloc(img, n) : NULL;
            if (!b) {
                (*errors)++;
                return 0;
            }
            img = b;
            img_cap = n;
            img_len = ab_state_save_rows(c, img, img_cap);
            if (img_len != n) (*errors)++;
            return 0;
        }
        if (strncmp(tok, "ROWNEXT:", 8) == 0) { /* unit 089 (tests): the next row's serial */
            ab_rows_set_next(c, (uint32_t)strtoul(tok + 8, NULL, 0));
            return 0;
        }
        if (strcmp(tok, "MARK") == 0) {
            size_t n = ab_state_save(c, NULL, 0);
            free(mark);
            mark = malloc(n ? n : 1);
            mark_len = mark ? ab_state_save(c, mark, n) : 0;
            return 0;
        }
        if (strcmp(tok, "LOAD") == 0) {
            abn_status st = ab_state_load(c, img, img_len);
            if (st != ABN_OK) {
                last_err = st;
                (*errors)++;
            }
            return 0;
        }
#ifdef AB_DEVICE
        if (strncmp(tok, "LOADFILE:", 9) == 0) {
            /* on a device the file is in the flash bundle (tests/device) */
            const uint8_t *data;
            size_t n;
            if (!device_file(tok + 9, &data, &n)) return -1;
            abn_status st = ab_state_load(c, data, n);
            if (st != ABN_OK) {
                last_err = st;
                (*errors)++;
            }
            return 0;
        }
#endif
        if (strncmp(tok, "SAVEFILE:", 9) == 0 || strncmp(tok, "LOADFILE:", 9) == 0) {
            FILE *f = fopen(tok + 9, tok[0] == 'S' ? "wb" : "rb");
            if (!f) return -1;
            if (tok[0] == 'S') {
                if (!img_save(c) || fwrite(img, 1, img_len, f) != img_len) (*errors)++;
            } else {
                long n;
                fseek(f, 0, SEEK_END);
                n = ftell(f);
                fseek(f, 0, SEEK_SET);
                if (n <= 0 || (size_t)n > img_cap) {
                    uint8_t *b = realloc(img, (size_t)(n > 0 ? n : 1));
                    if (!b) return -1;
                    img = b;
                    img_cap = (size_t)(n > 0 ? n : 1);
                }
                img_len = fread(img, 1, (size_t)(n > 0 ? n : 0), f);
                abn_status st = ab_state_load(c, img, img_len);
                if (st != ABN_OK) {
                    last_err = st;
                    (*errors)++;
                }
            }
            fclose(f);
            return 0;
        }
        if (strncmp(tok, "CORRUPT:", 8) == 0) {    /* flip a bit of byte k (no image: nothing) */
            if (img_len) img[(size_t)atol(tok + 8) % img_len] ^= 0x01;
            return 0;
        }
        if (strncmp(tok, "TRUNC:", 6) == 0) {
            size_t n = (size_t)atol(tok + 6);
            if (n < img_len) img_len = n;
            return 0;
        }
        if (strncmp(tok, "DROPSEC:", 8) == 0) {  /* unit 090: section n taken out (its length, the total, the CRC
                                                   redone), so an image relabelled older holds only what that version
                                                   knew (an STU image's T_BARE, 24, under IMGVER:16) */
            unsigned want = (unsigned)atoi(tok + 8);
            size_t at = 12;
            while (img_len >= 16 && at + 6 <= img_len - 4) {
                unsigned tag = (unsigned)(img[at] | img[at + 1] << 8);
                size_t size = (size_t)img[at + 2] | (size_t)img[at + 3] << 8 | (size_t)img[at + 4] << 16 |
                              (size_t)img[at + 5] << 24;
                if (at + 6 + size > img_len - 4) break;
                if (tag == want) {
                    memmove(img + at, img + at + 6 + size, img_len - (at + 6 + size));
                    img_len -= 6 + size;
                    for (int i = 0; i < 4; i++) img[8 + i] = (uint8_t)(img_len >> (8 * i));
                    break;
                }
                at += 6 + size;
            }
            goto fixcrc;
        }
        if (strncmp(tok, "IMGVER:", 7) == 0) {   /* another version, CRC redone */
            unsigned v = (unsigned)atoi(tok + 7);
            if (img_len < 6) return 0;
            img[4] = (uint8_t)v;
            img[5] = (uint8_t)(v >> 8);
            goto fixcrc;
        }
        if (strcmp(tok, "FIXCRC") == 0) {     /* the checksum made right again */
            if (img_len < 4) return 0;
        fixcrc: {
                uint32_t k = ab_crc32(img, img_len - 4);
                for (int i = 0; i < 4; i++) img[img_len - 4 + (size_t)i] = (uint8_t)(k >> (8 * i));
            }
            return 0;
        }
        if (strncmp(tok, "SETBYTE:", 8) == 0) {    /* SETBYTE:offset:value */
            char *colon = strchr(tok + 8, ':');
            if (!colon) return -1;
            if (img_len) img[(size_t)atol(tok + 8) % img_len] = (uint8_t)atoi(colon + 1);
            return 0;
        }
        if (strncmp(tok, "BUDGET:", 7) == 0) {  /* the device's budget of lines per run */
            c->budget = atol(tok + 7);
            return 0;
        }
        if (strncmp(tok, "SLICE:", 6) == 0) {
            c->slice = atol(tok + 6);
            return 0;
        }
        if (strncmp(tok, "DELLBL:", 7) == 0 && tok[7] >= 'A' && tok[7] <= 'Z' && !tok[8]) {
            abn_status st = ab_prog_delete_label(c, tok[7] - 'A');    /* unit 113: the PGM catalog's CLEAR (app.c) */
            if (st != ABN_OK) {
                last_err = st;
                (*errors)++;
            }
            return 0;
        }
        if (strcmp(tok, "CONT") == 0) {
            abn_status st = ab_continue(c);
            if (st != ABN_OK) {
                last_err = st;
                (*errors)++;
            }
            return 0;
        }
        if (strcmp(tok, "INTERRUPT") == 0) {
            ab_interrupt(c);
            return 0;
        }
        if (strncmp(tok, "INTR:", 5) == 0) {   /* an interrupt arriving after n lines (tests) */
            c->intr_after = atol(tok + 5);
            return 0;
        }
        if (strncmp(tok, "MODEL:", 6) == 0) {   /* the mode op with any argument (unit 017) */
            if (do1(c, AB_MODEL, atoi(tok + 6)) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "STU") == 0 || strcmp(tok, "ALG") == 0 || strcmp(tok, "RPN") == 0) {   /* unit 029 */
            abn_status st = tok[0] == 'S' ? do1(c, AB_MODEL, AB_MODEL_STU) : do1(c, AB_ENTRYM, tok[0] == 'A');
            if (st != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "MODE33") == 0 || strcmp(tok, "MODE35") == 0) {   /* unit 017 */
            if (do1(c, AB_MODEL, tok[5] == '3' ? 33 : 35) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "MEMCLR") == 0) {
            ab_memory_clear(c);
            return 0;
        }
        if (strcmp(tok, "SOLVE") == 0) {      /* SOLVE with no letter: a built-in solver shown */
            if (do1(c, AB_SOLVE, -1) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "RSALL") == 0) {       /* answer every equation prompt with R/S (runner) */
            while (c->eqn_pending && c->stop == AB_STOP_INPUT)
                if (do1(c, AB_RS, 0) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "SAVEX") == 0) {       /* remember X (a runner token, not a key) */
            saved_x = c->x;
            return 0;
        }
        if (strcmp(tok, "XEQ") == 0) {         /* in Equation mode: evaluate the equation shown */
            if (do1(c, AB_XEQ, AB_TGT_EQN) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strncmp(tok, "EQ:", 3) == 0) {     /* an equation's text, added to the list (unit 014) */
            /* a number still being typed ends as the EQN key ends it on the device (abacus #12192): without this, its
               entry stayed open across EQDROP and the next digit typed over the expression in X */
            if (c->entry.active && !c->prgm && !c->alg) {      /* (in program entry the number is a line of its own) */
                if (c->eqn_mode) do1(c, AB_EQN, 0);
                do1(c, AB_EQN, 0);
            }
            abn_status st = ab_eqn_add(c, tok + 3);
            if (st != ABN_OK) {
                (*errors)++;
                last_err = st;
            }
            return 0;
        }
        if (strncmp(tok, "FN=:", 4) == 0) {
            const char *v = tok + 4;
            int a;
            if (strcmp(v, "(I)") == 0 || strcmp(v, "(i)") == 0) a = AB_TGT_IND_I;
            else if (strcmp(v, "(J)") == 0) a = AB_TGT_IND_J;
            else if (v[0] >= 'A' && v[0] <= 'Z' && !v[1]) a = v[0] - 'A';
            else return -1;
            if (do1(c, AB_FN, a) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strcmp(tok, "GTO..") == 0) {
            if (do1(c, AB_GTOPOS, AB_PC_TOP) != ABN_OK) (*errors)++;
            return 0;
        }
        if (strncmp(tok, "LBL:", 4) == 0) {
            if (tok[4] < 'A' || tok[4] > 'Z' || tok[5]) return -1;
            if (do1(c, AB_LBL, tok[4] - 'A') != ABN_OK) (*errors)++;
            return 0;
        }
        static const struct { const char *prefix; ab_op op; } FLG[] = {
            {"SF:", AB_SF}, {"CF:", AB_CF}, {"FS?:", AB_FS}};
        for (size_t i = 0; i < sizeof FLG / sizeof FLG[0]; i++) {
            size_t n = strlen(FLG[i].prefix);
            if (strncmp(tok, FLG[i].prefix, n) == 0 && isdigit((unsigned char)tok[n])) {
                if (do1(c, FLG[i].op, atoi(tok + n)) != ABN_OK) (*errors)++;
                return 0;
            }
        }
        static const struct { const char *prefix; ab_op op; } LOOP[] = {{"ISG:", AB_ISG}, {"DSE:", AB_DSE}};
        for (size_t i = 0; i < 2; i++) {
            if (strncmp(tok, LOOP[i].prefix, 4) == 0) {
                const char *v = tok + 4;
                int code;
                if (v[0] >= 'A' && v[0] <= 'Z' && v[1] == '\0') code = AB_VAR_A + (v[0] - 'A');
                else if (strcmp(v, "(I)") == 0 || strcmp(v, "(i)") == 0) code = AB_VAR_IND_I;
                else if (strcmp(v, "(J)") == 0) code = AB_VAR_IND_J;
                else if (strcmp(v, "i") == 0) code = AB_VAR_SI;
                else return -1;
                if (do1(c, LOOP[i].op, code) != ABN_OK) (*errors)++;
                return 0;
            }
        }
        static const char *const REL[] = {"!=", "<=", "<", ">", ">=", "="};
        if (tok[0] == 'X' && strlen(tok) >= 4 && tok[strlen(tok) - 1] == '?') {
            char rel[4] = "";
            char other = tok[strlen(tok) - 2];
            size_t rl = strlen(tok) - 3;
            if (rl < 1 || rl > 2 || (other != 'Y' && other != '0')) return -1;
            memcpy(rel, tok + 1, rl);
            rel[rl] = '\0';
            for (int r = 0; r < 6; r++) {
                if (strcmp(rel, REL[r]) == 0) {
                    if (do1(c, AB_TEST, r + (other == '0' ? 6 : 0)) != ABN_OK) (*errors)++;
                    return 0;
                }
            }
            return -1;
        }
    }
    if (strncmp(tok, "SUF:", 4) == 0) {
        int b = tok[4] == 'b' ? 2 : tok[4] == 'o' ? 8 : tok[4] == 'd' ? 10 : tok[4] == 'h' ? 16 : 0;
        if (!b || tok[5]) return -1;
        if (do1(c, AB_SUF, b) != ABN_OK) (*errors)++;
        return 0;
    }
    if (strncmp(tok, "FRACFMT:", 8) == 0 && tok[8] >= '0' && tok[8] <= '9' && !tok[9]) {   /* unit 019 */
        if (do1(c, AB_FRACFMT, tok[8] - '0') != ABN_OK) (*errors)++;
        return 0;
    }
    if (strncmp(tok, "CLVAR:", 6) == 0) {      /* CLVARx with its three-digit address (unit 021) */
        const char *v = tok + 6;
        if (strlen(v) != 3 || !isdigit((unsigned char)v[0]) || !isdigit((unsigned char)v[1]) ||
            !isdigit((unsigned char)v[2]))
            return -1;
        if (do1(c, AB_CLVARX, atoi(v)) != ABN_OK) (*errors)++;
        return 0;
    }
    if (strcmp(tok, "CLVARS") == 0) {
        if (do1(c, AB_CLVARS, 0) != ABN_OK) (*errors)++;
        return 0;
    }
    {   /* CAS 004: CASD:v CASCOL:v CASSUB:v (a variable A-Z), CASSIMP, CASEXP; 056: CASDEF:v (then the two bounds) */
        static const struct { const char *t; ab_op op; bool var; } CAS[] = {
            {"CASD:", AB_CASD, true}, {"CASCOL:", AB_CASCOL, true}, {"CASSUB:", AB_CASSUB, true},
            {"CASSOLVE:", AB_CASSOLVE, true}, {"CASINT:", AB_CASINT, true}, {"CASFACT:", AB_CASFACT, true},   /* 048 */
            {"CASDEF:", AB_CASDEF, true},                                                                       /* 056 */
            {"CASQUOT:", AB_CASQUOT, true}, {"CASGCD:", AB_CASGCD, true}, {"CASCANCL:", AB_CASCANCL, true},  /* 057 */
            {"CASSUM:", AB_CASSUM, true},                                                                       /* 070 */
            {"CASSIMP", AB_CASSIMP, false}, {"CASEXP", AB_CASEXP, false},
            {"CASCPLX", AB_CASCPLX, false}};                                                                    /* 076 */
        for (size_t i = 0; i < sizeof CAS / sizeof CAS[0]; i++) {
            size_t n = strlen(CAS[i].t);
            if (strncmp(tok, CAS[i].t, n) != 0) continue;
            if (CAS[i].var ? !(tok[n] >= 'A' && tok[n] <= 'Z' && !tok[n + 1]) : tok[n] != 0) return -1;
            if (do1(c, CAS[i].op, CAS[i].var ? tok[n] - 'A' : 0) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    if (strncmp(tok, "CONST:", 6) == 0) {
        int k = ab_const_index(tok + 6);
        if (k < 0) return -1;
        if (do1(c, AB_CONST, k) != ABN_OK) (*errors)++;
        return 0;
    }
    static const struct { const char *prefix; ab_op op; } SETTING[] = {
        {"FIX", AB_SETFIX}, {"SCI", AB_SETSCI}, {"ENG", AB_SETENG}};
    for (size_t i = 0; i < sizeof SETTING / sizeof SETTING[0]; i++) {
        size_t n = strlen(SETTING[i].prefix);
        if (strncmp(tok, SETTING[i].prefix, n) == 0 && isdigit((unsigned char)tok[n])) {
            int digits = atoi(tok + n);
            if (digits > AB_FMT_N_MAX) return -1;
            if (do1(c, SETTING[i].op, digits) != ABN_OK) (*errors)++;
            return 0;
        }
    }
    for (const char *p = tok; *p; p++)
        if (!isdigit((unsigned char)*p) && *p != '.') return -1;
    for (const char *p = tok; *p; p++) {
        ab_op op = (*p == '.') ? AB_KPOINT : (ab_op)(AB_K0 + (*p - '0'));
        if (do1(c, op, 0) != ABN_OK) (*errors)++;
    }
    return 0;
}

/* ---- unit 089: the rows' dump (work/worksheet-1-rows.md, the %ROW directives; abacus #13990) ---- */
_Static_assert(AB_OPNAMES_N == AB_OP_LAST + 1, "tests/opnames.h is core/calc.h's (scripts/gen_opnames.py)");

static void row_opname(const ab_row *r, char *out, size_t n)
{
    const char *nm = r->op == AB_ROW_OP_NUM ? "NUM" : r->op == AB_ROW_OP_ALG ? "ALG" :
                     r->op < AB_OPNAMES_N ? AB_OPNAMES[r->op] : "?";
    snprintf(out, n, "%s%s", nm, (r->flags & AB_ROWF_PART2) ? ".2" : "");
}

static void spaces_out(char *t)
{
    for (char *q = t; *q; q++)
        if (*q == ' ') *q = '_';
}

/* VALUE: a number as the engine writes it, C:re,im, V:a,b,c, E:text, L:A */
static bool row_value(const ab_row *r, ab_val *v, char *out, size_t n)
{
    char t[AB_EQN_LEN], a[ABN_TEXT_MAX], b[ABN_TEXT_MAX], d[ABN_TEXT_MAX];
    if (!ab_val_decode(r->val, r->vlen, v, t, sizeof t)) {
        snprintf(out, n, "?");
        return false;
    }
    abn_to_text(&v->re, a, sizeof a);
    abn_to_text(&v->im, b, sizeof b);
    abn_to_text(&v->p3, d, sizeof d);
    if (v->kind == AB_REAL) snprintf(out, n, "%s", a);
    else if (v->kind == AB_COMPLEX) snprintf(out, n, "C:%s,%s", a, b);
    else if (v->kind == AB_VECTOR) snprintf(out, n, v->len == 1 ? "V:%s" : v->len == 2 ? "V:%s,%s" : "V:%s,%s,%s", a, b, d);
    else snprintf(out, n, "%s:%s", v->kind == AB_EXPR ? "E" : "L", t);
    spaces_out(out);
    return true;
}

static void row_links(const ab_row *r, char *out, size_t n)
{
    size_t k = 0;
    out[0] = '\0';
    if (!r->nlink) snprintf(out, n, "-");
    for (int i = 0; i < r->nlink && k < n; i++)
        k += (size_t)snprintf(out + k, n - k, "%s%lu", i ? "," : "", (unsigned long)r->link[i]);
}

/* one number of the expectation against one of the row's, by the normalizer: =, ~ (12 digits) or ^ (8 units) */
static bool num_matches(const char *want_text, const abn *got, char cmp)
{
    char gt[ABN_TEXT_MAX];
    norm w, g;
    abn_to_text(got, gt, sizeof gt);
    if (normalize(want_text, &w) != 0 || normalize(gt, &g) != 0) return false;
    if (cmp == '~') round_norm(&w, 12), round_norm(&g, 12);
    return cmp == '^' ? norm_within_units(&w, &g, 8) : norm_equal(&w, &g);
}

static bool value_matches(const ab_val *v, const char *got_text, const char *want, char cmp)
{
    char buf[AB_EQN_LEN + 8], *el[3];
    int n = 0;
    if (want[0] == 'E' || want[0] == 'L') return strcmp(want, got_text) == 0;
    if (want[0] == 'C' || want[0] == 'V') {
        if (want[1] != ':' || (want[0] == 'C') != (v->kind == AB_COMPLEX) || (want[0] == 'V') != (v->kind == AB_VECTOR))
            return false;
        snprintf(buf, sizeof buf, "%s", want + 2);
        for (char *q = strtok(buf, ","); q && n < 3; q = strtok(NULL, ",")) el[n++] = q;
        if (n != (want[0] == 'C' ? 2 : v->len)) return false;
        for (int j = 0; j < n; j++)
            if (!num_matches(el[j], j == 0 ? &v->re : j == 1 ? &v->im : &v->p3, cmp)) return false;
        return true;
    }
    return v->kind == AB_REAL && num_matches(want, &v->re, cmp);
}

/* "%ROW-k=S:OP:LINKS:VALUE": got is the row's own, with the expected value's text where it matches by value */
static void row_expect(const ab_calc *c, int k, const char *want, char *got, size_t n)
{
    ab_row r;
    ab_val v;
    char op[24], lk[48], val[AB_EQN_LEN + 16];
    if (!ab_rows_get(c, k, &r)) {
        snprintf(got, n, "none");
        return;
    }
    row_opname(&r, op, sizeof op);
    row_links(&r, lk, sizeof lk);
    row_value(&r, &v, val, sizeof val);
    const char *wv = want;
    for (int i = 0; i < 3 && wv; i++) wv = strchr(wv, ':'), wv = wv ? wv + 1 : NULL;
    if (wv && value_matches(&v, val, wv, '=')) snprintf(val, sizeof val, "%s", wv);
    if (snprintf(got, n, "%lu:%s:%s:%s", (unsigned long)r.serial, op, lk, val) >= (int)n)
        got[n - 1] = '\0';                     /* (a value past the buffer is cut: it then can't match) */
}

static void rows_print(const ab_calc *c)
{
    int n = ab_rows_count(c);
    printf("  the page, %d row(s), newest last (dropped %lu):\n", n, (unsigned long)c->rows_dropped);
    for (int k = n; k >= 1; k--) {
        ab_row r;
        ab_val v;
        char op[24], lk[48], val[AB_EQN_LEN + 16];
        if (!ab_rows_get(c, k, &r)) continue;
        row_opname(&r, op, sizeof op);
        row_links(&r, lk, sizeof lk);
        row_value(&r, &v, val, sizeof val);
        printf("    %lu:%s:%s:%s%s\n", (unsigned long)r.serial, op, lk, val, (r.flags & AB_ROWF_MORE) ? " (more read)" : "");
    }
}

static const ab_val *lbl_val(const ab_calc *c, const char *l)
{
    if (l[0] == '@' && ((l[1] >= 'A' && l[1] <= 'Z') || l[1] == 'i') && !l[2])     /* @L: the letter, as @A= reads it */
        return &c->var[l[1] == 'i' ? 26 : l[1] - 'A'];
    if (!strcmp(l, "X")) return &c->x;
    if (!strcmp(l, "Y")) return &c->y;
    if (!strcmp(l, "Z")) return &c->z;
    if (!strcmp(l, "T")) return &c->t;
    if (!strcmp(l, "LASTX")) return &c->lastx;
    if (!strcmp(l, "ANS")) return &c->ans;
    if (l[0] >= 'A' && l[0] <= 'Z' && !l[1]) return &c->var[l[0] - 'A'];
    if (!strcmp(l, "i")) return &c->var[26];
    return NULL;
}

static const ab_val *reg(const ab_calc *c, char r)
{
    switch (r) {
    case 'X': return &c->x;
    case 'Y': return &c->y;
    case 'Z': return &c->z;
    case 'T': return &c->t;
    case 'L': return &c->lastx;
    case 'N': return &c->ans;           /* ANS (unit 029) */
    default: return NULL;
    }
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = '\0';
    return s;
}

/* The ids a file has used, and their lines: a reused id is a malformed file (abacus #6362: cas004's K26 and K27
   were given twice, so a report naming one could not say which) */
static struct seen_id { char *id; int line; } *seen;
static int seen_n, seen_cap;

static void seen_reset(void)
{
    for (int i = 0; i < seen_n; i++) free(seen[i].id);
    seen_n = 0;
}

/* 0 the first time id is given (it is remembered), else the line that gave it first */
static int seen_add(const char *id, int line)
{
    for (int i = 0; i < seen_n; i++)
        if (!strcmp(seen[i].id, id)) return seen[i].line;
    if (seen_n == seen_cap) {
        int cap = seen_cap ? 2 * seen_cap : 256;
        struct seen_id *p = realloc(seen, (size_t)cap * sizeof *p);
        if (!p) return 0;                       /* out of memory: the check is skipped, the vectors still run */
        seen = p, seen_cap = cap;
    }
    size_t n = strlen(id) + 1;
    char *copy = malloc(n);
    if (!copy) return 0;
    memcpy(copy, id, n);
    seen[seen_n].id = copy, seen[seen_n].line = line, seen_n++;
    return 0;
}

#ifndef AB_DEVICE
/* Unit 105 (work/token-parentheses.md, abacus #17900 R4): %LOOK's frames, each vector's after its keys (screen_render,
   the default ui), kept by id, in a file that holds a %LOOK only (no other file pays for a render) */
static struct look { char *id; ls027_frame *f; } *looks;
static int looks_n, looks_cap;
static bool looks_on;

static void looks_reset(void)
{
    for (int i = 0; i < looks_n; i++) free(looks[i].id), free(looks[i].f);
    looks_n = 0;
}

static const ls027_frame *look_of(const char *id)
{
    for (int i = 0; i < looks_n; i++)
        if (!strcmp(looks[i].id, id)) return looks[i].f;
    return NULL;
}

static void look_keep(const char *id, const ab_calc *c)
{
    if (looks_n == looks_cap) {
        int cap = looks_cap ? 2 * looks_cap : 64;
        struct look *p = realloc(looks, (size_t)cap * sizeof *p);
        if (!p) return;                         /* out of memory: a %LOOK naming it reads as no earlier vector */
        looks = p, looks_cap = cap;
    }
    ls027_frame *f = malloc(sizeof *f);
    char *copy = malloc(strlen(id) + 1);
    if (!f || !copy) {
        free(f);
        free(copy);
        return;
    }
    strcpy(copy, id);
    screen_ui ui;
    screen_ui_default(&ui);
    screen_render(c, &ui, f);
    looks[looks_n].id = copy, looks[looks_n].f = f, looks_n++;
}

/* the pixels two frames differ in */
static long look_diff(const ls027_frame *a, const ls027_frame *b)
{
    long n = 0;
    for (int y = 0; y < LS027_H; y++)
        for (int i = 0; i < LS027_ROW_BYTES; i++)
            for (unsigned v = (unsigned)(a->px[y][i] ^ b->px[y][i]); v; v &= v - 1) n++;
    return n;
}
#endif

/* Runs one vectors file from f (opened by the caller, who closes it); name labels the report.
 * Returns 0 when every vector passes, 1 on a failure, 2 on a malformed file. */
int vectors_run(const char *name, FILE *f)
{
    env_saveload = getenv("AB_SAVELOAD") != NULL;
    env_slice = getenv("AB_SLICE") ? atol(getenv("AB_SLICE")) : 0;
    drawn_census = getenv("AB_DRAWN_CENSUS") != NULL;
#ifndef AB_DEVICE
    if (getenv("AB_STORE") && !vectors_flash) vectors_flash = &host_flash;
#endif
    char line[LINE_MAX_];
    int lineno = 0, vectors = 0, vectors_ok = 0, checks = 0, checks_ok = 0;
    seen_reset();
#ifndef AB_DEVICE
    looks_reset();                              /* unit 105: a file that holds a %LOOK keeps its vectors' frames */
    looks_on = false;
    {
        long at = ftell(f);
        while (at >= 0 && !looks_on && fgets(line, sizeof line, f)) looks_on = strstr(line, "%LOOK=") != NULL;
        if (at >= 0) fseek(f, at, SEEK_SET);
    }
#endif
    while (fgets(line, sizeof line, f)) {
        lineno++;
        char *s = trim(line);
        if (!*s || *s == '#') continue;
        char *field[4];
        int nf = 0;
        for (char *p = s; nf < 4; nf++) {
            field[nf] = p;
            if (nf == 3) { nf++; break; }   /* the expectations are the rest of the line: a drawn text may hold | (082) */
            char *bar = strchr(p, '|');
            if (!bar) { nf++; break; }
            *bar = '\0';
            p = bar + 1;
        }
        if (nf != 4) {
            fprintf(stderr, "%s:%d: expected 4 fields\n", name, lineno);
            return 2;
        }
        char *id = trim(field[0]), *keys = trim(field[2]), *expect = trim(field[3]);
        int first = seen_add(id, lineno);
        if (first) {
            fprintf(stderr, "%s:%d: id %s is line %d's already\n", name, lineno, id, first);
            return 2;
        }

        ab_calc *cp = &calc;
#define c (*cp)
        ab_init(&c);
        c.slice = env_slice;
        int op_errors = 0;
        bool holdpse = false;
        last_err = ABN_OK;
        for (char *tok = strtok(keys, " \t"); tok; tok = strtok(NULL, " \t")) {
            if (strcmp(tok, "HOLDPSE") == 0) {
                holdpse = true;         /* see the PSE stops instead of resuming them */
                continue;
            }
            if (apply_token(&c, tok, &op_errors) != 0) {
                fprintf(stderr, "%s:%d: %s: unknown key token '%s'\n", name, lineno, id, tok);
                return 2;
            }
#ifndef AB_DEVICE
            if (drawn_census) {                 /* unit 103: scripts/glyph_frames.py, every key's frame drawn */
                static ls027_frame df;
                screen_ui du;
                screen_ui_default(&du);
                long before = screen_missed;
                screen_render(&c, &du, &df);
                if (screen_missed > before) printf("DRAWN %s:%s %ld\n", name, id, screen_missed - before);
            }
#endif
            /* a PSE stop resumes by itself after the device's pause (unit 012 rule 1): the runner
               plays the device */
            while (!holdpse && c.stop == AB_STOP_PSE)
                if (do1(&c, AB_RS, 0) != ABN_OK) op_errors++;
            if (env_saveload) {
                /* save, load, save: the same bytes, and the loaded calculator goes on (unit 016) */
                size_t n1;
                static uint8_t *b2;
                static size_t c2;
                uint16_t hbeeps = 0;
                uint8_t hdrop = c.load_dropped;     /* unit 112: the line's own LOAD's report, kept for %DROPPED */
                const uint8_t *back = NULL;
                if (!buf_save(&c, &himg, &himg_len, &himg_cap)) {
                    fprintf(stderr, "%s:%d: %s: save failed after '%s'\n", name, lineno, id, tok);
                    op_errors += 1000;
                } else if ((back = through_store(himg, himg_len)) == NULL) {
                    fprintf(stderr, "%s:%d: %s: the store did not give the image back after '%s'\n", name, lineno, id, tok);
                    op_errors += 1000;
                } else if ((hbeeps = c.beeps, ab_state_load(&c, back, himg_len)) != ABN_OK) {
                    fprintf(stderr, "%s:%d: %s: load refused its own image after '%s'\n", name, lineno, id, tok);
                    op_errors += 1000;
                } else if (c.load_dropped) {      /* unit 112: keys leave no position the load must drop (from 113) */
                    fprintf(stderr, "%s:%d: %s: load repaired its own image (%u) after '%s'\n", name, lineno, id,
                            (unsigned)c.load_dropped, tok);
                    op_errors += 1000;
                } else {
                    c.load_dropped = hdrop;
                    n1 = ab_state_save(&c, NULL, 0);
                    if (n1 > c2) {
                        free(b2);
                        b2 = malloc(n1);
                        c2 = b2 ? n1 : 0;
                    }
                    c.beeps = hbeeps;           /* the device's to read, not state (unit 027) */
                    if (!b2 || ab_state_save(&c, b2, c2) != himg_len || memcmp(b2, himg, himg_len) != 0) {
                        fprintf(stderr, "%s:%d: %s: save, load, save differ after '%s'\n", name, lineno, id, tok);
                        op_errors += 1000;
                    }
                }
            }
        }

#ifndef AB_DEVICE
        if (looks_on) look_keep(id, &c);        /* unit 105: before the expectations, which may move the state */
#endif
        if (getenv("AB_IMGCRC") && buf_save(&c, &himg, &himg_len, &himg_cap) && himg_len > 4)   /* the final state's
                                                   identity: its body's CRC (the whole image's is the residue) */
            fprintf(stderr, "%s %08lX\n", id, (unsigned long)ab_crc32(himg, himg_len - 4));
        int want_error = 0;
        char *exps[64];
        int nexp = 0;
        char *say = strstr(expect, "%GSAY=");   /* unit 085: the spoken graph's text, the rest of the line (spaces in it) */
        bool say_eq = false;
        if (!say && (say = strstr(expect, "%EQSAY="))) say_eq = true;   /* unit 086: the equation shown, spoken */
        bool say_alg = false;               /* unit 101: the ALG line X's line shows (the editor's text), spoken */
        if (!say && (say = strstr(expect, "%ALGSAY="))) say_alg = say_eq = true;
        if (say) {
            *say = '\0';
            say += say_alg ? 8 : say_eq ? 7 : 6;
            for (size_t n = strlen(say); n > 0 && (say[n - 1] == ' ' || say[n - 1] == '\t'); n--) say[n - 1] = '\0';
        }
        for (char *ex = strtok(expect, " \t"); ex; ex = strtok(NULL, " \t")) {
            if (strcmp(ex, "ERR") == 0) want_error = 1;
            else if (nexp < 64) exps[nexp++] = ex;
        }
        int vec_ok = want_error ? (op_errors > 0) : (op_errors == 0);
        bool rows_asked = false;                /* unit 089: a failing vector that read rows prints the page */
        if (!vec_ok) {
            if (want_error) printf("FAIL %s: expected an error, none returned\n", id);
            else printf("FAIL %s: %d operation(s) returned an error\n", id, op_errors);
        }
        if (say) {                              /* unit 085: first, so the expectations after it see the state after the call */
            static char words[8192];
            int n;
            if (!say_eq) {
                n = ab_graph_words(&c, words, sizeof words);
            } else {                            /* unit 086: -1 (no words) is the empty text */
                words[0] = '\0';
                if (say_alg)
                    n = ab_alg_words(&c, c.ebuf, words, sizeof words);
                else
                    n = c.eqn_cur >= 0 && c.eqn_cur < c.eqn_count ?
                        ab_eqn_words(&c, c.eqn[c.eqn_cur], c.eqn_model[c.eqn_cur], words, sizeof words) : -1;
                if (n < 0 && !words[0]) n = 0;
            }
            checks++;
            if (n == (int)strlen(words) && strcmp(words, say) == 0) {
                checks_ok++;
            } else {
                vec_ok = 0;
                printf("FAIL %s: expected %%%s=%s, got (%d) %s\n", id, say_alg ? "ALGSAY" : say_eq ? "EQSAY" : "GSAY", say, n, words);
            }
        }
        for (int k = 0; k < nexp; k++) {
            char *ex = exps[k];
            if (ex[0] == '%' && strncmp(ex, "%ROWV-", 6) == 0) {
                /* unit 089: %ROWV-k~VALUE or ^VALUE (or =), a row's value alone */
                char *cmpp = strpbrk(ex + 6, "=~^");
                ab_row r;
                ab_val v;
                char val[AB_EQN_LEN + 16];
                rows_asked = true;
                if (!cmpp) {
                    fprintf(stderr, "%s:%d: %s: bad expectation '%s'\n", name, lineno, id, ex);
                    return 2;
                }
                bool okr = ab_rows_get(&c, atoi(ex + 6), &r) && row_value(&r, &v, val, sizeof val) &&
                           value_matches(&v, val, cmpp + 1, *cmpp);
                checks++;
                if (okr) {
                    checks_ok++;
                } else {
                    vec_ok = 0;
                    printf("FAIL %s: expected %s, got %s\n", id, ex, ab_rows_get(&c, atoi(ex + 6), &r) ? val : "none");
                }
                continue;
            }
            if (ex[0] == '%') {
                /* program state (unit 011): %PC=A005 or TOP; %GO:A004=A003 (that line's target);
                   %LINES=n; %YES=0|1 (the last test); %Fn=0|1 (flag n) */
                char *eq = strchr(ex, '=');
                char got[AB_EQN_LEN + 64] = "?";  /* the longest text compared: a row with an expression (089) */
                if (!eq) {
                    fprintf(stderr, "%s:%d: %s: bad expectation '%s'\n", name, lineno, id, ex);
                    return 2;
                }
                *eq = '\0';
                if (strcmp(ex, "%PC") == 0) {
                    ab_prog_addr(&c, c.pc, got);
                } else if (strncmp(ex, "%GO:", 4) == 0) {
                    int i = ab_prog_find(&c, ex + 4);
                    if (i >= 0 && (c.prog[i].op == AB_XEQ || c.prog[i].op == AB_GTO)) {
                        int a = c.prog[i].arg;
                        if (a / 1000 >= 26) snprintf(got, sizeof got, "NONE");
                        else snprintf(got, sizeof got, "%c%03d", 'A' + a / 1000, a % 1000);
                    }
                } else if (strcmp(ex, "%DROPPED") == 0) {
                    /* unit 112 (T393): what the last load dropped (AB_DROP_*, 0 for nothing): keys leave no stale
                       position (from 113: edits and run keys under a waiting SOLVE did), so a cause undone shows
                       here, not hidden by the load's repair */
                    snprintf(got, sizeof got, "%u", (unsigned)c.load_dropped);
                } else if (strcmp(ex, "%ERR") == 0) {
                    snprintf(got, sizeof got, "%s", (unsigned)last_err < sizeof STATUS_NAMES / sizeof STATUS_NAMES[0]
                                                         ? STATUS_NAMES[last_err] : "?");
                } else if (strcmp(ex, "%COVER") == 0) {
                    /* the uncertainty in Y covers the true error of X: |x - v| <= y (unit 013) */
                    abn v, d;
                    bool okc = abn_from_text(&v, eq + 1) == ABN_OK && c.x.kind == AB_REAL &&
                               abn_sub(&d, &c.x.re, &v) == ABN_OK;
                    d = abn_abs(&d);
                    snprintf(got, sizeof got, "%s", okc && abn_cmp(&d, &c.y.re) <= 0 ? eq + 1 : "not covered");
                } else if (strncmp(ex, "%EVALS<", 7) == 0) {
                    /* "%EVALS<=n" is written %EVALS<=n: the evaluations used, at most n */
                    snprintf(got, sizeof got, "%s", c.evals <= atol(eq + 1) ? eq + 1 : "more");
                } else if (strcmp(ex, "%XVAR") == 0) {
                    /* "%XVAR=A": variable A holds exactly what X holds (unit 013: SOLVE's root) */
                    int vi = eq[1] >= 'A' && eq[1] <= 'Z' ? eq[1] - 'A' : -1;
                    bool same = vi >= 0 && c.var[vi].kind == c.x.kind && abn_cmp(&c.var[vi].re, &c.x.re) == 0 &&
                                abn_cmp(&c.var[vi].im, &c.x.im) == 0;
                    snprintf(got, sizeof got, "%s", same ? eq + 1 : "different");
                } else if (strcmp(ex, "%STOP") == 0) {
                    ab_stop_text(&c, got);
                } else if (strcmp(ex, "%SAMEX") == 0) {
                    /* X is exactly what SAVEX remembered */
                    bool same = c.x.kind == saved_x.kind && abn_cmp(&c.x.re, &saved_x.re) == 0 &&
                                abn_cmp(&c.x.im, &saved_x.im) == 0;
                    snprintf(got, sizeof got, "%s", same ? eq + 1 : "different");
                } else if (strcmp(ex, "%IMAGE") == 0) {
                    /* the CRC-32 of the image SAVE made, in hex (unit 016): of its body, before its own CRC. Over the
                       whole image it was CRC-32's residue, 2144DF1C for every valid image, which named none (abacus
                       #11166) */
                    snprintf(got, sizeof got, "%08lX", img_len > 4 ? (unsigned long)ab_crc32(img, img_len - 4) : 0ul);
                } else if (strcmp(ex, "%IMGLEN") == 0) {
                    snprintf(got, sizeof got, "%lu", (unsigned long)img_len);
                } else if (strcmp(ex, "%SAMEIMG") == 0) {
                    /* saving now gives the bytes SAVE gave */
                    size_t n = ab_state_save(&c, NULL, 0);
                    uint8_t *b = malloc(n ? n : 1);
                    bool same = b && ab_state_save(&c, b, n) == img_len && memcmp(b, img, img_len) == 0;
                    free(b);
                    snprintf(got, sizeof got, "%s", same ? eq + 1 : "different");
                } else if (strcmp(ex, "%SAMEMARK") == 0) {
                    /* saving now gives the bytes MARK gave */
                    size_t n = ab_state_save(&c, NULL, 0);
                    uint8_t *b = malloc(n ? n : 1);
                    bool same = b && mark && ab_state_save(&c, b, n) == mark_len && memcmp(b, mark, mark_len) == 0;
                    free(b);
                    snprintf(got, sizeof got, "%s", same ? eq + 1 : "different");
                } else if (strcmp(ex, "%STATUSMSG") == 0) {
                    /* the last error status's own text (unit 018), as %ERRMSG writes it */
                    snprintf(got, sizeof got, "%s", ab_status_message(last_err));
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                        else if (*q == '\n') *q = '/';
                } else if (strcmp(ex, "%ERRMSG") == 0) {
                    /* the message showing (unit 018), blanks written _ and its line break / */
                    const char *m = ab_error_message(&c);
                    snprintf(got, sizeof got, "%s", m ? m : "none");
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                        else if (*q == '\n') *q = '/';
                } else if (strcmp(ex, "%STATUS") == 0) {
                    /* the message showing, by its status's name; none (unit 082, 4C) */
                    snprintf(got, sizeof got, "%s",
                             c.msg && (unsigned)c.err_status <= ABN_STATUS_LAST ? STATUS_NAMES[c.err_status] : "none");
                } else if (strcmp(ex, "%MSG") == 0) {
                    /* the equation line shown as a message (flag 10, unit 015); blanks written _ */
                    bool msg = c.stop == AB_STOP_MSG || (c.stop == AB_STOP_PSE && c.stop_var == -2);
                    snprintf(got, sizeof got, "%s", msg ? c.peqn[c.prog[c.stop_line].arg] : "none");
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strcmp(ex, "%EQ") == 0) {
                    /* the equation shown (unit 014) */
                    /* a built-in linear solver as its LCD name, blanks written _ (unit 015) */
                    const char *e = c.eqn_cur >= 0 ? c.eqn[c.eqn_cur] : "TOP";
                    snprintf(got, sizeof got, "%s", e[0] == '\x01' ? e + 1 : e);
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strcmp(ex, "%XEXPR") == 0 || strcmp(ex, "%YEXPR") == 0) {
                    /* unit 082 (tutor #11878): X's or Y's expression as STU's text, a name as its letter; none for a
                       number; blanks written _ */
                    const char *e = ab_expr_text(&c, ex[1] == 'X' ? &c.x : &c.y);
                    snprintf(got, sizeof got, "%s", e ? e : "none");
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strcmp(ex, "%STEPSON") == 0 || strcmp(ex, "%BOXES") == 0 || strcmp(ex, "%MATEDON") == 0 ||
                           strcmp(ex, "%EIGPAGEON") == 0) {
                    /* (unit 108, abacus #24603: %MATEDON, %EIGPAGEON 1 when screen_page's mated_on, eigpage_on) */
                    /* unit 103 (work/glyphs-steps.md, abacus #17497): %STEPSON 1 when the steps view is drawn (screen_page's
                       steps_on), else 0; %BOXES the hollow boxes screen_render draws in the frame after the keys (the
                       face lacking a character), with the default ui. The on-chip runner has no screen */
#ifndef AB_DEVICE
                    static screen_page spg;
                    static ls027_frame bf;
                    screen_ui sui;
                    screen_ui_default(&sui);
                    if (ex[1] == 'S') {
                        screen_lines(&c, &sui, &spg);
                        snprintf(got, sizeof got, "%d", spg.steps_on ? 1 : 0);
                    } else if (ex[1] == 'M' || ex[1] == 'E') {
                        screen_lines(&c, &sui, &spg);
                        snprintf(got, sizeof got, "%d", (ex[1] == 'M' ? spg.mated_on : spg.eigpage_on) ? 1 : 0);
                    } else {
                        screen_missed = 0;
                        screen_render(&c, &sui, &bf);
                        snprintf(got, sizeof got, "%ld", screen_missed);
                    }
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else if (strcmp(ex, "%XDRAW") == 0) {
                    /* unit 104 (work/indirect-three-cells.md): X's line as screen_render fits it, "s:cells" (the scale,
                       then the cells drawn: the window, its ellipses, a token's three cells); blanks _, none when X isn't
                       drawn as a line. The on-chip runner has no screen */
#ifndef AB_DEVICE
                    static ls027_frame xf;
                    static screen_fit fit;
                    screen_ui ui;
                    screen_ui_default(&ui);
                    if (screen_x_fit(&c, &ui, &xf, &fit)) snprintf(got, sizeof got, "%d:%.*s", fit.scale, (int)sizeof got - 8, fit.text);
                    else snprintf(got, sizeof got, "none");
                    spaces_out(got);
                    {   /* T415: screen_lines_fit's X is screen_x_fit's, at every %XDRAW */
                        static screen_fit four[4];
                        int drawn = screen_lines_fit(&c, &ui, &xf, four);
                        if ((drawn & 1) != (fit.scale != 0) || four[0].scale != fit.scale || four[0].cells != fit.cells ||
                            strcmp(four[0].text, fit.text) != 0)
                            snprintf(got, sizeof got, "(screen_lines_fit's X differs)");
                    }
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else if (strcmp(ex, "%YDRAW") == 0 || strcmp(ex, "%ZDRAW") == 0 || strcmp(ex, "%TDRAW") == 0 ||
                           strcmp(ex, "%LINESDRAWN") == 0) {
                    /* T415 (abacus #26772): Y's, Z's or T's line as screen_render fits it, through screen_lines_fit, in
                       %XDRAW's form ("s:cells", blanks _, none when the line isn't drawn as a line); %LINESDRAWN, the
                       lines it says are drawn, from X up (XYZT, - each not drawn). The on-chip runner has no screen */
#ifndef AB_DEVICE
                    static ls027_frame lf;
                    static screen_fit four[4];
                    screen_ui ui;
                    screen_ui_default(&ui);
                    int drawn = screen_lines_fit(&c, &ui, &lf, four);
                    if (ex[1] == 'L') {
                        for (int i = 0; i < 4; i++) got[i] = drawn >> i & 1 ? "XYZT"[i] : '-';
                        got[4] = '\0';
                    } else {
                        const screen_fit *o = &four[ex[1] == 'Y' ? 1 : ex[1] == 'Z' ? 2 : 3];
                        if (o->scale) snprintf(got, sizeof got, "%d:%.*s", o->scale, (int)sizeof got - 8, o->text);
                        else snprintf(got, sizeof got, "none");
                        spaces_out(got);
                    }
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else if (strcmp(ex, "%LOOK") == 0) {
                    /* unit 105 (work/token-parentheses.md, abacus #17900 R4): %LOOK=ID, the frame after this vector's
                       keys is pixel for pixel vector ID's, an earlier vector of this file; %LOOK=!ID, it differs in a
                       pixel at least. got is ID or !ID as the frames are; (no_earlier_vector_ID) when ID has none yet.
                       AB_LOOKPX=1 prints each comparison's differing pixels (a measurement aid). The on-chip runner has
                       no screen */
#ifndef AB_DEVICE
                    const char *rid = eq[1] == '!' ? eq + 2 : eq + 1;
                    const ls027_frame *mine = look_of(id), *ref = look_of(rid);
                    if (!ref || !mine) {
                        snprintf(got, sizeof got, "(no_earlier_vector_%s)", rid);
                    } else {
                        long d = look_diff(mine, ref);
                        if (getenv("AB_LOOKPX")) fprintf(stderr, "LOOKPX %s %s %ld\n", id, rid, d);
                        snprintf(got, sizeof got, "%s%s", d ? "!" : "", rid);
                    }
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else if (strcmp(ex, "%EIGVEC") == 0) {
                    /* T371 (§10): on EIGVC's vector page, the chosen vector's index (from 1) and its text; - elsewhere */
                    char v[AB_EQN_LEN];
                    if (ab_eig_vec(&c, c.step_vec, v, sizeof v)) snprintf(got, sizeof got, "%d:%s", c.step_vec + 1, v);
                    else snprintf(got, sizeof got, "-");
                } else if (strcmp(ex, "%MATED") == 0) {
                    /* T371: the matrix editor: none closed; SIZE: and the digits typed while it asks; else rows x cols
                       @ row,col (from 0), * while the cursor's cell is typed, then the cells, | between, / between rows,
                       ~ for one never typed */
                    if (!c.mat_ed) snprintf(got, sizeof got, "none");
                    else if (c.mat_ed == 1) {
                        char d[3] = {(char)('0' + c.mat_sz[0]), (char)('0' + c.mat_sz[1]), 0};
                        snprintf(got, sizeof got, "SIZE:%.*s", c.mat_nsz, d);
                    } else {
                        int n = snprintf(got, sizeof got, "%dx%d@%d,%d%s:", c.mat_rows, c.mat_cols, c.mat_r, c.mat_k,
                                         c.mat_typing ? "*" : "");
                        for (int r = 0; r < c.mat_rows; r++)
                            for (int k = 0; k < c.mat_cols && n < (int)sizeof got; k++)
                                n += snprintf(got + n, sizeof got - (size_t)n, "%s%s", k ? "|" : r ? "/" : "",
                                              c.mat_cell[r * 4 + k][0] ? c.mat_cell[r * 4 + k] : "~");
                    }
                } else if (strcmp(ex, "%XDRAWN") == 0) {
                    /* unit 082: X as the screen draws it in 2D, the console's drawn= (screen_drawn with the default
                       ui); none when nothing is drawn. Y has no drawn form. The on-chip runner has no screen */
#ifndef AB_DEVICE
                    screen_ui ui;
                    screen_ui_default(&ui);
                    if (!screen_drawn(&c, &ui, got, sizeof got)) snprintf(got, sizeof got, "none");
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strcmp(ex, "%CASREP") == 0 || strcmp(ex, "%CASROW") == 0 || strcmp(ex, "%NOTE") == 0) {
                    /* unit 048: SOLVE's report while open, the row under its cursor, the note beside the equation
                       shown; none when there is none; blanks written _ */
                    const char *r = ab_cas_report(&c), *n = ab_cas_note(&c);
                    char row[AB_EQN_LEN];
                    if (ex[1] == 'N') snprintf(got, sizeof got, "%s", n ? n : "none");
                    else if (ex[4] == 'R' && ex[5] == 'E') snprintf(got, sizeof got, "%s", r ? r : "none");
                    else snprintf(got, sizeof got, "%s", ab_cas_row(&c, c.cas_row, row, sizeof row) ? row : "none");
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strncmp(ex, "%STEP", 5) == 0 && (!strcmp(ex + 5, "REQ") || !strcmp(ex + 5, "N") ||
                           !strcmp(ex + 5, "K") || !ex[5] || !strcmp(ex + 5, "RULE") || !strcmp(ex + 5, "DEPTH"))) {
                    /* unit 095 (#14239, #14240): the steps' request (op:letter or -); the view's count, page (from 1),
                       its text ("RULE: text", casim's one line), rule and depth, - when the view isn't open; blanks _ */
                    const char *w = ex + 5;
                    if (!strcmp(w, "REQ")) ab_steps_req(&c, got, sizeof got);
                    else if (!ab_steps_open(&c)) snprintf(got, sizeof got, "-");
                    else if (!strcmp(w, "N")) snprintf(got, sizeof got, "%d", c.step_n);
                    else if (!strcmp(w, "K")) snprintf(got, sizeof got, "%d", c.step_k + 1);
                    else if (!strcmp(w, "DEPTH")) snprintf(got, sizeof got, "%d", c.step_depth);
                    else if (!strcmp(w, "RULE")) {
#ifdef AB_CASIM
                        snprintf(got, sizeof got, "%s", casim_rule_name(c.step_rule)[0] ? casim_rule_name(c.step_rule) : "_");
#endif
                    } else snprintf(got, sizeof got, "%.250s", c.step_page);
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strncmp(ex, "%ROUNDED-", 9) == 0 && strchr("XYZT", ex[9]) && ex[9] && !ex[10]) {
                    /* unit 096: the value's bit at that level (R rounded, E exact), apart from what the screen draws */
                    const ab_val *lv = ex[9] == 'X' ? &c.x : ex[9] == 'Y' ? &c.y : ex[9] == 'Z' ? &c.z : &c.t;
                    snprintf(got, sizeof got, "%c", lv->rounded ? 'R' : 'E');
                } else if (strcmp(ex, "%XRAW") == 0) {
                    /* X's real part as the engine holds it, coefficient and exponent, so its cohort as well as its
                       value (unit 050: a rounding must keep the cohort, as 045 found) */
                    abn_to_text(&c.x.re, got, sizeof got);
                } else if (strcmp(ex, "%EQN") == 0) {
                    int n = 0;                          /* the built-in solvers apart (unit 015) */
                    for (int q = 0; q < c.eqn_count; q++) n += c.eqn[q][0] != '\x01';
                    snprintf(got, sizeof got, "%d", n);
                } else if (strcmp(ex, "%ERRPOS") == 0) {
                    snprintf(got, sizeof got, "%d", c.eqn_errpos);
                } else if (strcmp(ex, "%LINES") == 0) {
                    snprintf(got, sizeof got, "%d", c.prog_len);
                } else if (strcmp(ex, "%PROG") == 0) {     /* unit 113: the listing, line by line, ; between */
                    size_t at = 0;
                    got[0] = 0;
                    for (int i = 0; i < c.prog_len && at < sizeof got - 1; i++) {
                        char t[64];
                        ab_prog_line(&c, i, NULL, t, sizeof t);
                        at += (size_t)snprintf(got + at, sizeof got - at, "%s%s", i ? ";" : "", t);
                    }
                    for (char *q = got; *q; q++)
                        if (*q == ' ') *q = '_';
                } else if (strcmp(ex, "%YES") == 0) {
                    snprintf(got, sizeof got, "%d", c.yes ? 1 : 0);
                } else if (strcmp(ex, "%LINE") == 0) {     /* ALG's expression line (unit 029) */
                    snprintf(got, sizeof got, "%.*s", AB_EQN_LEN - 1, c.ebuf);
                } else if (strcmp(ex, "%ALG") == 0) {
                    snprintf(got, sizeof got, "%d", c.alg ? 1 : 0);
                } else if (strcmp(ex, "%EQNMODE") == 0) {  /* Equation mode open, 1, or not, 0 (unit 083) */
                    snprintf(got, sizeof got, "%d", c.eqn_mode ? 1 : 0);
                } else if (strcmp(ex, "%STU") == 0) {
                    snprintf(got, sizeof got, "%d", c.stu ? 1 : 0);
                } else if (strcmp(ex, "%HIST") == 0) {     /* unit 090: the page's ALG rows */
                    snprintf(got, sizeof got, "%d", ab_rows_alg_count(&c));
                } else if (strcmp(ex, "%HSEL") == 0) {     /* the history entry shown (090: its row's text), - none */
                    if (!c.hist_row || !ab_rows_text(&c, c.hist_row, got, sizeof got)) snprintf(got, sizeof got, "-");
                } else if (strcmp(ex, "%DISP") == 0) {     /* the display setting: FIX4, SCI2, ENG3, ALL (unit 067) */
                    const char *m = c.disp_mode == AB_FIX ? "FIX" : c.disp_mode == AB_SCI ? "SCI" : c.disp_mode == AB_ENG ? "ENG"
                                    : c.disp_mode == AB_ALL ? "ALL" : "?";
                    if (c.disp_mode == AB_ALL) snprintf(got, sizeof got, "%s", m);
                    else snprintf(got, sizeof got, "%s%d", m, c.disp_n);
                } else if (strcmp(ex, "%SHOW") == 0) {     /* SHOW's text, parts joined by /, - none (unit 030) */
                    char sh[2][AB_SHOW_LEN];
                    int n = ab_show_text(&c, sh);
                    if (n == 0) snprintf(got, sizeof got, "-");
                    else if (n == 1) snprintf(got, sizeof got, "%s", sh[0]);
                    else snprintf(got, sizeof got, "%s/%s", sh[0], sh[1]);
                } else if (strcmp(ex, "%ENG") == 0) {      /* unit 041 C (B4): ENG→ / ←ENG's view, - none */
                    ab_fmt w = {AB_ENG, 0, AB_FMT_WIDE, '.', 0};
                    if (!c.eng_on || ab_format_eng_view(&c.x.re, c.eng_low, c.eng_e, &w, got, sizeof got) < 0)
                        snprintf(got, sizeof got, "-");
                } else if (strcmp(ex, "%VIEW") == 0) {     /* unit 035: the keyboard VIEW showing: its id, - none */
                    if (c.viewing) snprintf(got, sizeof got, "%d", c.view_id);
                    else snprintf(got, sizeof got, "-");
                } else if (strcmp(ex, "%GRAPH") == 0) {    /* unit 033: the graph model */
                    snprintf(got, sizeof got, "%d", c.gr_on ? 1 : 0);
                } else if (strcmp(ex, "%GCUR") == 0) {
                    snprintf(got, sizeof got, "%d", c.gr_cur);
                } else if (strcmp(ex, "%GROW") == 0) {     /* unit 040: the cursor's row, TRACE, the mark */
                    snprintf(got, sizeof got, "%d", c.gr_row);
                } else if (strcmp(ex, "%GTRACE") == 0) {
                    snprintf(got, sizeof got, "%d", c.gr_trace ? 1 : 0);
                } else if (strcmp(ex, "%GMARK") == 0) {
                    if (c.gr_mark) snprintf(got, sizeof got, "%d,%d", c.gr_mcol, c.gr_mrow);
                    else snprintf(got, sizeof got, "-");
                } else if (strcmp(ex, "%GRES#") == 0 || strcmp(ex, "%GRESB#") == 0) {
                    /* "%GRES#=v,t": the tool's result within t of v (TANL's b: %GRESB#) (unit 040) */
                    bool isb = ex[5] == 'B';
                    const char *vs = eq + 1, *cm = strchr(vs, ',');
                    char wv[64];
                    abn want, tol, d;
                    snprintf(wv, sizeof wv, "%.*s", cm ? (int)(cm - vs) : 0, vs);
                    const abn *val = isb ? &c.gr_res_b : &c.gr_res;
                    if (c.gr_res_kind != 0 && cm && abn_from_text(&want, wv) == ABN_OK && abn_from_text(&tol, cm + 1) == ABN_OK &&
                        abn_sub(&d, val, &want) == ABN_OK && (d = abn_abs(&d), abn_cmp(&d, &tol) <= 0))
                        snprintf(got, sizeof got, "%s", eq + 1);
                    else if (c.gr_res_kind == 0)
                        snprintf(got, sizeof got, "-");
                    else
                        abn_to_text(val, got, sizeof got);
                } else if (strcmp(ex, "%XWIN") == 0 || strcmp(ex, "%GCXY") == 0 || strcmp(ex, "%GRES") == 0) {
                    /* "lo,hi" by value: the x window; the cursor's x and y; the tool's result (and TANL's b) */
                    abn lo = abn_zero(), hi = abn_zero(), want_lo, want_hi;
                    char a[64], b[64], wl[64];
                    bool two = true;
                    if (ex[1] == 'X') lo = c.gr_xmin, hi = c.gr_xmax;
                    else if (ex[2] == 'C') ab_graph_cursor(&c, &lo, &hi);
                    else if (c.gr_res_kind == 0) two = false, snprintf(a, sizeof a, "-");
                    else lo = c.gr_res, hi = c.gr_res_b, two = c.gr_res_kind == AB_F_TANL + 1;
                    const char *sp = strchr(eq + 1, ',');
                    snprintf(wl, sizeof wl, "%.*s", sp ? (int)(sp - eq - 1) : (int)strlen(eq + 1), eq + 1);
                    if (ex[2] == 'R' && c.gr_res_kind == 0) {
                        snprintf(got, sizeof got, "-");
                    } else if (abn_from_text(&want_lo, wl) == ABN_OK && abn_cmp(&want_lo, &lo) == 0 &&
                               (two ? sp && abn_from_text(&want_hi, sp + 1) == ABN_OK && abn_cmp(&want_hi, &hi) == 0 : !sp)) {
                        snprintf(got, sizeof got, "%s", eq + 1);     /* equal by value */
                    } else {
                        abn_to_text(&lo, a, sizeof a);
                        abn_to_text(&hi, b, sizeof b);
                        if (two) snprintf(got, sizeof got, "%s,%s", a, b);
                        else snprintf(got, sizeof got, "%s", a);
                    }
                } else if (strcmp(ex, "%GWIN") == 0) {
                    abn lo, hi, want_lo, want_hi;
                    char a[64], b[64], wl[64];
                    ab_graph_window(&c, &lo, &hi);
                    const char *sp = strchr(eq + 1, ',');     /* "ymin,ymax" */
                    snprintf(wl, sizeof wl, "%.*s", sp ? (int)(sp - eq - 1) : 0, eq + 1);
                    if (sp && abn_from_text(&want_lo, wl) == ABN_OK && abn_from_text(&want_hi, sp + 1) == ABN_OK &&
                        abn_cmp(&want_lo, &lo) == 0 && abn_cmp(&want_hi, &hi) == 0)
                        snprintf(got, sizeof got, "%s", eq + 1);     /* equal by value */
                    else {
                        abn_to_text(&lo, a, sizeof a);
                        abn_to_text(&hi, b, sizeof b);
                        snprintf(got, sizeof got, "%s,%s", a, b);
                    }
                } else if (!strncmp(ex, "%GX:", 4) || !strncmp(ex, "%GY:", 4) || !strncmp(ex, "%GR:", 4)) {
                    int col = atoi(ex + 4);
                    abn gx, want, lo, hi;
                    ab_val gy;
                    abn_status gs = ab_graph_sample(&c, col, &gx, &gy);
                    if (ex[2] == 'R') {
                        int rl, rh;
                        ab_graph_window(&c, &lo, &hi);
                        if (ab_graph_column(&c, col, &lo, &hi, &rl, &rh)) snprintf(got, sizeof got, "%d-%d", rl, rh);
                        else snprintf(got, sizeof got, "-");
                    } else {
                        abn *val = ex[2] == 'X' ? &gx : &gy.re;
                        if (ex[2] == 'Y' && gs != ABN_OK)
                            snprintf(got, sizeof got, "%s", (unsigned)gs < sizeof STATUS_NAMES / sizeof STATUS_NAMES[0] ? STATUS_NAMES[gs] : "?");
                        else if (abn_from_text(&want, eq + 1) == ABN_OK && abn_cmp(&want, val) == 0)
                            snprintf(got, sizeof got, "%s", eq + 1);
                        else
                            abn_to_text(val, got, sizeof got);
                    }
                } else if (strcmp(ex, "%TABLE") == 0) {    /* unit 032: the table open, its row, x, y */
                    snprintf(got, sizeof got, "%d", c.tbl_on ? 1 : 0);
                } else if (strcmp(ex, "%TK") == 0) {
                    snprintf(got, sizeof got, "%ld", (long)c.tbl_k);
                } else if (strcmp(ex, "%TX") == 0 || strcmp(ex, "%TY") == 0) {
                    abn tx;
                    ab_val ty;
                    abn_status ts = ab_table_row(&c, c.tbl_k, &tx, &ty);
                    abn want, *val = strcmp(ex, "%TX") == 0 ? &tx : &ty.re;
                    if (val == &ty.re && ts != ABN_OK)  /* an erring row: its status's name */
                        snprintf(got, sizeof got, "%s", (unsigned)ts < sizeof STATUS_NAMES / sizeof STATUS_NAMES[0] ? STATUS_NAMES[ts] : "?");
                    else if (abn_from_text(&want, eq + 1) == ABN_OK && abn_cmp(&want, val) == 0)
                        snprintf(got, sizeof got, "%s", eq + 1);     /* equal by value, as X= compares */
                    else
                        abn_to_text(val, got, sizeof got);
                } else if (strcmp(ex, "%BEEP") == 0) {     /* BEEPs done (unit 027) */
                    snprintf(got, sizeof got, "%u", (unsigned)c.beeps);
                } else if (ex[1] == 'F' && isdigit((unsigned char)ex[2])) {
                    snprintf(got, sizeof got, "%d", ab_flag(&c, atoi(ex + 2)) ? 1 : 0);
                } else if (strcmp(ex, "%ROWS") == 0) {     /* unit 089: the page's rows, UNDO's hidden ones not counted */
                    rows_asked = true;
                    snprintf(got, sizeof got, "%d", ab_rows_count(&c));
                } else if (strncmp(ex, "%ROW-", 5) == 0) {
                    rows_asked = true;
                    row_expect(&c, atoi(ex + 5), eq + 1, got, sizeof got);
                } else if (strncmp(ex, "%ROWTXT-", 8) == 0) {
                    ab_row r;
                    rows_asked = true;
                    if (!ab_rows_get(&c, atoi(ex + 8), &r)) snprintf(got, sizeof got, "?");
                    else if (!r.tlen) snprintf(got, sizeof got, "none");
                    else snprintf(got, sizeof got, "%.*s", (int)r.tlen, r.text), spaces_out(got);
                } else if (strncmp(ex, "%ROWROUNDED-", 12) == 0) {     /* unit 096: R or E, the k-th newest row's value */
                    ab_row r;
                    rows_asked = true;
                    snprintf(got, sizeof got, "%s", !ab_rows_get(&c, atoi(ex + 12), &r) ? "?" :
                                                     (r.flags & AB_ROWF_ROUNDED) ? "R" : "E");
                } else if (strncmp(ex, "%ROWFLAG-", 9) == 0) {
                    ab_row r;
                    rows_asked = true;
                    snprintf(got, sizeof got, "%s", !ab_rows_get(&c, atoi(ex + 9), &r) ? "?" :
                                                     (r.flags & AB_ROWF_MORE) ? "more" : "none");
                } else if (strncmp(ex, "%LBL:", 5) == 0) {
                    const ab_val *lv = lbl_val(&c, ex + 5);
                    rows_asked = true;
                    snprintf(got, sizeof got, lv ? "%lu" : "?", lv ? (unsigned long)lv->row : 0ul);
                } else if (strcmp(ex, "%ROWDROP") == 0) {
                    rows_asked = true;
                    snprintf(got, sizeof got, "%lu", (unsigned long)c.rows_dropped);
                } else if (strcmp(ex, "%SEL") == 0 || strncmp(ex, "%PAGEMARK-", 10) == 0 || strncmp(ex, "%PAGEKIND-", 10) == 0 || strncmp(ex, "%LEVELMARK-", 11) == 0 ||
                           strncmp(ex, "%LEVELOP-", 9) == 0 || strncmp(ex, "%SOFT-", 6) == 0 || strcmp(ex, "%XLINE") == 0 || strcmp(ex, "%XCELLS") == 0 || strcmp(ex, "%BAND") == 0 ||
                           strcmp(ex, "%XMARK") == 0) {
                    /* (unit 096: %XMARK, the glyph X's line draws before its number, _ none) */
                    /* unit 093 (abacus #14133, #14135): the selection as screen_lines tells it; blanks _, an empty text _ */
                    rows_asked = true;
#ifndef AB_DEVICE
                    static screen_page pg;
                    screen_ui ui;
                    screen_ui_default(&ui);
                    screen_lines(&c, &ui, &pg);
                    if (ex[1] == 'S' && ex[2] == 'E') {
                        if (pg.page_on && pg.sel) snprintf(got, sizeof got, "%lu", pg.sel);
                        else snprintf(got, sizeof got, "-");
                    } else if (ex[1] == 'P') {
                        int k = atoi(ex + 10);    /* %PAGEMARK-k (093), %PAGEKIND-k (unit 102: A, O, D or -) */
                        const char *pk = ex[5] == 'K' ? pg.pagekind : pg.pagemark;
                        snprintf(got, sizeof got, "%c", pg.page_on && k >= 1 && k <= pg.page_n ? pk[k - 1] : '?');
                    } else if (ex[1] == 'L' && ex[6] == 'O') {
                        /* unit 098 (abacus #14713): %LEVELOP-k, the op drawn beside level k, _ none, ? the level not drawn */
                        const char *lv = ex[9] ? strchr("XYZT", ex[9]) : NULL;
                        if (!pg.page_on || !lv || ex[10] || !strchr(pg.levels, ex[9])) snprintf(got, sizeof got, "?");
                        else snprintf(got, sizeof got, "%s", pg.levelop[lv - "XYZT"][0] ? pg.levelop[lv - "XYZT"] : "_");
                    } else if (ex[1] == 'L') {
                        const char *lv = strchr("XYZT", ex[11]);
                        snprintf(got, sizeof got, "%c", pg.page_on && lv && ex[11] ? pg.levelmark[lv - "XYZT"] : '?');
                    } else if (ex[1] == 'S') {          /* %SOFT-n: the row menu's labels while one is selected */
                        int n = atoi(ex + 6);
                        const char *mn = ab_sel_menu(&c), *lab = "";
                        for (int i = 0; mn && km_menu_at(i); i++)
                            if (!strcmp(km_menu_at(i)->name, mn) && n >= 1 && n <= 6) lab = km_menu_at(i)->item[n - 1].legend;
                        snprintf(got, sizeof got, "%s", lab && lab[0] ? lab : "_");
                    } else if (ex[1] == 'X' && ex[2] == 'M') {
                        snprintf(got, sizeof got, "%s", pg.xmark[0] ? pg.xmark : "_");
                    } else if (ex[1] == 'X' && ex[2] == 'C') {
                        /* unit 106 (work/drawn-text.md R3): %XCELLS, X's drawn string (its cells as drawn), _ empty */
                        snprintf(got, sizeof got, "%.*s", (int)sizeof got - 1, pg.x.drawn[0] ? pg.x.drawn : "_");
                    } else if (ex[1] == 'X') {
                        snprintf(got, sizeof got, "%.*s", (int)sizeof got - 1, pg.x.text[0] ? pg.x.text : "_");
                    } else {
                        snprintf(got, sizeof got, "%s", pg.status.text[0] ? pg.status.text : "_");
                    }
                    spaces_out(got);
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else if (strcmp(ex, "%PAGEN") == 0 || strncmp(ex, "%PAGE-", 6) == 0 || strcmp(ex, "%PAGETOP") == 0 ||
                           strcmp(ex, "%LEVELS") == 0) {
                    /* unit 090: the worksheet as screen_lines tells it (abacus #14043's grammar): %PAGEN lines above the
                       levels, %PAGE-k=LEFT|VALUE (k = 1 the lowest; blanks _, an empty side _ alone), %LEVELS the levels
                       drawn (none off STU's home, - in ALG), %PAGETOP the dropped line's count or - */
                    rows_asked = true;
#ifndef AB_DEVICE
                    static screen_page pg;
                    screen_ui ui;
                    screen_ui_default(&ui);
                    screen_lines(&c, &ui, &pg);
                    if (ex[1] == 'L') {
                        snprintf(got, sizeof got, "%s", pg.page_on ? pg.levels : "none");
                    } else if (ex[5] == 'N') {
                        snprintf(got, sizeof got, "%d", pg.page_on ? pg.page_n : 0);
                    } else if (ex[5] == 'T') {
                        if (pg.pagetop < 0) snprintf(got, sizeof got, "-");
                        else snprintf(got, sizeof got, "%ld", pg.pagetop);
                    } else {
                        int k = atoi(ex + 6);
                        if (!pg.page_on || k < 1 || k > pg.page_n) {
                            snprintf(got, sizeof got, "?");
                        } else {
                            char l[AB_EQN_LEN + 2], v[AB_EQN_LEN + 6];
                            snprintf(l, sizeof l, "%s", pg.page[k - 1].left[0] ? pg.page[k - 1].left : "_");
                            snprintf(v, sizeof v, "%s", pg.page[k - 1].value[0] ? pg.page[k - 1].value : "_");
                            spaces_out(l);
                            spaces_out(v);
                            size_t gl = strlen(l) < sizeof got - 2 ? strlen(l) : sizeof got - 2;
                            memcpy(got, l, gl);
                            got[gl] = '|';
                            snprintf(got + gl + 1, sizeof got - gl - 1, "%.*s", (int)(sizeof got - gl - 2), v);
                        }
                    }
#else
                    snprintf(got, sizeof got, "(no screen on the device runner)");
#endif
                } else {
                    fprintf(stderr, "%s:%d: %s: bad expectation '%s'\n", name, lineno, id, ex);
                    return 2;
                }
                checks++;
                if (strcmp(got, eq + 1) == 0) {
                    checks_ok++;
                } else {
                    vec_ok = 0;
                    printf("FAIL %s: expected %s=%s, got %s\n", id, ex, eq + 1, got);
                }
                continue;
            }
            const ab_val *rv = reg(&c, ex[0]);
            const abn *r = rv ? &rv->re : NULL;
            ab_val var_val;
            char orig[96];
            snprintf(orig, sizeof orig, "%.*s", (int)sizeof orig - 1, ex);
            if (ex[0] == '@') {
                /* @A=v: variable A; @#n=v: unnamed indirect variable n (unit 005); any of the
                   comparisons = ~ ^ # after the name (unit 013) */
                char *eq = ex[1] == '#' ? strchr(ex, '=') : strpbrk(ex + 1, "=~^#");
                if (eq && ((ex[1] >= 'A' && ex[1] <= 'Z') || ex[1] == 'i') && eq == ex + 2) {
                    var_val = c.var[ex[1] == 'i' ? 26 : ex[1] - 'A'];         /* @i: unit 025 */
                    rv = &var_val;
                    r = &var_val.re;
                } else if (eq && ex[1] == '#') {
                    int a = atoi(ex + 2);
                    r = (a >= 0 && a <= AB_IND_MAX) ? &c.ind[a] : NULL;
                    rv = NULL;
                }
                if (r) {
                    memmove(ex + 1, eq, strlen(eq) + 1);    /* now "@=v" */
                }
            }
            if (r && ex[1] == '#') {
                /* "X#v,t": |x - v| <= t (unit 013: results judged against a tolerance) */
                char vs[128], *comma = strchr(ex + 2, ',');
                char gt[ABN_TEXT_MAX];
                abn want, tol, d, got;
                if (!comma || (size_t)(comma - ex - 2) >= sizeof vs) {
                    fprintf(stderr, "%s:%d: %s: bad expectation '%s'\n", name, lineno, id, ex);
                    return 2;
                }
                memcpy(vs, ex + 2, (size_t)(comma - ex - 2));
                vs[comma - ex - 2] = '\0';
                bool okt = rv && rv->kind == AB_REAL && abn_from_text(&want, vs) == ABN_OK &&
                           abn_from_text(&tol, comma + 1) == ABN_OK;
                if (okt) {
                    got = *r;
                    okt = abn_sub(&d, &got, &want) == ABN_OK;
                    d = abn_abs(&d);
                    okt = okt && abn_cmp(&d, &tol) <= 0;
                }
                checks++;
                if (okt) {
                    checks_ok++;
                } else {
                    vec_ok = 0;
                    abn_to_text(r, gt, sizeof gt);
                    printf("FAIL %s: expected %s, got %s\n", id, orig, gt);
                }
                continue;
            }
            if (!r || (ex[1] != '=' && ex[1] != '~' && ex[1] != '^')) {
                fprintf(stderr, "%s:%d: %s: bad expectation '%s'\n", name, lineno, id, ex);
                return 2;
            }
            /* "[a,b,c]" is a vector expectation (unit 010): the register must hold a vector of that
               length; "=" compares each element exactly, "^" each within 8 units of its own 34th
               digit. */
            if (ex[2] == '[') {
                char buf[256], *el[4];
                int n = 0, okv = 1;
                size_t bl = strlen(ex + 3);
                snprintf(buf, sizeof buf, "%.*s", (int)sizeof buf - 1, ex + 3);
                if (bl == 0 || buf[bl - 1] != ']') {
                    fprintf(stderr, "%s:%d: %s: bad vector '%s'\n", name, lineno, id, ex + 2);
                    return 2;
                }
                buf[bl - 1] = '\0';
                for (char *q = strtok(buf, ","); q && n < 4; q = strtok(NULL, ",")) el[n++] = q;
                if (n < 1 || n > 3) {
                    fprintf(stderr, "%s:%d: %s: bad vector '%s'\n", name, lineno, id, ex + 2);
                    return 2;
                }
                okv = rv && rv->kind == AB_VECTOR && rv->len == n;
                for (int j = 0; okv && j < n; j++) {
                    const abn *g = j == 0 ? &rv->re : j == 1 ? &rv->im : &rv->p3;
                    char gt[ABN_TEXT_MAX];
                    norm w, gv;
                    if (normalize(el[j], &w) != 0) {
                        fprintf(stderr, "%s:%d: %s: bad element '%s'\n", name, lineno, id, el[j]);
                        return 2;
                    }
                    abn_to_text(g, gt, sizeof gt);
                    okv = normalize(gt, &gv) == 0 &&
                          (ex[1] == '^' ? norm_within_units(&w, &gv, 8) : norm_equal(&w, &gv));
                }
                checks++;
                if (okv) {
                    checks_ok++;
                } else {
                    char g[3][ABN_TEXT_MAX] = {"?", "?", "?"};
                    if (rv) {
                        abn_to_text(&rv->re, g[0], sizeof g[0]);
                        abn_to_text(&rv->im, g[1], sizeof g[1]);
                        abn_to_text(&rv->p3, g[2], sizeof g[2]);
                    }
                    vec_ok = 0;
                    printf("FAIL %s: expected %s, got %s (len %d) %s %s %s\n", id, orig,
                           !rv ? "?" : rv->kind == AB_VECTOR ? "vector" : rv->kind == AB_COMPLEX ? "complex" : "real",
                           rv ? rv->len : 0, g[0], g[1], g[2]);
                }
                continue;
            }
            /* "a i b" is a complex expectation (unit 009): the register must hold a complex number;
               "=" compares each part exactly, "^" each part within 8 units of the expected
               value's leading digit (normwise). A real expectation needs a real register. */
            char *ipos = strchr(ex + 2, 'i');
            int ok;
            if (ipos) {
                char re_s[128], im_s[128];
                size_t lr = (size_t)(ipos - (ex + 2));
                if (lr >= sizeof re_s) lr = sizeof re_s - 1;
                memcpy(re_s, ex + 2, lr);
                re_s[lr] = '\0';
                snprintf(im_s, sizeof im_s, "%.*s", (int)sizeof im_s - 1, ipos + 1);
                norm wr, wi, gr, gi;
                char t_re[ABN_TEXT_MAX], t_im[ABN_TEXT_MAX];
                if (normalize(re_s, &wr) != 0 || normalize(im_s, &wi) != 0) {
                    fprintf(stderr, "%s:%d: %s: bad complex '%s'\n", name, lineno, id, ex + 2);
                    return 2;
                }
                ok = rv && rv->kind == AB_COMPLEX;
                if (ok) {
                    abn_to_text(&rv->re, t_re, sizeof t_re);
                    abn_to_text(&rv->im, t_im, sizeof t_im);
                    ok = normalize(t_re, &gr) == 0 && normalize(t_im, &gi) == 0;
                }
                if (ok && ex[1] == '^') {
                    long lead = wr.zero ? (wi.zero ? 0 : wi.exp) : (wi.zero ? wr.exp : (wr.exp > wi.exp ? wr.exp : wi.exp));
                    ok = norm_within_unit_exp(&wr, &gr, 8, lead - 33) && norm_within_unit_exp(&wi, &gi, 8, lead - 33);
                } else if (ok) {
                    ok = norm_equal(&wr, &gr) && norm_equal(&wi, &gi);
                }
                checks++;
                if (ok) {
                    checks_ok++;
                } else {
                    vec_ok = 0;
                    char g1[ABN_TEXT_MAX] = "?", g2[ABN_TEXT_MAX] = "?";
                    if (rv) {
                        abn_to_text(&rv->re, g1, sizeof g1);
                        abn_to_text(&rv->im, g2, sizeof g2);
                    }
                    printf("FAIL %s: expected %s, got %s %si%s\n", id, orig,
                           rv && rv->kind == AB_COMPLEX ? "complex" : "real", g1, g2);
                }
                continue;
            }
            if (rv && rv->kind != AB_REAL) {
                checks++;
                vec_ok = 0;
                printf("FAIL %s: expected real %s, got a %s\n", id, orig,
                       rv->kind == AB_VECTOR ? "vector" : "complex number");
                continue;
            }
            char got_text[ABN_TEXT_MAX];
            abn_to_text(r, got_text, sizeof got_text);
            norm want, got;
            if (normalize(ex + 2, &want) != 0) {
                fprintf(stderr, "%s:%d: %s: bad number '%s'\n", name, lineno, id, ex + 2);
                return 2;
            }
            ok = normalize(got_text, &got) == 0;
            if (ok && ex[1] == '~') {
                round_norm(&want, 12);
                round_norm(&got, 12);
            }
            if (ex[1] == '^') ok = ok && norm_within_units(&want, &got, 8);
            else ok = ok && norm_equal(&want, &got);
            checks++;
            if (ok) {
                checks_ok++;
            } else {
                vec_ok = 0;
                printf("FAIL %s: expected %s, got %s\n", id, orig, got_text);
            }
        }
        if (!vec_ok && rows_asked) rows_print(&c);
        vectors++;
        if (vec_ok) vectors_ok++;
        if (getenv("AB_EVALS")) fprintf(stderr, "%s evals %ld\n", id, c.evals);   /* unit 013 report */
    }
#undef c
    printf("%s: %d/%d vectors, %d/%d expectations\n", name, vectors_ok, vectors,
           checks_ok, checks);
    if (getenv("AB_ARENA_PEAK")) fprintf(stderr, "arena peak %d\n", ar_peak());   /* unit 010b measurement */
    return (vectors_ok == vectors && checks_ok == checks) ? 0 : 1;
}

#ifndef AB_DEVICE
int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s VECTORS_FILE\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    if (!f) {
        perror(argv[1]);
        return 2;
    }
#ifndef AB_DEVICE
    ab_rows_set_window(screen_page_window);    /* unit 093: the selection's window, as the app registers it */
#endif
    int r = vectors_run(argv[1], f);
    fclose(f);
    return r;
}
#endif
