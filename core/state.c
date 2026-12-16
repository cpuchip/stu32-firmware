/* state: the calculator's state as a byte image (see state.h). */
#include <stdio.h>
#include <string.h>

#include "const.h"
#include "eqn.h"
#include "fmt.h"
#include "state.h"
#include "rows.h"

/* The operation codes of version 1: the position in this table is the code. Frozen: a later
 * firmware keeps this table (adding codes only at its end), so an image's program means the same
 * keys whatever the enum's order becomes. */
static const ab_op V1_OPS[] = {
    AB_K0, AB_K1, AB_K2, AB_K3, AB_K4, AB_K5, AB_K6, AB_K7, AB_K8, AB_K9, AB_KPOINT, AB_KE, AB_KCHS,
    AB_KBKSP, AB_ENTER, AB_RDN, AB_RUP, AB_XY, AB_LASTX, AB_CLX, AB_CLSTK, AB_ADD, AB_SUB, AB_MUL,
    AB_DIV, AB_EXP, AB_LN, AB_TENX, AB_LOG, AB_IDIV, AB_RMDR, AB_SQ, AB_SQRT, AB_INV, AB_POW,
    AB_XROOT, AB_PI, AB_DEG, AB_RAD, AB_GRAD, AB_SIN, AB_COS, AB_TAN, AB_ASIN, AB_ACOS, AB_ATAN,
    AB_SINH, AB_COSH, AB_TANH, AB_ASINH, AB_ACOSH, AB_ATANH, AB_PCT, AB_PCTCHG, AB_HMS, AB_HMSINV,
    AB_TODEG, AB_TORAD, AB_TOKG, AB_TOLB, AB_TOC, AB_TOF, AB_TOCM, AB_TOIN, AB_TOL, AB_TOGAL,
    AB_TOKM, AB_TOMILE, AB_FACT, AB_NCR, AB_NPR, AB_RAND, AB_SEED, AB_IP, AB_FP, AB_INTG, AB_RND,
    AB_ABS, AB_SGN, AB_TOPOL, AB_TOREC, AB_CONST, AB_SETFIX, AB_SETSCI, AB_SETENG, AB_SETALL,
    AB_STO, AB_RCL, AB_STOADD, AB_STOSUB, AB_STOMUL, AB_STODIV, AB_RCLADD, AB_RCLSUB, AB_RCLMUL,
    AB_RCLDIV, AB_XVAR, AB_VIEW, AB_CLVARS, AB_SIGMAPLUS, AB_SIGMAMINUS, AB_CLSIGMA, AB_XBAR,
    AB_YBAR, AB_XWBAR, AB_SX, AB_SY, AB_PSX, AB_PSY, AB_XHAT, AB_YHAT, AB_CORR, AB_SLOPE, AB_YINT,
    AB_NSUM, AB_SUMX, AB_SUMY, AB_SUMX2, AB_SUMY2, AB_SUMXY, AB_FDISP, AB_SETC, AB_RCLC, AB_SF,
    AB_CF, AB_DEC, AB_HEX, AB_OCT, AB_BIN, AB_KA, AB_KB, AB_KC, AB_KD, AB_KE_HEX, AB_KF, AB_SUF,
    AB_AND, AB_XOR, AB_OR, AB_NOT, AB_NAND, AB_NOR, AB_KI, AB_KTHETA, AB_XIY, AB_RTA, AB_ARG,
    AB_KVEC, AB_KCOMMA, AB_PRGM, AB_LBL, AB_RTN, AB_XEQ, AB_GTO, AB_GTOPOS, AB_RS, AB_PSE, AB_SST,
    AB_BST, AB_CLPGM, AB_TEST, AB_FS, AB_ISG, AB_DSE, AB_LIT, AB_INPUT, AB_CANCEL, AB_FN, AB_SOLVE,
    AB_INTEG, AB_EQN, AB_KEQ, AB_KPAREN, AB_KLEFT, AB_KRIGHT, AB_EQLINE, AB_KSPACE, AB_KREG,
    /* unit 021 */
    AB_EXPM1, AB_LN1P, AB_TWOX, AB_LOG2, AB_CLVARX, AB_CLALL,
    /* unit 027 (appended: the codes before keep their meaning in an image) */
    AB_BEEP,
    /* unit 039 (appended) */
    AB_CMPLX,
    /* unit 041 C (appended) */
    AB_CUBE, AB_CBRT,
    /* unit 097 (appended; an image holding one of these codes is version 26, so an older build refuses it whole rather
       than misread it) */
    AB_ERF, AB_ERFC, AB_NCDF, AB_NCDFC, AB_NCDFINV,
};
#define V1_N_096 (V1_N0 - 5)    /* the codes before 097's */
#define V1_N ((int)(sizeof V1_OPS / sizeof V1_OPS[0]))
#define V1_N0 V1_N

/* The image version from which each status may be the message showing, in abn_status's order; 0 for one that never
   shows as a message (the brief notices). A status added to abn.h fails the assert below until it has its entry here
   (056: four were added without one, and an image saved while one showed was refused). */
static const uint8_t STATUS_SINCE[] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, /* ABN_OK .. ABN_BAD_IMAGE */
    1, 1,                       /* ABN_OVERFLOW, ABN_UNDERFLOW (unit 026) */
    0, 0, 0, 0,                 /* ABN_RPN_ONLY, ABN_STU_ONLY, ABN_NO_EQN, ABN_NO_VAR: brief notices */
    12, 12, 12, 12,             /* CAS 004: ABN_CAS_TOO_LONG .. ABN_CAS_COPY */
    14,                         /* unit 047: ABN_TOO_DEEP */
    15, 15, 15, 15,             /* unit 048: ABN_CAS_NOT_POLY .. ABN_CAS_EXPR_ONLY */
    16, 16, 16, 16,             /* unit 056: ABN_CAS_IMPROPER .. ABN_CAS_BOUND_REAL */
    18,                         /* CAS 015: ABN_CAS_UNDECIDED */
    19, 19, 19,                 /* unit 070: ABN_CAS_NO_CLOSED .. ABN_CAS_WHERE */
    0,                          /* unit 073: ABN_NOT_IN_EQN, a brief notice */
    21, 21, 21,                 /* unit 082: ABN_EXPR_FULL, ABN_NOT_NUMBER, ABN_OLDER_FW (4C) */
    22,                         /* the CAS 038 repin: ABN_CAS_CONDITION */
    27,                         /* unit 099: ABN_NO_REGISTER */
    28, 28, 28, 28,             /* T371: ABN_MAT_SIZE .. ABN_MAT_NOT_NUMERIC */
};
_Static_assert(sizeof STATUS_SINCE == ABN_STATUS_LAST + 1, "an image version for every status (STATUS_SINCE)");

static bool status_in_image(unsigned st, int version)
{
    return st <= ABN_STATUS_LAST && STATUS_SINCE[st] && version >= STATUS_SINCE[st];
}

enum { T_MODES = 1, T_STACK, T_VARS, T_STAT, T_IND, T_PROG, T_EQNS, T_ENTRY, T_EDITOR, T_RUN, T_SOLVE, T_MODE25, T_ALG,
       T_EQMODEL, T_TABLE, T_GRAPH, T_ZOOM, T_CAS, T_ENG, T_EQNOTE, T_CASCPLX,
       T_ROWREF, T_ROWS,       /* unit 089 (version 23): the rows values hold; the device's save, the page */
       T_BARE,                 /* unit 090 (version 24): which of X, Y, Z, T are bare (B′), in STU, when one is */
       T_ROUNDED,              /* unit 096 (version 25): which values are rounded, in STU, always; in every mode since
                                  unit 111 (an image without it is older than the mark, in any mode: its values
                                  untracked, loaded rounded) */
       T_STATRND };            /* unit 111 (version 29): which statistics registers are rounded, in every mode, always
                                  (an image without it is older: its registers in use load rounded) */

#define BUILTIN2 "\x01" "2*2 lin. solve"
#define BUILTIN3 "\x01" "3*3 lin. solve"

