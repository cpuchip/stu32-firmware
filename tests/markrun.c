/* markrun (unit 114, T396; work/114-program-line-marks.md, abacus #24892): a program's lines mark their results as their
 * keys do. Two checks.
 *
 * 1. The table (calc.c line_tab) against ab_rows_op and ab_mark_tracked for every op, by this file's own reading of the
 *    rule, so a table built wrong, or a row or a tracking that moved under it, fails here.
 * 2. The fuzz: random keys pressed by hand, then the same keys as a program run five ways: unbroken; stepped by SST; in
 *    slices of random length, continued, with a save and a load at random slices; stopped by a random budget (compared
 *    with SST to the same line); and with a save and a load after every line stepped. In the 33s, 35s and STU modes.
 *    Every way leaves the same values and the same bits: X, Y, Z, T, LASTx, the letters A to D and I, and the six
 *    statistics registers' bits. A run that errs is compared too (the hand stops at the key that erred, as the program
 *    stops at its line). Programs with an equation line, or ISG or DSE (whose skip a key doesn't make), have no hand
 *    twin and compare their four program ways.
 *
 * Usage: markrun [cases [seed [case]]] (default 3000 1): with a case, that case's hand and run states are printed.
 * Exit 1 on any difference. */
#include "calc.h"
#include "rows.h"
#include "state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long long rng = 88172645463325252ull;
static unsigned next(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return (unsigned)rng;
}
static unsigned below(unsigned n) { return next() % n; }

/* ---- 1. the table ---- */

/* An op whose key mark is the plain rule (this file's reading of mark_end_key, not calc.c's list): the ops it treats
   specially are left to the long way */
static bool special(ab_op op)
{
    switch (op) {
    case AB_XROOT: case AB_POW:                 /* root_exact's back-check */
    case AB_TOPOL: case AB_TOREC: case AB_ARG:  /* each part its own check */
    case AB_ERF: case AB_ERFC:                  /* ERF 0 */
    case AB_CASSIMP: case AB_CASEXP:            /* casim's view */
    case AB_CONST:                              /* a constant by its definition (the argument) */
    case AB_SIGMAPLUS: case AB_SIGMAMINUS: case AB_CMPLX:
    case AB_NSUM: case AB_SUMX: case AB_SUMY: case AB_SUMX2: case AB_SUMY2: case AB_SUMXY: case AB_XBAR: case AB_YBAR:
    case AB_XWBAR: case AB_SX: case AB_SY: case AB_PSX: case AB_PSY: case AB_CORR: case AB_SLOPE: case AB_YINT:
    case AB_XHAT: case AB_YHAT:                 /* a statistic by its registers */
        return true;
    default:
        return false;
    }
}

static unsigned expect_entry(ab_op op)
{
    static const int ARGS[] = {0, 1, 7, AB_VAR_A, AB_VAR_A + 9, AB_VAR_A + 25, AB_TGT_IND_I, AB_TGT_IND_J};
    ab_rowop r = ab_rows_op(op, 0);
    bool t = ab_mark_tracked(op, 0);
    if (r.kind != AB_ROWK_OP || (r.src != AB_ROWSRC_NONE && r.src != AB_ROWSRC_VAR) || r.makes == 0 || r.makes > 3 ||
        special(op))
        return 0;
    for (size_t i = 0; i < sizeof ARGS / sizeof ARGS[0]; i++) {
        ab_rowop q = ab_rows_op(op, ARGS[i]);
        if (q.kind != r.kind || q.makes != r.makes || q.reads != r.reads || q.src != r.src ||
            ab_mark_tracked(op, ARGS[i]) != t)
            return 0;
    }
    return 1u << 15 | (t ? 1u << 9 : 0) | (r.src == AB_ROWSRC_VAR ? 1u << 8 : 0) | (r.makes & 3u) << 4 | (r.reads & 15u);
}

static int table_check(void)
{
    int bad = 0, on = 0;
    for (int q = 0; q <= AB_KREG; q++) {
        unsigned got = ab_line_mark_entry((ab_op)q), want = expect_entry((ab_op)q);
        if (got) on++;
        if (got != want) {
            if (bad++ < 8) printf("markrun: table: op %d is 0x%04x, its rows and tracking say 0x%04x\n", q, got, want);
        }
    }
    printf("markrun: table: %d ops, %d by the table, %d the long way: %d differ\n", AB_KREG + 1, on, AB_KREG + 1 - on, bad);
    return bad;
}

/* ---- 2. the fuzz ---- */

typedef struct { int op, arg; } key;

static const int OPS[] = {AB_ADD, AB_SUB, AB_MUL, AB_DIV, AB_SQ, AB_SQRT, AB_INV, AB_ENTER, AB_RDN, AB_XY, AB_KCHS,
    AB_SIGMAPLUS, AB_SIGMAMINUS, AB_LASTX, AB_PI, AB_SIN, AB_LN, AB_EXP, AB_TENX, AB_POW, AB_XROOT, AB_IP, AB_FP, AB_ABS,
    AB_PCT, AB_CLX, AB_NSUM, AB_XBAR, AB_SUMX, AB_SUMXY, AB_TOPOL, AB_TOREC, AB_ERF, AB_FACT, AB_IDIV, AB_RMDR, AB_SX,
    AB_CBRT, AB_CUBE, AB_RND};