uint32_t ab_crc32(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

/* ---- writing ---- */

typedef struct {
    uint8_t *buf;
    size_t cap, len;
    const ab_calc *c;       /* the expressions' texts (unit 082); NULL where no value can be one */
    unsigned ver;           /* the lowest version the content written so far needs (082: 20 without an expression) */
    const uint8_t *ref;     /* ab_state_same: each byte compared with ref's (cap its length), nothing written */
    bool differ;
    bool rows;              /* unit 089: the page too (ab_state_save_rows) */
} wr;

/* A byte at position at: written, or (ab_state_same) compared */
static void wput(wr *w, size_t at, unsigned v)
{
    if (w->ref) {
        if (at >= w->cap || w->ref[at] != (uint8_t)v) w->differ = true;
    } else if (at < w->cap) {
        w->buf[at] = (uint8_t)v;
    }
}

static void w8(wr *w, unsigned v)
{
    wput(w, w->len, v);
    w->len++;
}

/* A placeholder of n bytes patched later (a size, the version): not compared, its patch is */
static void wheld(wr *w, uint32_t v, int n)
{
    for (int i = 0; i < n; i++, w->len++)
        if (!w->ref && w->len < w->cap) w->buf[w->len] = (uint8_t)(v >> (8 * i));
}
static void w16(wr *w, unsigned v) { w8(w, v & 0xFF); w8(w, (v >> 8) & 0xFF); }
static void w32(wr *w, uint32_t v) { w16(w, v & 0xFFFF); w16(w, v >> 16); }
static void wi32(wr *w, int32_t v) { w32(w, (uint32_t)v); }
static void w64(wr *w, uint64_t v) { w32(w, (uint32_t)v); w32(w, (uint32_t)(v >> 32)); }

static void wbytes(wr *w, const char *s, size_t n)
{
    for (size_t i = 0; i < n; i++) w8(w, (uint8_t)s[i]);
}

static void wtext(wr *w, const char *s)
{
    size_t n = strlen(s);
    w16(w, (unsigned)n);
    wbytes(w, s, n);
}

/* A number: sign, exponent, the 113-bit coefficient in four 32-bit limbs, from the engine's
   exact text form ([+-]digitsE[+-]exponent). */
static void wnum(wr *w, const abn *a)
{
    char t[ABN_TEXT_MAX];
    uint32_t l[4] = {0, 0, 0, 0};
    const char *p = t + 1;
    abn_to_text(a, t, sizeof t);
    for (; *p >= '0' && *p <= '9'; p++) {
        uint64_t carry = (uint64_t)(*p - '0');
        for (int i = 0; i < 4; i++) {
            uint64_t v = (uint64_t)l[i] * 10u + carry;
            l[i] = (uint32_t)v;
            carry = v >> 32;
        }
    }
    {
        long e = 0;
        bool en = false;
        if (*p == 'E') p++;
        if (*p == '+' || *p == '-') en = *p++ == '-';
        for (; *p >= '0' && *p <= '9'; p++) e = e * 10 + (*p - '0');
        w8(w, t[0] == '-');
        w16(w, (unsigned)(uint16_t)(int16_t)(en ? -e : e));
    }
    for (int i = 0; i < 4; i++) w32(w, l[i]);
}

static bool is_zero_bits(const abn *a)
{
    abn z = abn_zero();
    return memcmp(a, &z, sizeof z) == 0;
}

/* A value: kind, length, which parts are not the all-zero number, those parts. From version 21 (unit 082): an
   expression is its kind, its text's length and a mask of 0, then the text (by content: the store's slot never reaches
   the image); a name its kind and the letter's index, mask 0. */
static void wval(wr *w, const ab_val *v)
{
    const abn *part[3] = {&v->re, &v->im, &v->p3};
    unsigned mask = 0;
    if (ab_is_sym(v)) {
        const char *t = w->c ? ab_expr_text(w->c, v) : NULL;
        size_t n = t && v->kind == AB_EXPR ? strlen(t) : 0;
        w8(w, (unsigned)v->kind);
        w8(w, v->kind == AB_EXPR ? (unsigned)n : (unsigned)v->len);
        w8(w, 0);
        if (n) wbytes(w, t, n);
        if (w->ver < 21) w->ver = 21;
        return;
    }
    for (int i = 0; i < 3; i++)
        if (!is_zero_bits(part[i])) mask |= 1u << i;
    w8(w, (unsigned)v->kind);
    w8(w, (unsigned)v->len);
    w8(w, mask);
    for (int i = 0; i < 3; i++)
        if (mask >> i & 1) wnum(w, part[i]);
}

static void wentry(wr *w, const ab_entry *e)
{
    w8(w, e->active);
    w8(w, (unsigned)e->len);
    wbytes(w, e->text, (size_t)e->len);
    w8(w, e->mant_neg);
    w8(w, e->exp_neg);
    w8(w, (unsigned)e->back);               /* version 2 */
}

/* A section: its tag, a size patched in once the payload is written. */
static size_t sec_begin(wr *w, unsigned tag)
{
    size_t at;
    w16(w, tag);
    at = w->len;
    wheld(w, 0, 4);
    return at;
}

static void sec_end(wr *w, size_t at)
{
    uint32_t n = (uint32_t)(w->len - at - 4);
    for (int i = 0; i < 4; i++) wput(w, at + (size_t)i, n >> (8 * i));
}

static int op_code(ab_op op)
{
    for (int i = 0; i < V1_N; i++)
        if (V1_OPS[i] == op) return i;
    return -1;
}

static int kind_code(int k) { return k == AB_SOLVE ? 1 : k == AB_INTEG ? 2 : 0; }

static size_t state_write(wr *wp);

size_t ab_state_save(const ab_calc *c, uint8_t *buf, size_t cap)
{
    wr w = {buf, cap, 0, c, 20, NULL, false, false};
    if (c->running) return 0;
    return state_write(&w);
}

size_t ab_state_save_rows(const ab_calc *c, uint8_t *buf, size_t cap)
{
    wr w = {buf, cap, 0, c, 20, NULL, false, true};
    if (c->running) return 0;
    return state_write(&w);
}

size_t ab_val_encode(const ab_calc *c, const ab_val *v, uint8_t *out, size_t cap)
{
    wr w = {out, cap, 0, c, 20, NULL, false, false};
    wval(&w, v);
    return w.len;
}

bool ab_state_same(const ab_calc *c, const uint8_t *img, size_t n)
{
    wr w = {NULL, n, 0, c, 20, img, false, false};
    if (c->running || !img) return false;
    return state_write(&w) == n && !w.differ;
}

static size_t state_write(wr *wp)
{
    wr w = *wp;
    const ab_calc *c = w.c;
    size_t s;
    wbytes(&w, "ABSI", 4);
    wheld(&w, AB_STATE_VERSION, 2);             /* the version, patched below (082) */
    w16(&w, 0);
    wheld(&w, 0, 4);                            /* the length, patched below */

    s = sec_begin(&w, T_MODES);
    w8(&w, (unsigned)c->angle);
    w8(&w, (unsigned)c->disp_mode);
    w8(&w, (unsigned)c->disp_n);
    w8(&w, (unsigned)c->base);
    w8(&w, c->fdisp);
    w16(&w, (unsigned)c->frac_c);
    w8(&w, c->flag8);
    w8(&w, c->flag9);
    w8(&w, c->cpolar);
    w16(&w, c->flags);
    w64(&w, c->rng);
    w8(&w, c->yes);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->fn);
    w8(&w, c->lift);
    w8(&w, c->m35);                         /* version 2 */
    w8(&w, c->msg);
    {
        int code = op_code((ab_op)c->err_op);   /* version 3: what the message says */
        w16(&w, (unsigned)(code < 0 ? 0xFFFF : code));
        if (code >= V1_N_096 && w.ver < 26) w.ver = 26;                  /* (097) */
        wi32(&w, c->err_arg);
        w8(&w, (unsigned)kind_code(c->err_active));
        w8(&w, (unsigned)c->err_status);
        if ((unsigned)c->err_status <= ABN_STATUS_LAST && STATUS_SINCE[c->err_status] > w.ver)
            w.ver = STATUS_SINCE[c->err_status];    /* (082: MEMORY FULL and NOT A NUMBER need 21) */
        wval(&w, &c->err_x);
    }
    w8(&w, c->viewing);                     /* version 4: a keyboard VIEW's display, which decides what
                                               C and backspace do next (abacus #3982) */
    wi32(&w, c->viewing ? c->view_id : 0);
    sec_end(&w, s);

    s = sec_begin(&w, T_STACK);
    wval(&w, &c->x);
    wval(&w, &c->y);
    wval(&w, &c->z);
    wval(&w, &c->t);
    wval(&w, &c->lastx);
    sec_end(&w, s);

    s = sec_begin(&w, T_VARS);
    {
        int n = 0;
        for (int i = 0; i < 26; i++)
            n += !(c->var[i].kind == AB_REAL && is_zero_bits(&c->var[i].re) && is_zero_bits(&c->var[i].im) &&
                   is_zero_bits(&c->var[i].p3) && c->var[i].len == 0);
        w8(&w, (unsigned)n);
        for (int i = 0; i < 26; i++) {
            const ab_val *v = &c->var[i];
            if (v->kind == AB_REAL && is_zero_bits(&v->re) && is_zero_bits(&v->im) && is_zero_bits(&v->p3) && v->len == 0)
                continue;
            w8(&w, (unsigned)i);
            wval(&w, v);
        }
    }
    sec_end(&w, s);

    s = sec_begin(&w, T_STAT);
    {
        unsigned mask = 0;
        for (int i = 0; i < AB_STAT_REGS; i++)
            if (!is_zero_bits(&c->stat[i])) mask |= 1u << i;
        w8(&w, mask);
        for (int i = 0; i < AB_STAT_REGS; i++)
            if (mask >> i & 1) wnum(&w, &c->stat[i]);
    }
    sec_end(&w, s);

    s = sec_begin(&w, T_IND);
    w16(&w, (unsigned)(uint16_t)(int16_t)c->ind_top);
    for (int i = 0; i <= c->ind_top; i++) wnum(&w, &c->ind[i]);
    sec_end(&w, s);

    s = sec_begin(&w, T_PROG);
    w16(&w, (unsigned)c->prog_len);
    for (int i = 0; i < c->prog_len; i++) {
        int op = c->prog[i].op;
        w16(&w, (unsigned)op_code((ab_op)op));
        if (op_code((ab_op)op) >= V1_N_096 && w.ver < 26) w.ver = 26;   /* (097: a code an older build lacks) */
        if (op == AB_LIT) wval(&w, &c->lit[c->prog[i].arg]);
        else if (op == AB_EQLINE) wtext(&w, c->peqn[c->prog[i].arg]);
        else wi32(&w, c->prog[i].arg);
    }
    sec_end(&w, s);

    s = sec_begin(&w, T_EQNS);
    w8(&w, (unsigned)c->eqn_count);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->eqn_cur);
    for (int i = 0; i < c->eqn_count; i++) wtext(&w, c->eqn[i]);
    sec_end(&w, s);

    s = sec_begin(&w, T_ENTRY);
    wentry(&w, &c->entry);
    wentry(&w, &c->entry1);
    w8(&w, (unsigned)c->cpart);
    wentry(&w, &c->ventry[0]);
    wentry(&w, &c->ventry[1]);
    w8(&w, (unsigned)c->vlen);
    w8(&w, c->prgm);
    wval(&w, &c->plit);
    sec_end(&w, s);

    s = sec_begin(&w, T_EDITOR);
    w8(&w, c->eqn_mode);
    w8(&w, c->eqn_typing && !c->cas_def && !c->cas_pop);  /* (057: QUOT's and GCD's g likewise) */   /* unit 056: a bound of ∫AB being typed isn't kept: a restart cancels the
                                               step, as the list was before it (#5630 rule 1) */
    w8(&w, (unsigned)(uint8_t)(int8_t)c->eqn_edit);
    wtext(&w, c->cas_def || c->cas_pop ? "" : c->ebuf);
    w16(&w, c->cas_def || c->cas_pop ? 0u : (unsigned)c->ecur);
    w16(&w, (unsigned)c->eqn_errpos);
    w8(&w, (unsigned)c->eqn_pending);
    w8(&w, (unsigned)c->eqn_nvars);
    for (int i = 0; i < c->eqn_nvars; i++) w8(&w, (unsigned)c->eqn_vars[i]);
    w8(&w, (unsigned)c->eqn_next);
    sec_end(&w, s);

    s = sec_begin(&w, T_RUN);
    w16(&w, (unsigned)(uint16_t)(int16_t)c->pc);
    w8(&w, (unsigned)c->rdepth);
    for (int i = 0; i < c->rdepth; i++) w16(&w, (unsigned)(uint16_t)(int16_t)c->rstack[i]);
    w8(&w, (unsigned)c->rbase);
    w8(&w, (unsigned)c->stop);
    wi32(&w, c->stop_var);
    w16(&w, (unsigned)c->stop_line);
    w32(&w, (uint32_t)c->evals);
    w16(&w, (unsigned)(uint16_t)(int16_t)c->peq_line);
    w8(&w, c->peq_ready);
    w32(&w, (uint32_t)(c->stop == AB_STOP_SLICE ? c->run_lines : 0));   /* used only to go on */
    sec_end(&w, s);

    s = sec_begin(&w, T_SOLVE);
    w8(&w, (unsigned)kind_code(c->active));
    wi32(&w, c->solve_var);
    w8(&w, (unsigned)c->solve_phase);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->fn_eqn);
    w8(&w, c->ev_cached);
    wnum(&w, &c->ev_cx);
    wnum(&w, &c->ev_cf);
    w8(&w, (unsigned)c->ev_cst);
    wval(&w, &c->ev_y);
    wval(&w, &c->ev_z);
    wval(&w, &c->ev_t);
    w8(&w, (unsigned)kind_code(c->susp.kind));
    wi32(&w, c->susp.var);
    wi32(&w, c->susp.code);
    wval(&w, &c->susp.x);
    wval(&w, &c->susp.y);
    wval(&w, &c->susp.z);
    wval(&w, &c->susp.t);
    wval(&w, &c->susp.lastx);
    wval(&w, &c->susp.var0);
    w8(&w, c->susp.lift);
    w16(&w, (unsigned)(uint16_t)(int16_t)c->susp.pc);
    w8(&w, (unsigned)c->susp.rbase);
    w8(&w, (unsigned)c->susp.rdepth);
    w8(&w, c->susp.from_prog);
    sec_end(&w, s);

    s = sec_begin(&w, T_MODE25);                /* version 5 (unit 025): i, the labels' modes */
    wval(&w, &c->var[26]);
    for (int l = 0; l < 26; l++) w8(&w, c->lmode[l]);
    w8(&w, c->err_m35);
    sec_end(&w, s);

    s = sec_begin(&w, T_ALG);                   /* version 6 (unit 029): STU, ALG and ANS */
    w8(&w, c->stu);
    w8(&w, c->alg);
    w8(&w, c->alg_shown);
    wval(&w, &c->ans);
    sec_end(&w, s);

    s = sec_begin(&w, T_EQMODEL);               /* version 7 (unit 031): each equation's model, the list's
                                                   then the program's lines in order */
    w8(&w, (unsigned)c->eqn_count);
    for (int i = 0; i < c->eqn_count; i++) w8(&w, c->eqn_model[i]);
    {
        int n = 0;
        for (int i = 0; i < c->prog_len; i++) n += c->prog[i].op == AB_EQLINE;
        w8(&w, (unsigned)n);
        for (int i = 0; i < c->prog_len; i++)
            if (c->prog[i].op == AB_EQLINE) w8(&w, c->peqn_model[c->prog[i].arg]);
    }
    sec_end(&w, s);

    s = sec_begin(&w, T_TABLE);                 /* version 8 (unit 032): TABLE's settings and the open table */
    w8(&w, (unsigned)(uint8_t)(int8_t)c->tbl_var);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->tbl_v);
    w8(&w, c->tbl_start_set);
    wnum(&w, &c->tbl_start);
    wnum(&w, &c->tbl_step);
    w8(&w, c->tbl_on);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->tbl_eq);
    wi32(&w, c->tbl_k);
    sec_end(&w, s);

    s = sec_begin(&w, T_GRAPH);                 /* version 9 (unit 033): GRAPH's window and the open graph */
    wnum(&w, &c->gr_xmin);
    wnum(&w, &c->gr_xmax);
    wnum(&w, &c->gr_ymin);
    wnum(&w, &c->gr_ymax);
    w8(&w, c->gr_auto);
    w8(&w, c->gr_on);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->gr_eq);
    w8(&w, (unsigned)(uint8_t)(int8_t)c->gr_v);
    w16(&w, (unsigned)c->gr_cur);
    sec_end(&w, s);

    s = sec_begin(&w, T_ZOOM);                  /* version 10 (unit 040): the plot screen's cursor, zooms, tool */
    w16(&w, (unsigned)c->gr_row);
    w8(&w, c->gr_trace);
    w8(&w, c->gr_mark);
    w16(&w, (unsigned)c->gr_mcol);
    w16(&w, (unsigned)c->gr_mrow);
    wnum(&w, &c->gr_hf);
    wnum(&w, &c->gr_vf);
    w8(&w, c->gr_has_last);
    w8(&w, c->gr_last_auto);
    wnum(&w, &c->gr_lxmin);
    wnum(&w, &c->gr_lxmax);
    wnum(&w, &c->gr_lymin);
    wnum(&w, &c->gr_lymax);
    w8(&w, (unsigned)c->gr_res_kind);
    wnum(&w, &c->gr_res);
    wnum(&w, &c->gr_res_b);
    sec_end(&w, s);

    s = sec_begin(&w, T_CAS);                   /* version 12 (CAS 004): SUBST's replacement typed, a refusal's name */
    w8(&w, c->cas_sub);
    wtext(&w, c->cas_bad);
    sec_end(&w, s);

    s = sec_begin(&w, T_ENG);                   /* version 13 (unit 041 C, B4): ENG→ / ←ENG's view of X */
    w8(&w, c->eng_on);
    w16(&w, c->eng_on ? (unsigned)(uint16_t)c->eng_e : 0);     /* a view gone keeps no exponent or place */
    w16(&w, c->eng_on ? (unsigned)(uint16_t)c->eng_low : 0);
    sec_end(&w, s);

    s = sec_begin(&w, T_EQNOTE);                /* version 17 (unit 057): each equation's label, the list's order */
    w8(&w, (unsigned)c->eqn_count);
    for (int i = 0; i < c->eqn_count; i++) w8(&w, c->eqn_note[i]);
    sec_end(&w, s);

    s = sec_begin(&w, T_CASCPLX);               /* version 20 (unit 076): CAS3's CPLX, SOLVE's complex roots */
    w8(&w, c->cas_cplx);
    sec_end(&w, s);

    {                                           /* version 23 (unit 089): only when a value holds a row */
        uint32_t held[33];
        int nh = ab_rows_held(c, held);
        if (nh || c->row_top) {
            s = sec_begin(&w, T_ROWREF);
            w32(&w, c->row_top);
            for (int i = 0; i < 33; i++) {
                const ab_val *v = i < 6 ? (const ab_val *[]){&c->x, &c->y, &c->z, &c->t, &c->lastx, &c->ans}[i]
                                        : &c->var[i - 6];
                w32(&w, v->row);
            }
            sec_end(&w, s);
            if (w.ver < 23) w.ver = 23;
        }
        if (w.rows && ab_rows_count(c) > 0) {   /* the page: the newest within the budget, and the held ones before */
            uint32_t end = ab_rows_visible_len(c), cut = ab_rows_cut(c, AB_ROWS_SAVE), n = 0, left = 0;
            for (uint32_t at = 0; at < end; at += (uint32_t)(c->rows[at] | c->rows[at + 1] << 8)) {
                uint32_t sr = (uint32_t)c->rows[at + 2] | (uint32_t)c->rows[at + 3] << 8 |
                              (uint32_t)c->rows[at + 4] << 16 | (uint32_t)c->rows[at + 5] << 24;
                bool keep = at >= cut;
                for (int i = 0; i < nh && !keep; i++) keep = held[i] == sr;
                if (keep) n++;
                else left++;
            }
            s = sec_begin(&w, T_ROWS);
            w32(&w, c->rows_next);
            w32(&w, c->rows_dropped + left);    /* what this save leaves out counts as dropped once it is loaded */
            w32(&w, n);
            for (uint32_t at = 0; at < end;) {
                uint32_t len = (uint32_t)(c->rows[at] | c->rows[at + 1] << 8);
                uint32_t sr = (uint32_t)c->rows[at + 2] | (uint32_t)c->rows[at + 3] << 8 |
                              (uint32_t)c->rows[at + 4] << 16 | (uint32_t)c->rows[at + 5] << 24;
                bool keep = at >= cut;
                for (int i = 0; i < nh && !keep; i++) keep = held[i] == sr;
                if (keep) {                     /* (096: the rounded bit is RAM's; T_ROUNDED carries it) */
                    wbytes(&w, (const char *)c->rows + at, 12);
                    w8(&w, c->rows[at + 12] & ~AB_ROWF_ROUNDED);
                    wbytes(&w, (const char *)c->rows + at + 13, len - 13);
                }
                at += len;
            }
            sec_end(&w, s);
            if (w.ver < 23) w.ver = 23;
        }
    }

    {                                           /* version 24 (unit 090): the bare marks, STU's only (a 33s or 35s image
                                                   is as before); after T_STACK, whose values it marks */
        unsigned m = (unsigned)c->x.bare | (unsigned)c->y.bare << 1 | (unsigned)c->z.bare << 2 | (unsigned)c->t.bare << 3;
        if (c->stu && m) {
            s = sec_begin(&w, T_BARE);
            w8(&w, m);
            sec_end(&w, s);
            if (w.ver < 24) w.ver = 24;
        }
    }

    {                                           /* version 25 (unit 096): the mark, always: X Y Z T LASTx ANS. Unit 111
                                                   (T392, abacus #24748): in every mode, not STU's only: a 33s or 35s
                                                   save then STU read its values exact. So an image this build writes
                                                   always has it, and one without it is an older build's, in any mode
                                                   the 27 letters, then the rounded rows the page section kept */
        const ab_val *six[6] = {&c->x, &c->y, &c->z, &c->t, &c->lastx, &c->ans};
        unsigned m = 0;
        uint32_t vm = 0, n = 0;
        for (int i = 0; i < 6; i++) m |= (unsigned)(six[i]->rounded != 0) << i;
        for (int i = 0; i < 27; i++) vm |= (uint32_t)(c->var[i].rounded != 0) << i;
        uint32_t held[33], end = 0, cut = 0;
        int nh = 0;
        if (w.rows && ab_rows_count(c) > 0) {
            nh = ab_rows_held(c, held);
            end = ab_rows_visible_len(c), cut = ab_rows_cut(c, AB_ROWS_SAVE);
        }
        for (int pass = 0; pass < 2; pass++) {  /* the count, then the serials: as T_ROWS keeps them */
            if (pass) w32(&w, n);
            for (uint32_t at = 0; at < end; at += (uint32_t)(c->rows[at] | c->rows[at + 1] << 8)) {
                uint32_t sr = (uint32_t)c->rows[at + 2] | (uint32_t)c->rows[at + 3] << 8 |
                              (uint32_t)c->rows[at + 4] << 16 | (uint32_t)c->rows[at + 5] << 24;
                bool keep = at >= cut;
                for (int i = 0; i < nh && !keep; i++) keep = held[i] == sr;
                if (!keep || !(c->rows[at + 12] & AB_ROWF_ROUNDED)) continue;
                if (pass) w32(&w, sr);
                else n++;
            }
            if (!pass) {
                s = sec_begin(&w, T_ROUNDED);
                w8(&w, m);
                w32(&w, vm);
            }
        }
        sec_end(&w, s);
        if (w.ver < 25) w.ver = 25;
    }
    {                                           /* version 29 (unit 111, T392): the statistics registers' bits, in
                                                   every mode (abacus #24748), always */
        s = sec_begin(&w, T_STATRND);
        w8(&w, c->stat_rnd & 0x3Fu);
        sec_end(&w, s);
        if (w.ver < 29) w.ver = 29;
    }

    {                                           /* unit 099 (version 27): STU's own indirect model. An image with anything
                                                   stamped STU, or in STU, is written at 27 at least, so a load can tell
                                                   it from an older one, whose STU labels' (I) lines meant the 35s's */
        bool stu = c->stu;
        for (int l = 0; l < 26 && !stu; l++) stu = c->lmode[l] == AB_MODEL_STU;
        for (int i = 0; i < c->eqn_count && !stu; i++) stu = c->eqn_model[i] == AB_MODEL_STU;
        for (int i = 0; i < c->prog_len && !stu; i++)
            stu = c->prog[i].op == AB_EQLINE && c->prog[i].arg >= 0 && c->prog[i].arg < AB_PEQN_MAX &&
                  c->peqn_model[c->prog[i].arg] == AB_MODEL_STU;
        if (stu && w.ver < 27) w.ver = 27;
    }

    {
        size_t total = w.len + 4;
        for (int i = 0; i < 2; i++)                 /* the version the content needs (082), at most this build's; in
                                                       STU always 27 now (099; 25 was 096 T_ROUNDED) */
            wput(&w, 4 + (size_t)i, w.ver >> (8 * i));
        for (int i = 0; i < 4; i++) wput(&w, 8 + (size_t)i, total >> (8 * i));
        if (w.ref) {                            /* the checksum of ref's bytes (ours, where they're the same), compared */
            if (total == w.cap) w32(&w, ab_crc32(w.ref, w.len));
            else w.differ = true, w.len += 4;
        } else if (total <= w.cap) w32(&w, ab_crc32(w.buf, w.len));
        else w.len += 4;
        wp->differ = w.differ;
        return total;
    }
}

size_t ab_state_label_bytes(const ab_calc *c, int l)
{
    if (l < 0 || l >= 26 || c->labelpos[l] < 0 || c->labelpos[l] >= c->prog_len) return 0;
    wr w = {NULL, 0, 0, NULL, 20, NULL, false, false};       /* counts only (a literal is never an expression) */
    for (int i = c->labelpos[l]; i < c->prog_len && (i == c->labelpos[l] || c->prog[i].op != AB_LBL); i++) {
        int op = c->prog[i].op;
        w16(&w, (unsigned)op_code((ab_op)op));
        if (op == AB_LIT) wval(&w, &c->lit[c->prog[i].arg]);
        else if (op == AB_EQLINE) wtext(&w, c->peqn[c->prog[i].arg]);
        else wi32(&w, c->prog[i].arg);
    }
    return w.len;
}

/* ---- reading ---- */

typedef struct {
    const uint8_t *p;
    size_t len, pos;
    bool bad;
    ab_calc *c;             /* NULL: check only */
    /* what later sections are checked against */
    int prog_len, eqn_count;
    bool builtin[AB_EQN_MAX + 2];
    unsigned version;       /* the image's: fields a version lacks keep their defaults */
    bool mode25;            /* its version-5 section was read (unit 025) */
    bool m35, prgm, emode, typing;  /* what the ALG section is checked against (unit 029) */
    int peq_count;                  /* the program's equation lines (unit 031's section) */
    int eqn_cur;                    /* unit 111: the list's current equation as its section gave it, -1 at the top */
    bool stu, typing_num;           /* what the TABLE section is checked against (unit 032) */
    unsigned base;                  /* and the ENG view (041 C): the base, and whether X is real */
    bool xreal;
    bool entry_seen;                /* (rentry: the last entry read was active) */
    bool table_on;                  /* an open table: no open graph beside it (unit 033) */
    int edit;
    /* unit 082: the expressions' texts met so far, as offsets into the image (one slot each, in the order met; the same
       text twice shares a slot) */
    uint32_t xoff[AB_EXPR_SLOTS];
    uint8_t xlen[AB_EXPR_SLOTS];
    int nx;
    bool dropped;                   /* 4C: a newer image, or a section this build can't read skipped: OLDER FIRMWARE */
    unsigned drop;                  /* unit 112: positions left stale, dropped (AB_DROP_*): the data loads, the run stops */
    bool had_rows;                  /* unit 089: the page was in it (the device's save) */
    bool had_rounded;               /* unit 096: T_ROUNDED was in it */
    bool had_statrnd;               /* unit 111: T_STATRND was in it */
} rd;

static unsigned r8(rd *r)
{
    if (r->pos >= r->len) {
        r->bad = true;
        return 0;
    }
    return r->p[r->pos++];
}
static unsigned r16(rd *r) { unsigned a = r8(r); return a | r8(r) << 8; }
static uint32_t r32(rd *r) { uint32_t a = r16(r); return a | (uint32_t)r16(r) << 16; }
static int ri16(rd *r) { return (int16_t)(uint16_t)r16(r); }
static int ri8(rd *r) { return (int8_t)(uint8_t)r8(r); }
static int32_t ri32(rd *r) { return (int32_t)r32(r); }
static uint64_t r64(rd *r) { uint64_t a = r32(r); return a | (uint64_t)r32(r) << 32; }

static void need_at(rd *r, bool ok, int line)
{
#ifdef STATE_DEBUG
    if (!ok && !r->bad) fprintf(stderr, "state: check at line %d failed (offset %lu)\n", line, (unsigned long)r->pos);
#else
    (void)line;
#endif
    if (!ok) r->bad = true;
}
#define need(r, ok) need_at(r, ok, __LINE__)

/* Unit 112 (T393, abacus #24776, ruled): "if the checksum is good and the user's data reads whole, a wrong mode or
   position never costs them their memory." need() is for the user's data (numbers, values, texts, the program, the
   equations, the variables, the statistics, the indirect registers, the rows) and a section's own framing; a mode or a
   position that can't be goes through fix(): the caller puts the field back to the default the load's MEMORY CLEAR
   set, and the load reports it (load_dropped). Rev A's boot clears memory on a refusal, so the line is drawn here. */
static bool fix(rd *r, bool ok, unsigned bit)
{
    if (!ok) r->drop |= bit;
    return ok;
}

/* 10^34, the first coefficient past decimal128's 34 digits, in 32-bit limbs */
static const uint32_t P34[4] = {0x00000000u, 0x378D8E64u, 0xBEAD87C0u, 0x0001ED09u};