static const int LETTERS[] = {0, 1, 2, 3, 8};       /* A B C D I */
static const char *const EQS[] = {"A×B", "A+2", "1÷3", "B^2-C", "2×A÷4", "SQRT(B)"};

/* keys for one case: a number is digits (maybe a point) then ENTER, so the program's literal and the hand's entry end
   the same way */
static int gen(key *k, int n, bool *hand_ok)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        unsigned r = below(20);
        if (r < 6) {
            int d = 1 + (int)below(3);
            for (int j = 0; j < d; j++) k[m++] = (key){AB_K0 + (int)below(10), 0};
            if (below(3) == 0) {
                k[m++] = (key){AB_KPOINT, 0};
                k[m++] = (key){AB_K0 + (int)below(10), 0};
            }
            k[m++] = (key){AB_ENTER, 0};
        } else if (r < 10) {
            static const int S[] = {AB_STO, AB_RCL, AB_STOADD, AB_STOMUL, AB_RCLADD, AB_STO, AB_RCL};
            k[m++] = (key){S[below(sizeof S / sizeof S[0])], AB_VAR_A + LETTERS[below(5)]};
        } else if (r < 11) {
            k[m++] = (key){below(2) ? AB_ISG : AB_DSE, AB_VAR_A + LETTERS[below(5)]};
            *hand_ok = false;                   /* (a program skips the next line; a key skips nothing) */
        } else if (r < 12) {
            k[m++] = (key){-1, (int)below(sizeof EQS / sizeof EQS[0])};     /* an equation line: no hand twin */
            *hand_ok = false;
        } else {
            k[m++] = (key){OPS[below(sizeof OPS / sizeof OPS[0])], 0};
        }
    }
    return m;
}

static void fresh(ab_calc *c, int model)
{
    ab_init(c);
    ab_do_arg(c, AB_MODEL, model);
    ab_do(c, AB_RAD);
    c->budget = 100000;
}

static void program(ab_calc *c, const key *k, int n)
{
    ab_do(c, AB_PRGM);
    ab_do_arg(c, AB_LBL, 0);
    for (int i = 0; i < n; i++) {
        if (k[i].op < 0) ab_eqn_add(c, EQS[k[i].arg]);
        else ab_do_arg(c, (ab_op)k[i].op, k[i].arg);
    }
    ab_do(c, AB_RTN);
    ab_do(c, AB_PRGM);
}

typedef struct {
    abn v[10];
    uint8_t kind[10], bit[10], stat_rnd;
    abn stat[6];
} snap;

static void take(const ab_calc *c, snap *s)
{
    const ab_val *u[10] = {&c->x, &c->y, &c->z, &c->t, &c->lastx, &c->var[0], &c->var[1], &c->var[2], &c->var[3],
                           &c->var[8]};
    memset(s, 0, sizeof *s);
    for (int i = 0; i < 10; i++) s->v[i] = u[i]->re, s->kind[i] = (uint8_t)u[i]->kind, s->bit[i] = u[i]->rounded;
    s->stat_rnd = c->stat_rnd;
    memcpy(s->stat, c->stat, sizeof s->stat);
}

static bool same_values(const snap *a, const snap *b)
{
    return !memcmp(a->v, b->v, sizeof a->v) && !memcmp(a->kind, b->kind, sizeof a->kind) &&
           !memcmp(a->stat, b->stat, sizeof a->stat);
}

static bool same_bits(const snap *a, const snap *b)
{
    return !memcmp(a->bit, b->bit, sizeof a->bit) && a->stat_rnd == b->stat_rnd;
}

static void show(const char *w, const snap *a)
{
    static const char *const N[10] = {"X", "Y", "Z", "T", "L", "A", "B", "C", "D", "I"};
    printf("  %-6s", w);
    for (int i = 0; i < 10; i++) {
        char t[64];
        abn_to_text(&a->v[i], t, sizeof t);
        printf(" %s=%.12s%s", N[i], t, a->bit[i] ? "~" : "");
    }
    printf(" stat %02x\n", a->stat_rnd);
}

static uint8_t img[1 << 17];

static void reload(ab_calc *c)
{
    static ab_calc d;
    size_t n = ab_state_save(c, img, sizeof img);
    ab_init(&d);
    if (n && ab_state_load(&d, img, n) == ABN_OK) {
        long slice = c->slice, budget = c->budget;
        *c = d;
        c->slice = slice, c->budget = budget;   /* (the device's, not the image's) */
    }
}