static void rnum(rd *r, abn *out)
{
    uint32_t l[4];
    unsigned sign = r8(r);
    int e = ri16(r);
    char digits[48], t[64];
    int nd = 0;
    abn v;
    for (int i = 0; i < 4; i++) l[i] = r32(r);
    if (r->bad) return;
    need(r, sign <= 1 && e >= -6176 && e <= 6111);
    {
        int k = 3;
        while (k >= 0 && l[k] == P34[k]) k--;
        need(r, k >= 0 && l[k] < P34[k]);    /* the coefficient is below 10^34 */
    }
    if (r->bad) return;
    /* the coefficient's decimal digits, by repeated division by 10 */
    do {
        uint64_t rem = 0;
        for (int i = 3; i >= 0; i--) {
            uint64_t cur = (rem << 32) | l[i];
            l[i] = (uint32_t)(cur / 10u);
            rem = cur % 10u;
        }
        digits[nd++] = (char)('0' + rem);
    } while (l[0] | l[1] | l[2] | l[3]);
    {
        int k = 0;
        t[k++] = sign ? '-' : '+';
        while (nd > 0) t[k++] = digits[--nd];
        k += sprintf(t + k, "E%+d", e);
        t[k] = '\0';
    }
    /* the engine must take it exactly, and give the same form back */
    {
        char back[ABN_TEXT_MAX];
        need(r, abn_from_text_exact(&v, t) == ABN_OK);
        if (r->bad) return;
        abn_to_text(&v, back, sizeof back);
        need(r, strcmp(back, t) == 0);
    }
    if (!r->bad && out) *out = v;
}

/* an expression's text of n bytes at the read position (082): printable, its slot the one an equal text met before
   took, else the next */
static int rexpr(rd *r, unsigned n)
{
    int k;
    need(r, n >= 1 && n < AB_EQN_LEN && n <= r->len - r->pos);
    if (r->bad) return -1;
    for (unsigned i = 0; i < n; i++) need(r, r->p[r->pos + i] >= 0x20);
    for (k = 0; k < r->nx; k++)
        if (r->xlen[k] == n && !memcmp(r->p + r->xoff[k], r->p + r->pos, n)) break;
    if (k == r->nx) {
        need(r, r->nx < AB_EXPR_SLOTS);         /* more than the store holds: not an image a store wrote */
        if (r->bad) return -1;
        r->xoff[k] = (uint32_t)r->pos;
        r->xlen[k] = (uint8_t)n;
        r->nx++;
        if (r->c) {
            memcpy(r->c->exprs[k], r->p + r->pos, n);
            r->c->exprs[k][n] = '\0';
        }
    }
    r->pos += n;
    return k;
}

/* sym: the place may hold an expression or a name (082; not a program's literal: no op puts one there. ANS may: RPN
   to ALG sets ANS to X) */
static void rval(rd *r, ab_val *out, bool sym)
{
    unsigned kind = r8(r), len = r8(r), mask = r8(r);
    ab_val v;
    memset(&v, 0, sizeof v);
    v.re = v.im = v.p3 = abn_zero();
    if (!r->bad && kind > AB_NAME && r->version > AB_STATE_VERSION) {
        /* 4C (Michael's s3-old-firmware: "graceful degradation"): a newer firmware's kind, its own len and mask, then a
           16-bit byte count and that many bytes. Loaded as 0, the rest kept, OLDER FIRMWARE showing. In an image of this
           build's version or older no such kind exists, and it is refused. */
        unsigned n = r16(r);
        need(r, n <= r->len - r->pos);
        if (r->bad) return;
        r->pos += n;
        r->dropped = true;
        if (out) *out = v;
        return;
    }
    if (!r->bad && (kind == AB_EXPR || kind == AB_NAME)) {
        need(r, sym && r->version >= 21 && mask == 0 && (kind == AB_EXPR || len <= 26));
        if (r->bad) return;
        v.kind = (ab_kind)kind;
        v.len = kind == AB_EXPR ? rexpr(r, len) : (int)len;
        if (!r->bad && out) *out = v;
        return;
    }
    need(r, kind <= AB_VECTOR && mask <= 7 && (kind == AB_VECTOR ? len >= 1 && len <= 3 : len == 0));
    if (r->bad) return;
    v.kind = (ab_kind)kind;
    v.len = (int)len;
    if (mask & 1) rnum(r, &v.re);
    if (mask & 2) rnum(r, &v.im);
    if (mask & 4) rnum(r, &v.p3);
    if (!r->bad && out) *out = v;
}

/* Unit 089: one value from a row's record, never through the store: an expression's or a name's text into text */
static void rval_text(rd *r, ab_val *out, char *text, size_t tcap)
{
    unsigned kind = r8(r), len = r8(r), mask = r8(r);
    ab_val v;
    memset(&v, 0, sizeof v);
    v.re = v.im = v.p3 = abn_zero();
    if (text && tcap) text[0] = '\0';
    if (!r->bad && kind == AB_EXPR) {
        need(r, mask == 0 && len >= 1 && len < AB_EQN_LEN && len <= r->len - r->pos && (!text || len < tcap));
        for (unsigned i = 0; i < len && !r->bad; i++) need(r, r->p[r->pos + i] >= 0x20);
        if (r->bad) return;
        if (text) {
            memcpy(text, r->p + r->pos, len);
            text[len] = '\0';
        }
        r->pos += len;
        v.kind = AB_EXPR;
        v.len = -1;                             /* (no slot: the text is the value) */
    } else if (!r->bad && kind == AB_NAME) {
        need(r, mask == 0 && len <= 26);
        if (r->bad) return;
        v.kind = AB_NAME;
        v.len = (int)len;
        if (text && tcap > 1) text[0] = len == 26 ? 'i' : (char)('A' + len), text[1] = '\0';
    } else {
        need(r, kind <= AB_VECTOR && mask <= 7 && (kind == AB_VECTOR ? len >= 1 && len <= 3 : len == 0));
        if (r->bad) return;
        v.kind = (ab_kind)kind;
        v.len = (int)len;
        if (mask & 1) rnum(r, &v.re);
        if (mask & 2) rnum(r, &v.im);
        if (mask & 4) rnum(r, &v.p3);
    }
    if (!r->bad && out) *out = v;
}

bool ab_val_decode(const uint8_t *p, size_t n, ab_val *out, char *text, size_t tcap)
{
    rd r;
    memset(&r, 0, sizeof r);
    r.p = p;
    r.len = n;
    r.version = AB_STATE_VERSION;
    rval_text(&r, out, text, tcap);
    return !r.bad && r.pos == n;
}

/* version 23 (unit 089): the newest row the page shows, and the rows X, Y, Z, T, LASTx, ANS and the 27 letters hold */
static void sec_rowref(rd *r)
{
    ab_calc *c = r->c;
    uint32_t top = r32(r);
    for (int i = 0; i < 33 && !r->bad; i++) {
        uint32_t s = r32(r);
        if (!fix(r, s <= AB_ROW_SERIAL_LAST, AB_DROP_MODE)) s = 0;   /* (unit 112: a value's row, a position: none) */
        if (c && !r->bad) {
            ab_val *v = i < 6 ? (ab_val *[]){&c->x, &c->y, &c->z, &c->t, &c->lastx, &c->ans}[i] : &c->var[i - 6];
            v->row = s;
        }
    }
    if (!fix(r, top <= AB_ROW_SERIAL_LAST, AB_DROP_MODE)) return;  /* (unit 112: the page's newest, MEMORY CLEAR's) */
    if (c && !r->bad) c->row_top = top;
}

/* version 23 (unit 089): the page, the device's save: the next serial, the rows dropped, then each record, oldest first
   (rows.h's layout, serials rising, links to older rows); replaces the page in RAM */
static void sec_rows(rd *r, size_t end)
{
    ab_calc *c = r->c;
    uint32_t next = r32(r), dropped = r32(r), n = r32(r), last = 0, total = 0, lastat = 0;
    need(r, next <= AB_ROW_SERIAL_LAST + 1);
    for (uint32_t i = 0; i < n && !r->bad; i++) {
        ab_row row;
        size_t room = end > r->pos ? end - r->pos : 0;
        bool ok = ab_rows_parse(r->p + r->pos, room, &row);
        need(r, ok && row.serial > last && row.serial < next);        /* (rising, and below the next to be given) */
        if (r->bad) return;
        size_t len = (size_t)(r->p[r->pos] | r->p[r->pos + 1] << 8);
        {
            rd v;
            memset(&v, 0, sizeof v);
            v.p = row.val;
            v.len = row.vlen;
            v.version = AB_STATE_VERSION;
            rval_text(&v, NULL, NULL, 0);
            need(r, !v.bad && v.pos == row.vlen);
        }
        need(r, total + len <= AB_ROWS_RAM);
        if (r->bad) return;
        if (c) memcpy(c->rows + total, r->p + r->pos, len);
        lastat = total;
        total += (uint32_t)len;
        last = row.serial;
        r->pos += len;
    }
    if (c && !r->bad) {
        c->rows_len = total;
        c->rows_last = lastat;
        c->rows_next = next;
        c->rows_dropped = dropped;
    }
}

/* Text of at most max - 1 bytes: no NUL; no control byte but a built-in's leading \x01 when
   allow1. */
static void rtext(rd *r, char *out, size_t max, bool allow1)
{
    unsigned n = r16(r);
    char t[AB_EQN_LEN];
    need(r, n < max && n < sizeof t);
    for (unsigned i = 0; i < n && !r->bad; i++) {
        unsigned b = r8(r);
        need(r, b >= 0x20 || (b == 0x01 && i == 0 && allow1));
        t[i] = (char)b;
    }
    if (r->bad) return;
    t[n] = '\0';
    if (out) memcpy(out, t, n + 1);
}

static void rentry(rd *r, ab_entry *out)
{
    ab_entry e;
    memset(&e, 0, sizeof e);
    e.active = r8(r) != 0;
    r->entry_seen = e.active;
    e.len = (int)r8(r);
    need(r, e.len < AB_ENTRY_TEXT);
    for (int i = 0; i < e.len && !r->bad; i++) {
        unsigned b = r8(r);
        need(r, (b >= '0' && b <= '9') || b == '.' || b == 'E' || (b >= 'a' && b <= 'f'));   /* hex digits lower case */
        e.text[i] = (char)b;
    }
    e.mant_neg = r8(r) != 0;
    e.exp_neg = r8(r) != 0;
    if (r->version >= 2) {
        e.back = (int)r8(r);
        need(r, e.back <= e.len);
    }
    if (!r->bad && out) *out = e;
}

static bool flag_byte(unsigned v) { return v <= 1; }

/* A variable or register as a stop / solve id (see ab_calc.stop_var). */
static bool id_ok(int id, bool allow_none)
{
    return (id >= 0 && id <= 26) || (id <= -27 && id >= -32) || (id >= 1000 && id <= 1000 + AB_IND_MAX) ||
           (allow_none && (id == -1 || id == -2));
}

/* An operation program entry records as a line, and its argument (see program_key). */
bool ab_line_ok(ab_op op, int32_t arg)
{
    switch (op) {
    case AB_PRGM: case AB_KVEC: case AB_KCOMMA: case AB_GTOPOS: case AB_SST: case AB_BST: case AB_KBKSP:
    case AB_CLPGM: case AB_FDISP: case AB_CANCEL: case AB_EQN: case AB_SUF: case AB_KI: case AB_KTHETA:
    case AB_KPOINT: case AB_KE: case AB_KA: case AB_KB: case AB_KC: case AB_KD: case AB_KE_HEX: case AB_KF:
    case AB_LIT: case AB_EQLINE: case AB_CLALL:
    case AB_ENTRYM: case AB_ANS: case AB_HUP: case AB_HDOWN: case AB_SHOW:     /* never lines (029, 030) */
    case AB_TABLE: case AB_TVAR: case AB_TSTART: case AB_TSTEP: case AB_TUP: case AB_TDOWN:      /* (032) */
    case AB_GRAPH: case AB_XMIN: case AB_XMAX: case AB_YMIN: case AB_YMAX: case AB_GAUTO: case AB_GLEFT:
    case AB_GRIGHT:                                                                            /* (033) */
    case AB_GZOOM: case AB_GMOVE: case AB_GTRACE: case AB_GMARK: case AB_GFACT: case AB_GFCN:          /* (040) */
    case AB_CASD: case AB_CASSIMP: case AB_CASEXP: case AB_CASCOL: case AB_CASSUB:                    /* (CAS 004) */
    case AB_CASSOLVE: case AB_CASINT: case AB_CASFACT: case AB_CASDEF:                                /* (048, 056) */
    case AB_CASQUOT: case AB_CASGCD: case AB_CASCANCL:                                                /* (057) */
    case AB_CASSUM: case AB_KINF:                                                                     /* (070) */
    case AB_CASCPLX:                                                                                  /* (076) */
    case AB_EQDROP: case AB_EQSTORE:                                                                  /* (082) */
    case AB_SEL: case AB_COPY: case AB_ROWSTO: case AB_ROWSHOW: case AB_ROWFRAC: case AB_ROWINFO: case AB_ROWEDIT:   /* (093) */
    case AB_CASEVAL:                                                                                                    /* (094) */
    case AB_CASSTEPS:                                                                                                   /* (095) */
    case AB_MATNEW: case AB_MATEDIT: case AB_MATDET: case AB_MATTRN: case AB_MATINV: case AB_MATRANK:   /* (T371) */
    case AB_MATRREF: case AB_MATLSOLVE: case AB_MATDOT: case AB_MATCROSS: case AB_MATNORM: case AB_MATPROJ:
    case AB_MATEIGEN: case AB_MATEIGVC: case AB_MATMOVE: case AB_MATDONE: case AB_MATSIZE:
    case AB_ENGL: case AB_ENGR:                                                                       /* (041 C) */
    case AB_FRACFMT: case AB_CLEQN:     /* nonprogrammable since 019 and 021 (load_fuzz's line sweep) */
        return false;
    case AB_CLVARX:
        return arg >= 0 && arg <= AB_IND_MAX;
    case AB_LBL: case AB_FN:
        return (arg >= 0 && arg < 26) || (op == AB_FN && (arg == AB_TGT_IND_I || arg == AB_TGT_IND_J));
    case AB_XEQ: case AB_GTO:
        return arg == AB_TGT_IND_I || arg == AB_TGT_IND_J || arg == 26 * 1000 ||   /* 26000: target deleted */
               (arg >= 0 && arg / 1000 < 26 && arg % 1000 >= 1 && arg % 1000 <= AB_LABEL_LINES);
    case AB_STO: case AB_RCL: case AB_STOADD: case AB_STOSUB: case AB_STOMUL: case AB_STODIV:
    case AB_RCLADD: case AB_RCLSUB: case AB_RCLMUL: case AB_RCLDIV: case AB_XVAR: case AB_VIEW:
    case AB_INPUT: case AB_ISG: case AB_DSE: case AB_SOLVE: case AB_INTEG:
        return arg >= 0 && arg <= AB_VAR_SI;   /* A..Z, (I), (J), i (unit 025) */
    case AB_SF: case AB_CF: case AB_FS: case AB_TEST:
        return arg >= 0 && arg <= 11;
    case AB_SETFIX: case AB_SETSCI: case AB_SETENG:
        return arg >= 0 && arg <= AB_FMT_N_MAX;
    case AB_CONST:
        return arg >= 0 && arg < ab_const_count();
    case AB_KREG:
        return arg >= 0 && arg < 4;
    case AB_CMPLX:                      /* unit 039 */
        return arg >= 0 && arg < AB_CXP_N;
    default:
        return op <= AB_K9 ? false : arg == 0;
    }
}

static int kind_of(unsigned k);

static void sec_modes(rd *r)
{
    unsigned angle = r8(r), mode = r8(r), n = r8(r), base = r8(r), fdisp = r8(r), fc = r16(r),
             f8 = r8(r), f9 = r8(r), cpolar = r8(r), flags = r16(r);
    uint64_t rng = r64(r);
    unsigned yes = r8(r);
    int fn = ri8(r);
    unsigned lift = r8(r), m35 = 0, msg = 0, ecode = 0xFFFF, eactive = 0, estatus = 0;
    int32_t earg = 0;
    ab_val ex;
    memset(&ex, 0, sizeof ex);
    ex.re = ex.im = ex.p3 = abn_zero();
    if (r->version >= 2) {
        m35 = r8(r);
        msg = r8(r);
        if (!fix(r, flag_byte(m35), AB_DROP_MODE)) m35 = 0;
        if (!fix(r, flag_byte(msg), AB_DROP_MODE)) msg = 0;
    }
    if (r->version >= 3) {
        ecode = r16(r);
        earg = ri32(r);
        eactive = r8(r);
        estatus = r8(r);
        rval(r, &ex, true);
        if (!fix(r, (ecode == 0xFFFF || (ecode < (unsigned)V1_N && (ecode < (unsigned)V1_N_096 || r->version >= 26))) &&
                        eactive <= 2 && status_in_image(estatus, r->version), AB_DROP_MODE)) {   /* unit 026 added two;
                                                   CAS 004 four; 047 one; 048 four. Unit 112: one that can't be, the
                                                   message dropped whole */
            msg = 0, ecode = 0xFFFF, earg = 0, eactive = 0, estatus = 0;
            memset(&ex, 0, sizeof ex);
            ex.re = ex.im = ex.p3 = abn_zero();
        }
    } else {
        msg = 0;                                /* an older image: no message to say */
    }
    unsigned viewing = 0;
    int32_t view_id = 0;
    if (r->version >= 4) {
        viewing = r8(r);
        view_id = ri32(r);
        if (!fix(r, flag_byte(viewing) &&
                        (viewing ? id_ok(view_id, false) || view_id == AB_VIEW_INTEG || view_id == AB_VIEW_TEST ||
                                       view_id == AB_VIEW_LIN2 || view_id == AB_VIEW_LIN2 - 1 ||
                                       (view_id <= AB_VIEW_LIN3 && view_id >= AB_VIEW_LIN3 - 2)
                                 : view_id == 0), AB_DROP_MODE))   /* (unit 035's views) */
            viewing = 0, view_id = 0;
    }
    /* unit 112: each setting that can't be, its default (as MEMORY CLEAR leaves it) */
    if (!fix(r, angle <= AB_ANGLE_GRAD, AB_DROP_MODE)) angle = AB_ANGLE_DEG;
    if (!fix(r, mode <= AB_ALL && n <= AB_FMT_N_MAX && (mode != AB_ALL || n == 0), AB_DROP_MODE)) mode = AB_FIX, n = 4;
    if (!fix(r, base == 2 || base == 8 || base == 10 || base == 16, AB_DROP_MODE)) base = 10;
    if (!fix(r, flag_byte(fdisp), AB_DROP_MODE)) fdisp = 0;
    if (!fix(r, fc >= 2 && fc <= 4095, AB_DROP_MODE)) fc = 4095;
    if (!fix(r, flag_byte(f8), AB_DROP_MODE)) f8 = 0;
    if (!fix(r, flag_byte(f9), AB_DROP_MODE)) f9 = 0;
    if (!fix(r, flag_byte(cpolar), AB_DROP_MODE)) cpolar = 0;
    if (!fix(r, (flags & ~0x0C7Fu) == 0, AB_DROP_MODE)) flags &= 0x0C7Fu;
    if (!fix(r, flag_byte(yes), AB_DROP_MODE)) yes = 0;
    if (!fix(r, fn >= -1 && fn < 26, AB_DROP_MODE)) fn = -1;
    if (!fix(r, flag_byte(lift), AB_DROP_MODE)) lift = 1;
    r->base = base;
    r->m35 = m35;
    if (r->bad || !r->c) return;
    r->c->angle = (ab_angle)angle;
    r->c->disp_mode = (ab_mode)mode;
    r->c->disp_n = (int)n;
    r->c->base = (int)base;
    r->c->fdisp = fdisp;
    r->c->frac_c = fc;
    r->c->flag8 = f8;
    r->c->flag9 = f9;
    r->c->cpolar = cpolar;
    r->c->flags = (uint16_t)flags;
    r->c->rng = rng;
    r->c->yes = yes;
    r->c->fn = fn;
    r->c->lift = lift;
    r->c->m35 = m35;
    r->c->msg = msg;
    r->c->err_op = ecode == 0xFFFF ? -1 : (int)V1_OPS[ecode];
    r->c->err_arg = earg;
    r->c->err_active = kind_of(eactive);
    r->c->err_status = (abn_status)estatus;
    r->c->err_x = ex;
    r->c->viewing = viewing;
    r->c->view_id = view_id;
}

static void sec_stack(rd *r)
{
    ab_calc *c = r->c;
    ab_val x;
    memset(&x, 0, sizeof x);
    rval(r, &x, true);
    if (c) c->x = x;
    r->xreal = x.kind == AB_REAL;
    rval(r, c ? &c->y : NULL, true);
    rval(r, c ? &c->z : NULL, true);
    rval(r, c ? &c->t : NULL, true);
    rval(r, c ? &c->lastx : NULL, true);
}

/* version 5 (unit 025): i, each label's mode (0, 33 or 35), the message's mode */
static void sec_mode25(rd *r)
{
    ab_val iv;
    uint8_t lm[26];
    rval(r, &iv, true);
    for (int l = 0; l < 26; l++) {
        lm[l] = (uint8_t)r8(r);
        if (!fix(r, lm[l] == 0 || lm[l] == AB_MODEL_STU || lm[l] == 33 || lm[l] == 35, AB_DROP_MODE))
            lm[l] = 35;                         /* (unit 112: as before 025, the 35s's) */
    }
    unsigned em = r8(r);
    if (!fix(r, flag_byte(em), AB_DROP_MODE)) em = 0;
    if (r->bad || !r->c) return;
    r->mode25 = true;
    r->c->var[26] = iv;
    memcpy(r->c->lmode, lm, sizeof lm);
    r->c->err_m35 = em;
}

/* version 6 (unit 029): STU (a 35s), ALG (STU's only: the line typed, no program entry or Equation
   mode), the line showing its result, ANS */
static void sec_alg(rd *r)
{
    unsigned stu = r8(r), alg = r8(r), shown = r8(r);
    ab_val ans;
    rval(r, &ans, true);
    if (!fix(r, flag_byte(stu), AB_DROP_MODE)) stu = 0;
    if (!fix(r, flag_byte(alg), AB_DROP_MODE)) alg = 0;
    if (!fix(r, flag_byte(shown), AB_DROP_MODE)) shown = 0;
    if (!fix(r, !stu || r->m35, AB_DROP_MODE)) {   /* unit 112: STU is a 35s; the model put right, STU's data kept */
        r->m35 = 1;
        if (r->c) r->c->m35 = 1;
    }
    if (!fix(r, !alg || (stu && r->typing && !r->emode && !r->prgm && r->edit == -1), AB_DROP_MODE))
        alg = 0;                                /* unit 112 (abacus #24776, ruled): ALG off, the data kept (an older
                                                   build let ALG on at a prompt in Equation mode) */
    if (!fix(r, !shown || alg, AB_DROP_MODE)) shown = 0;
    r->stu = stu;
    if (r->bad || !r->c) return;
    r->c->stu = stu;
    r->c->alg = alg;
    r->c->alg_shown = shown;
    r->c->ans = ans;
}

static bool model_ok(unsigned m)
{
    return m == 33 || m == 35 || m == AB_MODEL_STU;
}

/* version 7 (unit 031): the model of each listed equation, then of each program equation line in order */
static void sec_eqmodel(rd *r)
{
    uint8_t lm[AB_EQN_MAX + 2], pm[AB_PEQN_MAX];
    /* unit 112: a stamp that can't be is 35 (an unstamped equation's); a count that isn't the list's or the program's
       leaves them all unstamped (35, as an image before 031) */
    unsigned n = r8(r);
    bool keep = fix(r, (int)n == r->eqn_count, AB_DROP_MODE);
    for (unsigned i = 0; i < n && !r->bad; i++) {
        unsigned m = r8(r);
        if (keep) lm[i] = fix(r, model_ok(m), AB_DROP_MODE) ? (uint8_t)m : 35;
    }
    unsigned k = r8(r);
    bool keepk = fix(r, (int)k == r->peq_count, AB_DROP_MODE);
    for (unsigned i = 0; i < k && !r->bad; i++) {
        unsigned m = r8(r);
        if (keepk) pm[i] = fix(r, model_ok(m), AB_DROP_MODE) ? (uint8_t)m : 35;
    }
    if (r->bad || !r->c) return;
    if (keep) memcpy(r->c->eqn_model, lm, n);
    if (keepk) memcpy(r->c->peqn_model, pm, k);    /* the loaded lines take pool slots 0.. in order (sec_prog) */
}

/* version 17 (unit 057): each equation's label (AB_NOTE_*), as many as the list has; a built-in has none */
static void sec_eqnote(rd *r)
{
    uint8_t note[AB_EQN_MAX + 2];
    unsigned n = r8(r);
    bool keep = fix(r, (int)n == r->eqn_count, AB_DROP_MODE);    /* (unit 112: else no labels, as before 057) */
    for (unsigned i = 0; i < n && !r->bad; i++) {
        unsigned b = r8(r);
        if (keep)                               /* (WHERE, a sum's condition, from version 19: unit 070) */
            note[i] = fix(r, b <= (r->version >= 19 ? AB_NOTE_LAST : AB_NOTE_NOTAT) && (!b || !r->builtin[i]), AB_DROP_MODE)
                          ? (uint8_t)b : 0;
    }
    if (r->bad || !r->c || !keep) return;
    memcpy(r->c->eqn_note, note, n);
}

/* version 8 (unit 032): TABLE's variable (-1 the first), the open table's variable, START set, the start
   and step, open, its equation (a listed one, not a built-in), the selected row */