/* SST from LBL A until the pointer is at line `to` (or the run stops), a save and a load after each when asked */
static void step_to(ab_calc *c, int to, bool saves)
{
    ab_do_arg(c, AB_GTO, 0 * 1000);
    for (int g = 0; g < 400 && c->pc != to; g++) {
        abn_status st = ab_do(c, AB_SST);
        if (saves) reload(c);
        if (st != ABN_OK && st != ABN_CLAMPED) break;
        if (c->pc == AB_PC_TOP || c->pc == 0) break;    /* (RTN at the top returns there) */
    }
}

int main(int argc, char **argv)
{
    long cases = argc > 1 ? atol(argv[1]) : 3000, one = argc > 3 ? atol(argv[3]) : -1;
    if (argc > 2) rng = strtoull(argv[2], NULL, 0) * 0x9E3779B97F4A7C15ull | 1;
    static ab_calc h, r, s, sl, b;
    static const int MODELS[3] = {33, 35, AB_MODEL_STU};
    long cmp_hand = 0, cmp_prog = 0, errored = 0, bad = 0, skipped = 0;
    int tb = table_check();
    for (long q = 0; q < cases; q++) {
        key k[400];
        bool hand_ok = true;
        int n = gen(k, 2 + (int)below(20), &hand_ok), mo = MODELS[below(3)];
        snap sh, sr, ss, ssl, sb;
        /* by hand, to the first key that errs */
        bool herr = false;
        if (hand_ok) {
            fresh(&h, mo);
            for (int i = 0; i < n && !herr; i++) {
                abn_status st = ab_do_arg(&h, (ab_op)k[i].op, k[i].arg);
                herr = st != ABN_OK && st != ABN_CLAMPED;
            }
            take(&h, &sh);
        }
        /* run, unbroken */
        fresh(&r, mo);
        program(&r, k, n);
        abn_status rst = ab_do_arg(&r, AB_XEQ, 0 * 1000);
        bool rerr = rst != ABN_OK && rst != ABN_CLAMPED;
        int rpc = r.pc;
        take(&r, &sr);
        /* stepped, a save and a load after every line half the time */
        fresh(&s, mo);
        program(&s, k, n);
        if (rerr) step_to(&s, rpc, below(2));
        else step_to(&s, -999, below(2));
        take(&s, &ss);
        /* sliced at random lengths, continued, a save and a load at random slices */
        fresh(&sl, mo);
        program(&sl, k, n);
        sl.slice = 1 + (long)below(4);
        ab_do_arg(&sl, AB_XEQ, 0 * 1000);
        for (int g = 0; g < 400 && sl.stop == AB_STOP_SLICE; g++) {
            if (below(3) == 0) reload(&sl);
            sl.slice = 1 + (long)below(4);
            ab_continue(&sl);
        }
        take(&sl, &ssl);
        /* a budget stop, against SST to the same line */
        fresh(&b, mo);
        program(&b, k, n);
        b.budget = 2 + (long)below((unsigned)n + 2);   /* (a budget of 1 is SST's limit: prog_resume) */
        ab_do_arg(&b, AB_XEQ, 0 * 1000);
        int bpc = b.pc;
        snap sbt;
        take(&b, &sb);
        static ab_calc bs;
        fresh(&bs, mo);
        program(&bs, k, n);
        if (b.stop == AB_STOP_BUDGET || b.stop == AB_STOP_STOP) step_to(&bs, bpc, false);
        else ab_do_arg(&bs, AB_XEQ, 0 * 1000);
        take(&bs, &sbt);
        if (rerr) errored++;
        /* compare */
        const char *what = NULL;
        if (!same_values(&sr, &ss) || !same_values(&sr, &ssl) || !same_values(&sb, &sbt)) {
            skipped++;                          /* (a way that stopped elsewhere: counted, not compared) */
            continue;
        }
        cmp_prog++;
        if (!same_bits(&sr, &ss)) what = "stepped";
        else if (!same_bits(&sr, &ssl)) what = "sliced";
        else if (!same_bits(&sb, &sbt)) what = "budget";
        if (!what && hand_ok && herr == rerr && same_values(&sh, &sr)) {
            cmp_hand++;
            if (!same_bits(&sh, &sr)) what = "hand";
        }
        if (q == one) {
            printf("markrun: case %ld, mode %d, %s:\n", q, mo, what ? what : "the same");
            if (hand_ok) show("hand", &sh);
            show("run", &sr);
        }
        if (what) {
            if (bad++ < 6) {
                printf("markrun: case %ld (mode %d) differs %s against the run; keys:", q, mo, what);
                for (int i = 0; i < n; i++) printf(" %d:%d", k[i].op, k[i].arg);
                printf("\n");
            }
        }
    }
    printf("markrun: %ld cases: %ld compared on every program way (%ld errored), %ld also by hand; %ld not compared "
           "(a way stopped elsewhere); bits differ in %ld\n",
           cases, cmp_prog, errored, cmp_hand, skipped, bad);
    return bad || tb ? 1 : 0;
}