static void sec_table(rd *r)
{
    int var = ri8(r), v = ri8(r);
    unsigned set = r8(r), on;
    abn start, step;
    rnum(r, &start);
    rnum(r, &step);
    on = r8(r);
    int eq = ri8(r);
    int32_t k = ri32(r);
    if (!fix(r, var >= -1 && var < 26 && v >= -1 && v < 26 && flag_byte(set) && flag_byte(on) && eq >= -1, AB_DROP_MODE))
        var = v = eq = -1, set = 0, on = 0, k = 0;      /* (unit 112: TABLE's settings back to MEMORY CLEAR's) */
    if (on && !fix(r, v >= 0 && eq >= 0 && eq < r->eqn_count && !r->builtin[eq] && r->stu && !r->prgm && !r->typing_num &&
                          k >= INT32_MIN + 3, AB_DROP_MODE))     /* an open table: in STU, not in program entry, no
                                                   number being typed (drawing a row must change nothing), its row with
                                                   room for the three above it (review F4). Unit 112: else closed */
        on = 0, v = eq = -1, k = 0;
    r->table_on = on && !r->bad;
    if (r->bad || !r->c) return;
    r->c->tbl_var = var;
    r->c->tbl_v = v;
    r->c->tbl_start_set = set;
    r->c->tbl_start = start;
    r->c->tbl_step = step;
    r->c->tbl_on = on;
    r->c->tbl_eq = eq;
    r->c->tbl_k = k;
}

/* version 9 (unit 033): the window, the fit on, the open graph (its equation a listed one, its variable,
   the trace column), as an open table is checked */
static void sec_graph(rd *r)
{
    abn x0, x1, y0, y1;
    rnum(r, &x0);
    rnum(r, &x1);
    rnum(r, &y0);
    rnum(r, &y1);
    unsigned au = r8(r), on = r8(r);
    int eq = ri8(r), v = ri8(r), cur = (int)r16(r);
    if (!fix(r, flag_byte(au) && flag_byte(on) && eq >= -1 && v >= -1 && v < 26 && cur < AB_GRAPH_W, AB_DROP_MODE))
        au = 1, on = 0, eq = v = -1, cur = AB_GRAPH_W / 2;    /* (unit 112: MEMORY CLEAR's; the window kept) */
    if (on && !fix(r, v >= 0 && eq >= 0 && eq < r->eqn_count && !r->builtin[eq] && r->stu && !r->prgm && !r->typing_num &&
                          !r->table_on, AB_DROP_MODE))
        on = 0, eq = v = -1;                    /* (unit 112: an open graph that can't be, closed) */
    if (r->bad || !r->c) return;
    r->c->gr_xmin = x0, r->c->gr_xmax = x1, r->c->gr_ymin = y0, r->c->gr_ymax = y1;
    r->c->gr_auto = au;
    r->c->gr_on = on;
    r->c->gr_eq = eq;
    r->c->gr_v = v;
    r->c->gr_cur = cur;
}

/* version 12 (CAS 004): SUBST's replacement being typed (its variable + 1, 0 none: only while typing), and the name
   a refusal's message shows */
static void sec_cas(rd *r)
{
    unsigned sub = r8(r);
    char bad[16];
    rtext(r, bad, sizeof bad, false);
    /* pending only while a new text is typed in Equation mode (no edit, no program entry; so never in ALG, which
       has Equation mode off): fresh eyes F4 */
    if (!fix(r, sub <= 26 && (!sub || (r->typing && r->emode && !r->prgm && r->edit == -1)), AB_DROP_MODE))
        sub = 0;                                /* (unit 112: SUBST's step dropped, the typed text kept) */
    if (r->bad || !r->c) return;
    r->c->cas_sub = (uint8_t)sub;
    memcpy(r->c->cas_bad, bad, sizeof bad);
}

/* version 13 (unit 041 C, B4): ENG→ / ←ENG's view: showing, its exponent (a multiple of three) and the place of its
   last digit; only at the keyboard, in decimal, on a real X (no program entry, no number keyed: the key completes it),
   and within the key's bounds (fresh eyes: a HEX view, an exponent past them) */
static void sec_eng(rd *r)
{
    unsigned on = r8(r);
    int e = (int16_t)r16(r), low = (int16_t)r16(r);
    if (!fix(r, on <= 1 && (!on || (e % 3 == 0 && e >= -AB_ENG_LIMIT && e <= AB_ENG_LIMIT && low >= -AB_ENG_LIMIT &&
                                    low <= AB_ENG_LIMIT && !r->prgm && !r->typing_num && r->base == 10 && r->xreal)) &&
                    (on || (e == 0 && low == 0)), AB_DROP_MODE))
        on = 0, e = 0, low = 0;                 /* (unit 112: the view gone, X as it is) */
    if (r->bad || !r->c) return;
    r->c->eng_on = on;
    r->c->eng_e = (int16_t)e;
    r->c->eng_low = (int16_t)low;
}

static void sec_zoom(rd *r)
{
    abn hf, vf, l0, l1, l2, l3, res, rb, one = abn_from_int(1), hundred = abn_from_int(100);
    int row = (int)r16(r);
    unsigned tr = r8(r), mk = r8(r);
    int mcol = (int)r16(r), mrow = (int)r16(r);
    rnum(r, &hf);
    rnum(r, &vf);
    unsigned hl = r8(r), la = r8(r);
    rnum(r, &l0);
    rnum(r, &l1);
    rnum(r, &l2);
    rnum(r, &l3);
    unsigned rk = r8(r);
    rnum(r, &res);
    rnum(r, &rb);
    if (r->bad) return;
    /* the factors as ZFACT sets them: integers 1 to 100. Unit 112: the plot screen's state that can't be, all of it
       MEMORY CLEAR's (the window, T_GRAPH's, kept) */
    if (!fix(r, row < AB_GRAPH_H && flag_byte(tr) && flag_byte(mk) && mcol < AB_GRAPH_W && mrow < AB_GRAPH_H &&
                    flag_byte(hl) && flag_byte(la) && rk <= AB_F_N && abn_is_integer(&hf) && abn_is_integer(&vf) &&
                    abn_cmp(&hf, &one) >= 0 && abn_cmp(&vf, &one) >= 0 && abn_cmp(&hf, &hundred) <= 0 &&
                    abn_cmp(&vf, &hundred) <= 0, AB_DROP_MODE) || !r->c)
        return;
    r->c->gr_row = row, r->c->gr_trace = tr, r->c->gr_mark = mk, r->c->gr_mcol = mcol, r->c->gr_mrow = mrow;
    r->c->gr_hf = hf, r->c->gr_vf = vf, r->c->gr_has_last = hl, r->c->gr_last_auto = la;
    r->c->gr_lxmin = l0, r->c->gr_lxmax = l1, r->c->gr_lymin = l2, r->c->gr_lymax = l3;
    r->c->gr_res_kind = (int)rk, r->c->gr_res = res, r->c->gr_res_b = rb;
}

static void sec_vars(rd *r)
{
    unsigned n = r8(r);
    int last = -1;
    need(r, n <= 26);
    for (unsigned k = 0; k < n && !r->bad; k++) {
        int i = (int)r8(r);
        need(r, i > last && i < 26);
        last = i;
        if (!r->bad) rval(r, r->c ? &r->c->var[i] : NULL, true);
    }
}

static void sec_stat(rd *r)
{
    unsigned mask = r8(r);
    need(r, mask < (1u << AB_STAT_REGS));
    for (int i = 0; i < AB_STAT_REGS && !r->bad; i++)
        if (mask >> i & 1) rnum(r, r->c ? &r->c->stat[i] : NULL);
}

static void sec_ind(rd *r)
{
    int top = ri16(r);
    abn v = abn_zero();
    need(r, top >= -1 && top <= AB_IND_MAX);
    for (int i = 0; i <= top && !r->bad; i++) rnum(r, r->c ? &r->c->ind[i] : &v);
    if (r->bad) return;
    if (!fix(r, top < 0 || !abn_is_zero(r->c ? &r->c->ind[top] : &v), AB_DROP_MODE) && r->c)   /* the last one defined */
        while (top >= 0 && abn_is_zero(&r->c->ind[top])) top--;     /* (unit 112: a position, the extent: drawn in) */
    if (!r->bad && r->c) r->c->ind_top = top;
}

static void sec_prog(rd *r)
{
    int n = (int)r16(r), lits = 0, eqs = 0, owner = -1, run = 0;
    bool seen[26] = {false};
    need(r, n <= AB_PROG_LINES);
    for (int i = 0; i < n && !r->bad; i++) {
        unsigned code = r16(r);
        ab_op op;
        need(r, code < (unsigned)V1_N && (code < (unsigned)V1_N_096 || r->version >= 26));   /* (097's codes: 26) */
        if (r->bad) return;
        op = V1_OPS[code];
        if (op == AB_LIT) {
            need(r, lits < AB_PROG_LITS);
            if (r->bad) return;
            rval(r, r->c ? &r->c->lit[lits] : NULL, false);
            if (r->c) {
                r->c->prog[i].op = AB_LIT;
                r->c->prog[i].arg = lits;
                r->c->lit_used[lits] = true;
            }
            lits++;
        } else if (op == AB_EQLINE) {
            need(r, eqs < AB_PEQN_MAX);
            if (r->bad) return;
            rtext(r, r->c ? r->c->peqn[eqs] : NULL, AB_EQN_LEN, false);
            if (r->c) {
                r->c->prog[i].op = AB_EQLINE;
                r->c->prog[i].arg = eqs;
                r->c->peqn_used[eqs] = true;
            }
            eqs++;
        } else {
            int32_t arg = ri32(r);
            need(r, ab_line_ok(op, arg));
            if (op == AB_LBL && !r->bad) {
                need(r, !seen[arg]);                /* one line per label (UG p.13-4) */
                seen[arg] = true;
                owner = arg;
                run = 0;
            }
            if (r->c) {
                r->c->prog[i].op = (uint16_t)op;
                r->c->prog[i].arg = arg;
            }
        }
        run++;
        need(r, run <= AB_LABEL_LINES || owner < 0);
        need(r, run <= AB_LABEL_LINES + 1);
    }
    if (r->bad) return;
    r->prog_len = n;
    r->peq_count = eqs;
    if (r->c) r->c->prog_len = n;
}

static void sec_eqns(rd *r)
{
    int n = (int)r8(r), cur = ri8(r), b2 = -1, b3 = -1;
    char t[AB_EQN_LEN];
    need(r, n >= 2 && n <= AB_EQN_MAX + 2 && cur >= -1);
    if (cur >= n) {                             /* unit 112: a position, the list's: its top, any prompt stopped */
        cur = -1;
        r->drop |= AB_DROP_PROMPT;
    }
    for (int i = 0; i < n && !r->bad; i++) {
        rtext(r, t, AB_EQN_LEN, true);
        if (r->bad) return;
        if (t[0] == '\x01') {
            if (strcmp(t, BUILTIN2) == 0 && b2 < 0) b2 = i;
            else if (strcmp(t, BUILTIN3) == 0 && b3 < 0) b3 = i;
            else need(r, false);
        } else {
            need(r, t[0] != '\0');
        }
        r->builtin[i] = t[0] == '\x01';
        if (r->c) strcpy(r->c->eqn[i], t);
    }
    need(r, b2 >= 0 && b3 == b2 + 1);           /* both built-ins, side by side (UG p.6-8) */
    if (r->bad) return;
    r->eqn_count = n;
    r->eqn_cur = cur;
    if (r->c) {
        r->c->eqn_count = n;
        r->c->eqn_cur = cur;
    }
}

static void sec_entry(rd *r)
{
    ab_calc *c = r->c;
    unsigned cpart, vlen, prgm;
    rentry(r, c ? &c->entry : NULL);
    r->typing_num = r->entry_seen;
    rentry(r, c ? &c->entry1 : NULL);
    cpart = r8(r);
    rentry(r, c ? &c->ventry[0] : NULL);
    rentry(r, c ? &c->ventry[1] : NULL);
    vlen = r8(r);
    prgm = r8(r);
    rval(r, c ? &c->plit : NULL, false);
    if (!fix(r, cpart <= 2, AB_DROP_MODE)) cpart = 0;  /* (unit 112: positions in what is typed, and program entry) */
    if (!fix(r, vlen <= 3, AB_DROP_MODE)) vlen = 0;
    if (!fix(r, flag_byte(prgm), AB_DROP_MODE)) prgm = 0;
    r->prgm = prgm;
    r->typing_num = r->typing_num || cpart || vlen;
    if (r->bad || !c) return;
    c->cpart = (int)cpart;
    c->vlen = (int)vlen;
    c->prgm = prgm;
}

static void sec_editor(rd *r)
{
    unsigned mode = r8(r), typing = r8(r);
    int edit = ri8(r), ecur, errpos, pending, nvars, next;
    char t[AB_EQN_LEN];
    int vars[27];
    rtext(r, t, AB_EQN_LEN, false);
    ecur = (int)r16(r);
    errpos = (int)r16(r);
    pending = (int)r8(r);
    nvars = (int)r8(r);
    bool letters = true;                        /* (unit 112: a prompt's letters that can't be drop the prompt) */
    for (int i = 0; i < nvars && !r->bad; i++) {
        int b = (int)r8(r);
        if (i < 27) vars[i] = b;
        if (b >= 27) letters = false;           /* 26: i (unit 025) */
    }
    if (nvars > 27) letters = false;
    next = (int)r8(r);
    /* Unit 112 (T393, abacus #24765, #24776): a mode or a position that can't be is dropped, the data (the text) kept:
       Equation mode's and typing's flags, a prompt's kind or letters, and a place in something else: the entry being edited
       (its text then a new entry), the cursor (to the text's end), the error's mark, a prompt's place in its letters,
       and a prompt with no equation shown (111 refused it, and the keys made it: EQN in 33s mode at a built-in's) */
    if (r->bad) return;
    if (!fix(r, flag_byte(mode), AB_DROP_MODE)) mode = 0;
    if (!fix(r, flag_byte(typing), AB_DROP_MODE)) typing = 0;
    if (!fix(r, edit >= -1, AB_DROP_EDIT)) edit = -1;
    if (!fix(r, letters && pending <= 6, AB_DROP_PROMPT)) pending = nvars = next = 0;
    if (edit >= r->eqn_count || (edit >= 0 && typing && r->builtin[edit])) {
        edit = -1;
        r->drop |= AB_DROP_EDIT;
    }
    if (errpos > AB_EQN_LEN) {
        errpos = 0;
        r->drop |= AB_DROP_EDIT;
    }
    if (ecur > (int)strlen(t) || ((unsigned char)t[ecur] & 0xC0) == 0x80) {
        ecur = (int)strlen(t);
        r->drop |= AB_DROP_EDIT;
    }
    if (next > nvars || (pending && r->eqn_cur < 0)) {
        pending = nvars = next = 0;
        r->drop |= AB_DROP_PROMPT;
    }
    r->emode = mode;
    r->typing = typing;
    r->edit = edit;
    if (r->bad || !r->c) return;
    r->c->eqn_mode = mode;
    r->c->eqn_typing = typing;
    r->c->eqn_edit = edit;
    strcpy(r->c->ebuf, t);
    r->c->ecur = ecur;
    r->c->eqn_errpos = errpos;
    r->c->eqn_pending = pending;
    r->c->eqn_nvars = nvars;
    for (int i = 0; i < nvars; i++) r->c->eqn_vars[i] = vars[i];
    r->c->eqn_next = next;
}

static void sec_run(rd *r)
{
    int pc = ri16(r), rdepth = (int)r8(r), rs[AB_RTN_DEPTH], rbase, stop, stop_var, stop_line, peq_line;
    uint32_t evals, run_lines;
    unsigned peq_ready;
    for (int i = 0; i < rdepth && !r->bad; i++) {
        int a = ri16(r);
        if (i < AB_RTN_DEPTH) rs[i] = a;
        if (a < -1 || a > r->prog_len) r->drop |= AB_DROP_RUN;     /* (unit 112: a position) */
    }
    if (!fix(r, rdepth <= AB_RTN_DEPTH, AB_DROP_RUN)) rdepth = 0;
    rbase = (int)r8(r);
    stop = (int)r8(r);
    stop_var = ri32(r);
    stop_line = (int)r16(r);
    evals = r32(r);
    peq_line = ri16(r);
    peq_ready = r8(r);
    run_lines = r32(r);
    /* Unit 112 (T393, abacus #24765, #24776): all of it the run's, none of it the user's data: what can't be (a depth
       past the stack's, a stop's kind or letter, the counts) and a line in the program left stale are dropped. A line: the pointer, a return address, the line an error or message stopped at (0.108
       and 0.110 left it past the end once the program was cleared or shortened, and every image after was refused:
       Rev A cleared memory), an equation line's prompts. The run stops (ab_run_drop, after the sections). */
    /* (#24799: INPUT and VIEW always name a variable; only a message or a PSE may show none) */
    if (!fix(r, rbase <= rdepth && stop <= AB_STOP_SLICE && id_ok(stop_var, true) &&
                    ((stop != AB_STOP_INPUT && stop != AB_STOP_VIEW) || id_ok(stop_var, false)) && evals <= 100000000u &&
                    peq_line >= -1 && flag_byte(peq_ready) && run_lines <= 0x7FFFFFFFu, AB_DROP_RUN))
        rdepth = rbase = 0, stop = AB_STOP_NONE, stop_var = -1, evals = 0, peq_ready = 0, run_lines = 0;
    if (!(pc == AB_PC_TOP || (pc >= 0 && pc <= r->prog_len)) || stop_line < 0 ||
        stop_line >= (r->prog_len > 0 ? r->prog_len : 1) || peq_line >= r->prog_len) {
        r->drop |= AB_DROP_RUN;
    }
    if (r->bad || !r->c) return;                /* (the values are put back by ab_run_drop when the run is dropped) */
    r->c->pc = pc;
    r->c->rdepth = rdepth;
    for (int i = 0; i < rdepth; i++) r->c->rstack[i] = rs[i];
    r->c->rbase = rbase;
    r->c->stop = (ab_stop)stop;
    r->c->stop_var = stop_var;
    r->c->stop_line = stop_line;
    r->c->evals = (long)evals;
    r->c->peq_line = peq_line;
    r->c->peq_ready = peq_ready;
    r->c->run_lines = (long)run_lines;
}

static int kind_of(unsigned k) { return k == 1 ? AB_SOLVE : k == 2 ? AB_INTEG : 0; }

static void sec_solve(rd *r)
{
    ab_calc *c = r->c;
    unsigned active = r8(r), phase, cached, cst, skind, slift, srbase, srdepth, sfrom;
    int32_t svar_ = ri32(r), svar, scode;
    int fn_eqn, spc;
    phase = r8(r);
    fn_eqn = ri8(r);
    cached = r8(r);
    rnum(r, c ? &c->ev_cx : NULL);
    rnum(r, c ? &c->ev_cf : NULL);
    cst = r8(r);
    rval(r, c ? &c->ev_y : NULL, true);
    rval(r, c ? &c->ev_z : NULL, true);
    rval(r, c ? &c->ev_t : NULL, true);
    skind = r8(r);
    svar = ri32(r);
    scode = ri32(r);
    rval(r, c ? &c->susp.x : NULL, true);
    rval(r, c ? &c->susp.y : NULL, true);
    rval(r, c ? &c->susp.z : NULL, true);
    rval(r, c ? &c->susp.t : NULL, true);
    rval(r, c ? &c->susp.lastx : NULL, true);
    rval(r, c ? &c->susp.var0 : NULL, true);
    slift = r8(r);
    spc = ri16(r);
    srbase = r8(r);
    srdepth = r8(r);
    sfrom = r8(r);
    /* Unit 112 (T393, abacus #24765, #24776): the solver's, none of it the user's data: what can't be (kinds, flags,
       letters, a status, depths past the stack's) drops it all; a position left stale: the equation it evaluates (past the list, or a built-in) and the line its run stood at. The SOLVE or
       integral stops with the run (ab_run_drop) */
    if (r->bad) return;
    /* (#24799: the unknown is a letter, as SOLVE and integrate take only one; -1 only for the list's prompt) */
    if (!fix(r, active <= 2 && svar_ >= 0 && svar_ <= 26 && phase <= 2 && fn_eqn >= -1 && flag_byte(cached) &&
                    (cst == ABN_OK || cst == ABN_DIV_ZERO || cst == ABN_RANGE || cst == ABN_DOMAIN ||
                     cst == ABN_OVERFLOW || cst == ABN_UNDERFLOW) && skind <= 2 &&
                    svar >= -1 && svar <= 26 && scode >= -1 && scode <= AB_VAR_SI &&
                    flag_byte(slift) && srbase <= AB_RTN_DEPTH && srdepth < AB_RTN_DEPTH && flag_byte(sfrom), AB_DROP_SOLVE))
        active = phase = cached = skind = slift = srbase = srdepth = sfrom = 0, svar_ = 0, fn_eqn = -1,
        cst = ABN_OK, svar = 0, scode = 0, spc = AB_PC_TOP;
    if (fn_eqn >= r->eqn_count || (fn_eqn >= 0 && r->builtin[fn_eqn])) {
        fn_eqn = -1;
        r->drop |= AB_DROP_SOLVE;
    }
    if (!(spc == AB_PC_TOP || (spc >= 0 && spc <= r->prog_len))) {
        spc = AB_PC_TOP;
        srbase = srdepth = 0;
        sfrom = 0;
        r->drop |= AB_DROP_SOLVE;
    }
    if (!c) return;
    c->active = kind_of(active);
    c->solve_var = svar_;
    c->solve_phase = (int)phase;
    c->fn_eqn = fn_eqn;
    c->ev_cached = cached;
    c->ev_cst = (abn_status)cst;
    c->susp.kind = kind_of(skind);
    c->susp.var = svar;
    c->susp.code = scode;
    c->susp.lift = slift;
    c->susp.pc = spc;
    c->susp.rbase = (int)srbase;
    c->susp.rdepth = (int)srdepth;
    c->susp.from_prog = sfrom;
}

/* Header, length and checksum; then the sections in order, each at most once, each read to
   exactly its size. */
static bool parse(rd *r)
{
    unsigned last = 0;
    uint32_t total;
    if (r->len < 16 || memcmp(r->p, "ABSI", 4) != 0) return false;
    r->pos = 4;
    r->version = r16(r);
    if (r->version < 1 || r16(r) != 0) return false;
    r->dropped = r->version > AB_STATE_VERSION;     /* 4C: a newer version is read, what it adds dropped, and OLDER
                                                       FIRMWARE shows even when nothing was (its meaning may differ) */
    total = r32(r);
    if (total != r->len) return false;
    if (ab_crc32(r->p, r->len - 4) != (uint32_t)(r->p[r->len - 4] | r->p[r->len - 3] << 8 |
                                                  r->p[r->len - 2] << 16 | (uint32_t)r->p[r->len - 1] << 24))
        return false;
    r->len -= 4;                                /* the checksum is not a section */
    r->prog_len = 0;
    r->eqn_count = 2;
    r->eqn_cur = -1;                            /* (unit 111: as MEMORY CLEAR leaves it, when no list section came) */
    r->builtin[0] = r->builtin[1] = true;
    while (r->pos < r->len && !r->bad) {
        unsigned tag = r16(r);
        uint32_t size = r32(r);
        size_t end;
        if (r->bad || tag <= last || size > r->len - r->pos) return false;
        if (tag > T_CASCPLX && r->version < 21) return false;   /* (a section after this build's last: 082 skips it) */
        last = tag;
        end = r->pos + size;
        switch (tag) {
        case T_MODES: sec_modes(r); break;
        case T_STACK: sec_stack(r); break;
        case T_VARS: sec_vars(r); break;
        case T_STAT: sec_stat(r); break;
        case T_IND: sec_ind(r); break;
        case T_PROG: sec_prog(r); break;
        case T_EQNS: sec_eqns(r); break;
        case T_ENTRY: sec_entry(r); break;
        case T_EDITOR: sec_editor(r); break;
        case T_RUN: sec_run(r); break;
        case T_MODE25:
            if (r->version >= 5) sec_mode25(r);
            else r->pos = end;                  /* a version without it: skipped */
            break;
        case T_ALG:
            if (r->version >= 6) sec_alg(r);
            else r->pos = end;
            break;
        case T_EQMODEL:
            if (r->version >= 7) sec_eqmodel(r);
            else r->pos = end;
            break;
        case T_TABLE:
            if (r->version >= 8) sec_table(r);
            else r->pos = end;
            break;
        case T_GRAPH:
            if (r->version >= 9) sec_graph(r);
            else r->pos = end;
            break;
        case T_ZOOM:
            if (r->version >= 10) sec_zoom(r);
            else r->pos = end;
            break;
        case T_CAS:
            if (r->version >= 12) sec_cas(r);
            else r->pos = end;
            break;
        case T_ENG:
            if (r->version >= 13) sec_eng(r);
            else r->pos = end;
            break;
        case T_EQNOTE:
            if (r->version >= 17) sec_eqnote(r);
            else r->pos = end;                  /* an image before 057: no labels */
            break;
        case T_CASCPLX:                         /* unit 076; an image before 20 has none, so CPLX loads off */
            if (r->version >= 20) {
                unsigned on = r8(r);
                if (!fix(r, flag_byte(on), AB_DROP_MODE)) on = 0;    /* (unit 112) */
                if (!r->bad && r->c) r->c->cas_cplx = on;
            } else {
                r->pos = end;                   /* (as T_EQNOTE before 17: the tests relabel newer images) */
            }
            break;
        case T_SOLVE: sec_solve(r); break;
        case T_ROWREF:                          /* unit 089 */
            if (r->version >= 23) sec_rowref(r);
            else r->pos = end;
            break;
        case T_ROWS:
            if (r->version >= 23) sec_rows(r, end), r->had_rows = true;
            else r->pos = end;
            break;
        case T_BARE:                            /* unit 090 */
            if (r->version >= 24) {
                unsigned m = r8(r);
                if (!fix(r, m < 16, AB_DROP_MODE)) m = 0;           /* (unit 112: none bare) */
                if (r->c && !r->bad)
                    r->c->x.bare = m & 1, r->c->y.bare = m >> 1 & 1, r->c->z.bare = m >> 2 & 1, r->c->t.bare = m >> 3 & 1;
            } else {
                r->pos = end;
            }
            break;
        case T_ROUNDED:                         /* unit 096 */
            if (r->version >= 25) {
                unsigned m = r8(r);
                uint32_t vm = r32(r), n = r32(r);
                need(r, n <= (end - r->pos) / 4 && n * 4 == end - r->pos);     /* (its framing) */
                if (r->bad) break;
                if (!fix(r, m < 64 && vm < 1u << 27, AB_DROP_MODE))
                    m = 63, vm = (1u << 27) - 1;    /* (unit 112: marks that can't be: every value rounded, as an
                                                       image older than the mark) */
                r->had_rounded = true;
                if (r->c) {
                    ab_val *six[6] = {&r->c->x, &r->c->y, &r->c->z, &r->c->t, &r->c->lastx, &r->c->ans};
                    for (int i = 0; i < 6; i++) six[i]->rounded = m >> i & 1;
                    for (int i = 0; i < 27; i++) r->c->var[i].rounded = vm >> i & 1;
                }
                for (uint32_t i = 0; i < n && !r->bad; i++) {
                    uint32_t sr = r32(r);
                    if (r->c) fix(r, r->had_rows && ab_rows_mark(r->c, sr), AB_DROP_MODE);   /* (a row the page holds;
                                                       unit 112: one it doesn't, unmarked) */
                }
            } else {
                r->pos = end;
            }
            break;
        case T_STATRND:                         /* unit 111 */
            if (r->version >= 29) {
                unsigned m = r8(r);
                need(r, r->pos == end);
                if (r->bad) break;
                if (!fix(r, m < 64, AB_DROP_MODE)) m = 0x3F;      /* (unit 112: all rounded, as an older image) */
                r->had_statrnd = true;
                if (r->c) r->c->stat_rnd = (uint8_t)m;
            } else {
                r->pos = end;
            }
            break;
        default:
            r->pos = end;                       /* 082: a newer build's section (version 21 on), skipped by its size */
            r->dropped = true;                  /* (4C: OLDER FIRMWARE shows) */
            break;
        }
        if (r->pos != end) return false;
    }
    return !r->bad;
}

/* Unit 041 D: an older image's 33-stamped equation, restamped 35 on load? Below version 11 (041 A's (a)): when the 33s
   parse refuses it and the 35s parse takes it. At 11 and 12 (D): also only when the 33s parse takes it in the 33s's
   spelling (the comma a colon, nCr Cn,r, nPr Pn,r, HMS→ →HR, RAND RANDOM), so the spelling was the reason. */
/* Unit 099: whether program line i reads an index: a variable op on (I) or (J), XEQ, GTO or FN= of (I) or (J), or an
   equation line holding the (I) or (J) glyph (eqn.c's IND_I and IND_J) */
static bool indirect_line(const ab_calc *c, int i)
{
    int op = c->prog[i].op, arg = c->prog[i].arg;
    switch (op) {
    case AB_STO: case AB_RCL: case AB_STOADD: case AB_STOSUB: case AB_STOMUL: case AB_STODIV:
    case AB_RCLADD: case AB_RCLSUB: case AB_RCLMUL: case AB_RCLDIV: case AB_XVAR: case AB_VIEW:
    case AB_ISG: case AB_DSE: case AB_INPUT: case AB_SOLVE: case AB_INTEG:
        return arg == AB_VAR_IND_I || arg == AB_VAR_IND_J;
    case AB_XEQ: case AB_GTO: case AB_FN:
        return arg == AB_TGT_IND_I || arg == AB_TGT_IND_J;
    case AB_EQLINE:
        return arg >= 0 && arg < AB_PEQN_MAX &&
               (strstr(c->peqn[arg], "\xe2\x92\xa4") || strstr(c->peqn[arg], "\xe2\x92\xa5"));
    default:
        return false;
    }
}

static bool restamp33(ab_calc *c, const char *t, int version)
{
    ab_val v;
    int pos;
    if (eqn_eval(c, t, 33, false, true, &v, &pos) != ABN_SYNTAX || eqn_eval(c, t, 35, false, true, &v, &pos) != ABN_OK)
        return false;
    if (version < 11) return true;
    static const char *const FROM[] = {"nCr", "nPr", "HMS\xe2\x86\x92", "RAND", ","};
    static const char *const TO[] = {"Cn,r", "Pn,r", "\xe2\x86\x92HR", "RANDOM", ":"};
    char u[AB_EQN_LEN];
    size_t o = 0;
    while (*t) {
        size_t k = 0, n = 0;
        for (; k < sizeof FROM / sizeof FROM[0]; k++)
            if (!strncmp(t, FROM[k], n = strlen(FROM[k]))) break;
        const char *w = k < sizeof FROM / sizeof FROM[0] ? TO[k] : NULL;
        size_t m = w ? strlen(w) : 1;
        if (o + m >= sizeof u) return false;
        if (w) {
            memcpy(u + o, w, m);
            t += n;
        } else {
            u[o] = *t++;
        }
        o += m;
    }
    u[o] = '\0';
    return eqn_eval(c, u, 33, false, true, &v, &pos) == ABN_OK;
}

abn_status ab_state_load(ab_calc *c, const uint8_t *buf, size_t len)
{
    rd r;
    memset(&r, 0, sizeof r);
    r.p = buf;
    r.len = len;
    if (!buf || !parse(&r)) return ABN_BAD_IMAGE;
    /* every byte has passed: from MEMORY CLEAR, the image's state (an interrupt the device or a
       test has pending is the device's, as its budget and slice are: kept) */
    long intr_after = c->intr_after, budget = c->budget;
    /* the expression line's history (and the entry it shows) is RAM, not state (unit 029 rule 5,
       abacus #4254): an image loaded over it (UNDO's) leaves it; a boot or MEMORY CLEAR has none */
    ab_memory_clear_state(c);                         /* (which resets the budget to the core's, #3971) */
    c->intr_after = intr_after;
    c->budget = budget;
    c->prog_len = 0;
    memset(&r, 0, sizeof r);
    r.p = buf;
    r.len = len;
    r.c = c;
    parse(&r);
    if (r.dropped) {
        /* 4C: a newer firmware's image, part of it dropped: OLDER FIRMWARE replaces any message it had (no op, no X) */
        c->msg = true;
        c->err_status = ABN_OLDER_FW;
        c->err_op = -1;
        c->err_arg = 0;
        memset(&c->err_x, 0, sizeof c->err_x);
        c->err_x.re = c->err_x.im = c->err_x.p3 = abn_zero();
    }
    if (!r.had_rounded) {                       /* unit 096: an image older than the mark: its values untracked (unit
                                                   111: in any mode; before, an older 33s or 35s image loaded exact) */
        ab_val *six[6] = {&c->x, &c->y, &c->z, &c->t, &c->lastx, &c->ans};
        for (int i = 0; i < 6; i++) six[i]->rounded = 1;
        for (int i = 0; i < 27; i++) c->var[i].rounded = 1;
        if (r.had_rows) ab_rows_mark_all(c);
    }
    if (!r.had_statrnd)                         /* unit 111: an image older than the statistics' bits: registers in
                                                   use are all rounded (a 0 among them may be an underflow, 1E-3100's
                                                   Σx²); all at 0, none */
        for (int i = 0; i < AB_STAT_REGS; i++)
            if (!abn_is_zero(&c->stat[i])) c->stat_rnd = 0x3F;
    if (r.drop & (AB_DROP_RUN | AB_DROP_PROMPT | AB_DROP_SOLVE)) ab_run_drop(c);  /* unit 112: positions dropped */
    c->load_dropped = (uint8_t)r.drop;
    c->eqn_pend_at = c->eqn_cur;                /* unit 112: a prompt loaded is on the equation shown (one with none
                                                   was dropped above) */
    ab_rows_loaded(c);                          /* unit 089: a value's row that isn't on the page is no row */
    if (!c->alg || (c->hist_row && !ab_rows_find(c, c->hist_row, NULL))) c->hist_row = 0;    /* (090: UNDO hid it) */
    ab_sel_clear(c);                            /* unit 093: an image loaded selects nothing (SAVE, LOAD, UNDO) */
    ab_steps_clear(c);                          /* unit 095: nor keeps any steps */
    ab_mat_clear(c);                            /* T371: nor an open matrix editor (its draft is RAM only) */
    /* an image from before unit 031: its equations stamped left to right (35), as every mode read them */
    for (int i = 0; i < c->eqn_count; i++)
        if (!c->eqn_model[i]) c->eqn_model[i] = 35;
    for (int i = 0; i < c->prog_len; i++)
        if (c->prog[i].op == AB_EQLINE && !c->peqn_model[c->prog[i].arg]) c->peqn_model[c->prog[i].arg] = 35;  /* an entry shown stays shown in ALG (one
                                                                  that exists: a calc not from ab_init) */
    if (r.version < 13) {
        /* an image from before unit 041 (version below 11, abacus #4799 ruling (a)): an equation stamped 33 that the
           33s parse now refuses (a 35s feature: REGX, AND, a vector, ...) but the 35s parse takes is restamped 35, so
           a line already written keeps working; its meaning is unchanged (both read left to right). Others keep 33.
           From before 041 D (11 or 12, abacus #4880): the same, but only where the 35s's spelling is the reason
           (the comma, nCr, nPr, HMS→, RAND): one 041 A already refused stays refused (fresh eyes). */
        for (int i = 0; i < c->eqn_count; i++)
            if (c->eqn_model[i] == 33 && c->eqn[i][0] != '\x01' && restamp33(c, c->eqn[i], r.version))
                c->eqn_model[i] = 35;
        for (int i = 0; i < c->prog_len; i++) {
            if (c->prog[i].op != AB_EQLINE) continue;
            int k = c->prog[i].arg;
            if (c->peqn_model[k] == 33 && restamp33(c, c->peqn[k], r.version)) c->peqn_model[k] = 35;
        }
    }
    if (!r.mode25) {
        /* an image from before unit 025: every label stamped 35s, since (I) followed the 35s model
           in either mode then (unit 025 rule 6 as amended, abacus b75640f); i at 0; a message
           showing reads in (I) terms, as it did */
        for (int l = 0; l < 26; l++) c->lmode[l] = 35;
        c->err_m35 = true;
    }
    ab_prog_relabel(c);
    /* unit 112 (abacus #24799): a SOLVE or integral begun (phase 1 or 2; a list SOLVE's prompts are phase 0, its unknown
       -1) needs a function to evaluate, a listed equation or FN's label, and an unknown that is a letter. Without them
       the next R/S read labelpos[-1] or wrote through no variable: the solver is dropped, as a position that can't be */
    if (c->susp.kind && c->solve_phase &&
        ((c->fn_eqn < 0 && (c->fn < 0 || c->labelpos[c->fn] < 0)) || c->susp.var < 0)) {
        ab_run_drop(c);
        c->load_dropped |= AB_DROP_SOLVE;
    }
    /* unit 113 (abacus #24870): a solver is active exactly while one is begun (suspended, phase 1 or 2). e50db25 and
       earlier saved one active with nothing suspended (a program SOLVE keyed at a list SOLVE's prompt, then R/S): every
       SOLVE after said NESTED, through C and a save. The run ends; the opposite (begun, not active) no keys make, and an
       image holding it is ended too */
    if ((c->active != 0) != (c->susp.kind != 0 && c->solve_phase != 0)) {
        ab_run_drop(c);
        c->load_dropped |= AB_DROP_SOLVE;
    }
    if (r.version < 27) {
        /* unit 099 (work/stu-indirect.md §3): an image from before STU's own indirect model. Its STU labels' (I) and (J)
           lines were written under the 35s's, so a label stamped STU that holds one is restamped 35, as 025 did for the
           33s: 35 is how those lines behaved. The rest keep STU (its other behaviour is the calculator's mode's) */
        for (int l = 0; l < 26; l++)
            if (c->lmode[l] == AB_MODEL_STU && c->labelpos[l] >= 0)
                for (int i = c->labelpos[l] + 1; i < c->prog_len && c->prog[i].op != AB_LBL; i++)
                    if (indirect_line(c, i)) {
                        c->lmode[l] = 35;
                        break;
                    }
    }
    return ABN_OK;
}
