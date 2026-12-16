/* load_fuzz: ab_state_load on damaged and random images (unit 016 rule 3).
 *
 *   build/load_fuzz [iterations] [seed]
 *
 * Seeds: the golden image (tests/golden-v1.img) and images of states built here (unit 029: one in
 * STU's ALG; unit 031: equations of each model; unit 082: tests/golden-v21-082.img, expressions and names in the
 * stack, the letters and the message's X; 4C: tests/golden-v30-4c.img, a newer firmware's image with value kinds and a
 * section this build doesn't know). Each case damages
 * a seed (flipped bits, truncation, inserted or deleted bytes, or wholly random bytes), and half
 * the time repairs the length and checksum so the fields themselves are what is tested. A refused
 * image must leave the calculator exactly as it was (its image unchanged, byte for byte); an
 * accepted one must give save, load, save the same bytes, and then survive random keys (the run
 * is meant for ASan/UBSan). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "calc.h"
#include "const.h"
#include "fmt.h"
#include "state.h"
#include "rows.h"

static unsigned long long rng = 0x9E3779B97F4A7C15ull;
static unsigned long long next(void)
{
    rng ^= rng >> 12;
    rng ^= rng << 25;
    rng ^= rng >> 27;
    return rng * 2685821657736338717ull;
}
static unsigned below(unsigned n) { return (unsigned)(next() % n); }

static uint8_t *save(const ab_calc *c, size_t *n)
{
    *n = ab_state_save(c, NULL, 0);
    uint8_t *b = malloc(*n);
    if (b) ab_state_save(c, b, *n);
    return b;
}

static int last_op, last_arg;       /* (unit 112: the key just sent, for the walk's report) */

/* A key a device could send: a valid argument for the operations that take one. */
static void random_key(ab_calc *c)
{
    ab_op op = (ab_op)below(AB_KREG + 1);
    int arg = 0;
    if (below(16) == 0) {               /* unit 029: the model (STU among them), the entry, the line's keys */
        static const ab_op L[] = {AB_MODEL, AB_ENTRYM, AB_ANS, AB_HUP, AB_HDOWN,
                                  AB_TABLE, AB_TVAR, AB_TSTART, AB_TSTEP, AB_TUP, AB_TDOWN,    /* (032) */
                                  AB_GRAPH, AB_XMIN, AB_XMAX, AB_YMIN, AB_YMAX, AB_GAUTO, AB_GLEFT, AB_GRIGHT,
                                  AB_CMPLX,                                                     /* (039) */
                                  AB_GZOOM, AB_GMOVE, AB_GTRACE, AB_GMARK, AB_GFACT, AB_GFCN,   /* (040) */
                                  AB_EQDROP, AB_EQSTORE};                                       /* (082) */
        op = L[below(sizeof L / sizeof L[0])];
        arg = op == AB_MODEL ? (int[]){33, 35, AB_MODEL_STU}[below(3)] : op == AB_ENTRYM ? (int)below(2) :
              op == AB_TVAR ? AB_VAR_A + (int)below(26) : op == AB_CMPLX ? (int)below(AB_CXP_N) :
              op == AB_GZOOM ? (int)below(AB_Z_N) : op == AB_GMOVE ? 1 + (int)below(19) :
              op == AB_GFACT ? (int)below(102) : op == AB_GFCN ? (int)below(AB_F_N) : 0;
    }
    switch (op) {
    case AB_LBL: case AB_FN: arg = (int)below(26); break;
    case AB_XEQ: case AB_GTO: case AB_GTOPOS: arg = (int)below(26) * 1000 + (int)below(4); break;
    case AB_STO: case AB_RCL: case AB_STOADD: case AB_STOSUB: case AB_STOMUL: case AB_STODIV:
    case AB_RCLADD: case AB_RCLSUB: case AB_RCLMUL: case AB_RCLDIV: case AB_XVAR: case AB_VIEW:
    case AB_INPUT: case AB_ISG: case AB_DSE: case AB_SOLVE: case AB_INTEG: arg = (int)below(28); break;
    case AB_SF: case AB_CF: case AB_FS: case AB_TEST: arg = (int)below(12); break;
    case AB_SETFIX: case AB_SETSCI: case AB_SETENG: arg = (int)below(AB_FMT_N_MAX + 1); break;
    case AB_CONST: arg = (int)below((unsigned)ab_const_count()); break;
    case AB_SUF: arg = (int[]){2, 8, 10, 16}[below(4)]; break;
    case AB_KREG: arg = (int)below(4); break;
    default: break;
    }
    c->budget = 2000;                   /* random programs may loop */
    last_op = (int)op, last_arg = arg;
    ab_do_arg(c, op, arg);
    if (c->stop == AB_STOP_SLICE) ab_continue(c);
}

static uint8_t *file(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc(*n);
    if (b && fread(b, 1, *n, f) != *n) {
        free(b);
        b = NULL;
    }
    fclose(f);
    return b;
}

/* The loader's line rule against program entry (ab_line_ok): for every op with a valid argument, program
   entry records it as a line of its own exactly when the loader accepts that line. Digits and the other
   entry keys become a number line (AB_LIT), never a line of their own; LIT and EQLINE are lines the loader
   reads by their own rules. A line program entry records must also survive a save and load. Returns the number
   of disagreements. */
static int line_rule_sweep(void)
{
    static ab_calc c;
    int bad = 0;
    for (int op = 0; op <= AB_OP_LAST; op++) {
        int arg = 0;
        switch (op) {
        case AB_LBL: case AB_FN: arg = 2; break;
        case AB_XEQ: case AB_GTO: case AB_GTOPOS: arg = 1001; break;
        case AB_SF: case AB_CF: case AB_FS: case AB_TEST: arg = 3; break;
        case AB_SUF: arg = 10; break;
        case AB_MODEL: arg = 33; break;
        case AB_TVAR: arg = AB_VAR_A; break;
        default: break;
        }
        if (op == AB_LIT || op == AB_EQLINE) continue;
        if (op == AB_KEQ || op == AB_KPAREN || op == AB_KLEFT || op == AB_KRIGHT || op == AB_KSPACE ||
            op == AB_KREG || op == AB_EQTOP)
            continue;                   /* Equation mode's keys: no line now, but an older image's such line
                                           still loads (unit 018; calc.c's program_key) */
        /* recorded in 33s mode or in 35s mode: the loader takes both (a 35s feature is hidden from 33s mode's
           keys, unit 041 A, but a 35s label's line of it loads, and runs) */
        bool own = false;
        for (int m = 0; m < 2 && !own; m++) {
            ab_init(&c);
            if (m) ab_do_arg(&c, AB_MODEL, 35);
            ab_do(&c, AB_PRGM);
            ab_do_arg(&c, (ab_op)op, arg);
            own = c.prog_len == 1 && c.prog[0].op == op && c.prog[0].arg >= 0;
            if (op == AB_XEQ || op == AB_GTO) own = c.prog_len == 1 && c.prog[0].op == op;
        }
        if (own) {                      /* and the image carries it: saved, it loads (unit 039 found the gap) */
            static ab_calc d;
            size_t n;
            uint8_t *img = save(&c, &n);
            ab_init(&d);
            if (!img || ab_state_load(&d, img, n) != ABN_OK || d.prog_len != 1 || d.prog[0].op != op) {
                fprintf(stderr, "load_fuzz: op %d arg %d: program entry records a line its image cannot carry\n", op, arg);
                bad++;
            }
            free(img);
        }
        if (own != ab_line_ok((ab_op)op, arg)) {
            fprintf(stderr, "load_fuzz: op %d arg %d: program entry %s a line, the loader %s it\n", op, arg,
                    own ? "records" : "records no", ab_line_ok((ab_op)op, arg) ? "accepts" : "refuses");
            bad++;
        }
    }
    if (!ab_line_ok(AB_CMPLX, AB_CXP_N - 1) || ab_line_ok(AB_CMPLX, AB_CXP_N) || ab_line_ok(AB_CMPLX, -1)) {
        fprintf(stderr, "load_fuzz: CMPLX's operations are 0..%d as lines\n", AB_CXP_N - 1);   /* unit 039 */
        bad++;
    }
    return bad;
}

/* Unit 112 (T393, abacus #24765): the key walk. load_fuzz mutates images, so it can't reach a state real keys make and
   the load refuses: this does. From each of nine starts (a program stopped by an error, an equation's prompt, a solver's
   prompt, in each of the three modes), keys at random: half from the keys that move a program, the list or a prompt,
   half from random_key's. After EVERY key the state is saved and loaded into a fresh calculator; the walk goes on from
   the loaded one. A refusal, or a load that had to drop a position (load_dropped), is a failure: real keys made it. */
static void walk_start(ab_calc *c, int start)
{
    static const int M[3] = {33, 35, AB_MODEL_STU};
    ab_init(c);
    ab_do_arg(c, AB_MODEL, M[start % 3]);
    switch (start / 3) {
    case 0:                             /* LBL A, 0, 1/x, RTN; XEQ A: an error on its second line */
        ab_do(c, AB_PRGM);
        ab_do_arg(c, AB_LBL, 0);
        ab_do(c, AB_K0);
        ab_do(c, AB_INV);
        ab_do(c, AB_RTN);
        ab_do(c, AB_PRGM);
        ab_do_arg(c, AB_XEQ, 0);
        break;
    case 1:                             /* X+A evaluated: its prompt for X */
        ab_eqn_add(c, "X+A");
        ab_do_arg(c, AB_EQN, 0);
        ab_do_arg(c, AB_XEQ, AB_TGT_EQN);
        break;
    default:                            /* A-X solved for A: its prompt for X (in 35s mode and STU, the 2x2 built-in's
                                           first prompt every other walk) */
        if (start % 3 && below(2)) {
            ab_do_arg(c, AB_EQN, 0);
            ab_do(c, AB_SST);
            ab_do_arg(c, AB_SOLVE, AB_VAR_A + 23);
        } else {
            ab_eqn_add(c, "A-X");
            ab_do_arg(c, AB_EQN, 0);
            ab_do_arg(c, AB_SOLVE, AB_VAR_A);
        }
        break;
    }
}

static void walk_key(ab_calc *c)
{
    static const ab_op F[] = {AB_CANCEL, AB_CLALL, AB_CLPGM, AB_SST, AB_BST, AB_RS, AB_EQN, AB_PRGM, AB_KBKSP,
                              AB_MODEL, AB_XEQ, AB_GTO, AB_GTOPOS, AB_SOLVE, AB_INTEG, AB_EQTOP, AB_ENTER, AB_K1,
                              AB_K0, AB_INV, AB_RTN, AB_LBL, AB_INPUT, AB_SIGMAPLUS, AB_KLEFT, AB_KRIGHT, AB_EQDROP};
    if (below(2)) {
        random_key(c);
        return;
    }
    ab_op op = F[below(sizeof F / sizeof F[0])];
    int arg = 0;
    switch (op) {
    case AB_MODEL: arg = (int[]){33, 35, AB_MODEL_STU}[below(3)]; break;
    case AB_XEQ: arg = below(4) ? (int)below(3) * 1000 : AB_TGT_EQN; break;
    case AB_GTO: case AB_GTOPOS: arg = below(4) ? (int)below(3) * 1000 + (int)below(4) : AB_PC_TOP; break;
    case AB_SOLVE: case AB_INTEG: case AB_INPUT: arg = AB_VAR_A + (int)(below(2) ? 23 : below(27)); break;
    case AB_LBL: arg = (int)below(3); break;
    default: break;
    }
    if (op == AB_GTOPOS && arg == AB_PC_TOP) op = AB_GTO;
    if (op == AB_GTO && arg == AB_PC_TOP) op = AB_GTOPOS;
    c->budget = 2000;
    last_op = (int)op, last_arg = arg;
    ab_do_arg(c, op, arg);
    if (c->stop == AB_STOP_SLICE) ab_continue(c);
}

static void aim_start(ab_calc *c, int start);

static int walk(long keys)
{
    static ab_calc c, d;
    static uint8_t img[1 << 17];
    long fails = 0, n = 0, starts = 0;
    int ops[60][2];
    while (n < keys) {
        int start = (int)below(14);     /* unit 113 (abacus #24803): aim's five too, a program SOLVE and integral
                                           waiting at INPUT among them; the nine alone never reached an edit under one */
        aim_start(&c, start);
        starts++;
        for (int k = 0; k < 60 && n < keys; k++, n++) {
            if (k) {
                walk_key(&c);
                ops[k][0] = last_op, ops[k][1] = last_arg;
            }
            size_t m = ab_state_save(&c, img, sizeof img);
            ab_init(&d);
            abn_status st = m && m <= sizeof img ? ab_state_load(&d, img, m) : ABN_BAD_IMAGE;
            if (st != ABN_OK || d.load_dropped) {
                if (fails < 12)
                    fprintf(stderr, "walk: start %d, key %d: %s (dropped %u; stop %d, pc %d of %d, pending %d, eqn %d)\n",
                            start, k, st != ABN_OK ? "REFUSED" : "repaired", (unsigned)d.load_dropped, (int)c.stop, c.pc,
                            c.prog_len, c.eqn_pending, c.eqn_cur);
                if (fails < 12) {
                    fprintf(stderr, "  keys (op:arg) after the start:");
                    for (int j = 1; j <= k; j++) fprintf(stderr, " %d:%d", ops[j][0], ops[j][1]);
                    fprintf(stderr, "\n");
                }
                fails++;
                break;                      /* (a new start: this state's keys would repeat the fault) */
            }
            c = d;
        }
    }
    printf("load_fuzz walk: %ld keys from %ld starts, each saved and loaded: %ld refused or repaired\n", n, starts, fails);
    return fails != 0;
}

/* Unit 112 (abacus #24799): damage aimed where a mode or a position lives. The walk's nine starts and five more, each a
   run or a solver stopped where the next key follows a position (a program SOLVE and an integral waiting at INPUT, a
   program at INPUT, at VIEW, at PSE); 1 to 3 bytes set, nine in ten inside T_MODES, T_EDITOR, T_RUN, T_SOLVE or T_ALG,
   three values in four small (0, 1, 2, 0xFF, 0xFE, or below 32); the checksum made right. An image accepted must save
   and load again with nothing dropped, and then take 40 keys (the walk's and random_key's): under ASan and UBSan, what a
   position left in reach would reach. abacus's hunt found three holes this way that the whole-image damage above, which
   rarely lands on these bytes, didn't */
static void aim_start(ab_calc *c, int start)
{
    if (start < 9) {
        walk_start(c, start);
        return;
    }
    static const int M[3] = {33, 35, AB_MODEL_STU};
    ab_init(c);
    ab_do_arg(c, AB_MODEL, M[below(3)]);
    ab_do(c, AB_PRGM);                  /* LBL A: INPUT B, VIEW C, PSE, RCL X, RCL B, -, RTN */
    ab_do_arg(c, AB_LBL, 0);
    if (start != 12 && start != 13) ab_do_arg(c, AB_INPUT, AB_VAR_A + 1);
    if (start != 9 && start != 10) {
        ab_do_arg(c, AB_VIEW, AB_VAR_A + 2);
        if (start == 13) ab_do(c, AB_PSE);
    }
    ab_do_arg(c, AB_RCL, AB_VAR_A + 23);
    ab_do_arg(c, AB_RCL, AB_VAR_A + 1);
    ab_do(c, AB_SUB);
    ab_do(c, AB_RTN);
    ab_do(c, AB_PRGM);
    ab_do_arg(c, AB_FN, 0);
    ab_do(c, AB_K7), ab_do(c, AB_ENTER), ab_do(c, AB_K3);
    c->budget = 2000;
    if (start == 9) ab_do_arg(c, AB_SOLVE, AB_VAR_A + 23);       /* the SOLVE waiting at B */
    else if (start == 10) ab_do_arg(c, AB_INTEG, AB_VAR_A + 23); /* the integral waiting at B */
    else ab_do_arg(c, AB_XEQ, 0);                                /* at INPUT B (11), VIEW C (12), PSE after it (13) */
}

static size_t aim_section(const uint8_t *p, size_t n, unsigned tag, size_t *len)
{
    for (size_t at = 12; at + 6 <= n - 4;) {
        unsigned t = p[at] | p[at + 1] << 8;
        size_t l = (size_t)p[at + 2] | (size_t)p[at + 3] << 8 | (size_t)p[at + 4] << 16 | (size_t)p[at + 5] << 24;
        if (at + 6 + l > n - 4) return 0;
        if (t == tag) {
            *len = l;
            return at + 6;
        }
        at += 6 + l;
    }
    return 0;
}

static int aim(long cases)
{
    static ab_calc c, d;
    static uint8_t img[1 << 17];
    static const unsigned T[5] = {1, 9, 10, 11, 13};    /* T_MODES, T_EDITOR, T_RUN, T_SOLVE, T_ALG */
    static const uint8_t SMALL[5] = {0, 1, 2, 0xFF, 0xFE};
    long accepted = 0, refused = 0, dropped = 0, bad = 0;
    for (long it = 0; it < cases; it++) {
        int start = (int)below(14);
        aim_start(&c, start);
        size_t n = ab_state_save(&c, img, sizeof img);
        if (!n || n > sizeof img) return 2;
        for (unsigned k = 1 + below(3); k > 0; k--) {
            size_t at, len = 0, b = below(10) ? aim_section(img, n, T[below(5)], &len) : 0;
            at = b && len ? b + below((unsigned)len) : 12 + below((unsigned)(n - 16));
            img[at] = below(4) ? (below(2) ? SMALL[below(5)] : (uint8_t)below(32)) : (uint8_t)next();
        }
        uint32_t crc = ab_crc32(img, n - 4);
        for (int i = 0; i < 4; i++) img[n - 4 + (size_t)i] = (uint8_t)(crc >> (8 * i));
        ab_init(&d);
        if (ab_state_load(&d, img, n) != ABN_OK) {
            refused++;
            continue;
        }
        accepted++;
        if (d.load_dropped) dropped++;
        size_t m = ab_state_save(&d, img, sizeof img);
        ab_init(&c);
        if (!m || ab_state_load(&c, img, m) != ABN_OK || c.load_dropped) {
            if (bad++ < 12) fprintf(stderr, "aim: case %ld (start %d): the accepted image's own save %s\n", it, start,
                                    c.load_dropped ? "needed a repair" : "was refused");
            continue;
        }
        for (int k = 0; k < 40; k++) walk_key(&d);
    }
    printf("load_fuzz aim: %ld images (1 to 3 bytes in the modes and positions, the checksum right): %ld refused, %ld "
           "accepted (%ld repaired), then 40 keys each; %ld violations\n", cases, refused, accepted, dropped, bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "aim") == 0) {
        if (argc > 3) rng = (strtoull(argv[3], NULL, 0) * 0x9E3779B97F4A7C15ull) | 1;
        return aim(argc > 2 ? atol(argv[2]) : 20000);
    }
    if (argc > 1 && strcmp(argv[1], "walk") == 0) {
        if (argc > 3) rng = (strtoull(argv[3], NULL, 0) * 0x9E3779B97F4A7C15ull) | 1;
        return walk(argc > 2 ? atol(argv[2]) : 20000);
    }
    long iters = argc > 1 ? atol(argv[1]) : 20000;
    static ab_calc c;
    uint8_t *seeds[10];
    size_t seedn[10];
    long refused = 0, accepted = 0, bad = 0;
    if (line_rule_sweep()) return 1;
    if (argc > 2) rng = (strtoull(argv[2], NULL, 0) * 0x9E3779B97F4A7C15ull) | 1;

    /* seeds: the golden image; an empty calculator; a state from random keys */
    seeds[0] = file("tests/golden-v1.img", &seedn[0]);
    if (!seeds[0]) {
        fprintf(stderr, "load_fuzz: tests/golden-v1.img not found (run from the repository root)\n");
        return 2;
    }
    ab_init(&c);
    seeds[1] = save(&c, &seedn[1]);
    for (int i = 0; i < 300; i++) random_key(&c);
    seeds[2] = save(&c, &seedn[2]);
    ab_init(&c);                        /* unit 029: STU's ALG, a result shown, then a line typed */
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
    ab_do_arg(&c, AB_ENTRYM, 1);
    {
        static const ab_op K[] = {AB_K2, AB_ADD, AB_K3, AB_ENTER, AB_MUL, AB_K4};
        for (size_t i = 0; i < sizeof K / sizeof K[0]; i++) ab_do(&c, K[i]);
    }
    seeds[3] = save(&c, &seedn[3]);
    ab_init(&c);                        /* unit 031: equations of each model, listed and in a program */
    ab_eqn_add(&c, "2^3^2");
    ab_do_arg(&c, AB_EQN, 0);
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
    ab_eqn_add(&c, "2A+B");
    ab_do_arg(&c, AB_EQN, 0);
    ab_do(&c, AB_PRGM);
    ab_do_arg(&c, AB_LBL, 0);
    ab_eqn_add(&c, "4^3^2");
    ab_do(&c, AB_PRGM);
    ab_do_arg(&c, AB_MODEL, 33);
    ab_do(&c, AB_PRGM);
    ab_do_arg(&c, AB_LBL, 1);
    ab_eqn_add(&c, "X^2");
    ab_do(&c, AB_PRGM);
    seeds[4] = save(&c, &seedn[4]);
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);      /* unit 032: a table open on a listed X^2+Y */
    ab_eqn_add(&c, "X^2+Y");
    ab_do_arg(&c, AB_TABLE, 0);
    ab_do(&c, AB_TDOWN);
    if (!c.tbl_on || c.prgm) {
        fprintf(stderr, "load_fuzz: the table seed did not open its table\n");
        return 2;
    }
    seeds[5] = save(&c, &seedn[5]);
    ab_do(&c, AB_CANCEL);                       /* unit 033: the table left, a graph open, the trace moved */
    ab_do_arg(&c, AB_GRAPH, 0);
    ab_do(&c, AB_GRIGHT);
    if (!c.gr_on) {
        fprintf(stderr, "load_fuzz: the graph seed did not open its graph\n");
        return 2;
    }
    seeds[6] = save(&c, &seedn[6]);
    seeds[7] = file("tests/golden-v21-082.img", &seedn[7]);     /* unit 082: version 21's kinds */
    if (!seeds[7]) {
        fprintf(stderr, "load_fuzz: tests/golden-v21-082.img not found\n");
        return 2;
    }
    seeds[8] = file("tests/golden-v30-4c.img", &seedn[8]);      /* 4C: a newer firmware's image */
    if (!seeds[8]) {
        fprintf(stderr, "load_fuzz: tests/golden-v30-4c.img not found\n");
        return 2;
    }
    /* unit 089: the device's save of a page of rows (T_ROWREF, T_ROWS): numbers, an expression, ALG lines, links */
    ab_init(&c);
    ab_do_arg(&c, AB_MODEL, AB_MODEL_STU);
    ab_do(&c, AB_K5), ab_do(&c, AB_ENTER), ab_do(&c, AB_K3), ab_do(&c, AB_ADD), ab_do_arg(&c, AB_STO, 0);
    ab_eqn_add(&c, "3\xc3\x97X^2-4");
    ab_do(&c, AB_EQDROP);
    ab_do(&c, AB_K2), ab_do(&c, AB_MUL), ab_do(&c, AB_K1), ab_do(&c, AB_TOPOL);
    ab_do_arg(&c, AB_ENTRYM, 1);
    ab_do_arg(&c, AB_RCL, 0), ab_do(&c, AB_ADD), ab_do(&c, AB_K1), ab_do(&c, AB_ENTER);
    seedn[9] = ab_state_save_rows(&c, NULL, 0);
    seeds[9] = malloc(seedn[9]);
    if (!seeds[9] || ab_state_save_rows(&c, seeds[9], seedn[9]) != seedn[9] || ab_rows_count(&c) < 6) {
        fprintf(stderr, "load_fuzz: the rows seed was not made (%d rows)\n", ab_rows_count(&c));
        return 2;
    }

    for (long it = 0; it < iters; it++) {
        int s = (int)below(10);
        size_t n = seedn[s], cap = n + 64;
        uint8_t *m = malloc(cap), *before, *after;
        size_t nb, na;
        memcpy(m, seeds[s], n);
        switch (below(5)) {
        case 0: for (unsigned k = 1 + below(8); k > 0; k--) m[below((unsigned)n)] ^= (uint8_t)(1u << below(8)); break;
        case 1: n = below((unsigned)n); break;
        case 2: {                                           /* insert bytes */
            unsigned at = below((unsigned)n + 1), k = 1 + below(16);
            memmove(m + at + k, m + at, n - at);
            for (unsigned i = 0; i < k; i++) m[at + i] = (uint8_t)next();
            n += k;
            break;
        }
        case 3: {                                           /* delete bytes */
            unsigned at = below((unsigned)n), k = 1 + below(16);
            if (at + k > n) k = (unsigned)(n - at);
            memmove(m + at, m + at + k, n - at - k);
            n -= k;
            break;
        }
        default: for (size_t i = 0; i < n; i++) m[i] = (uint8_t)next(); break;
        }
        if (below(2) && n >= 16) {
            /* repair the header's length and the checksum: the fields are on trial */
            m[8] = (uint8_t)n;
            m[9] = (uint8_t)(n >> 8);
            m[10] = (uint8_t)(n >> 16);
            m[11] = (uint8_t)(n >> 24);
            uint32_t k = ab_crc32(m, n - 4);
            for (int i = 0; i < 4; i++) m[n - 4 + (size_t)i] = (uint8_t)(k >> (8 * i));
        }
        /* the calculator before: a loaded seed and a few keys */
        if (ab_state_load(&c, seeds[s], seedn[s]) != ABN_OK) {
            fprintf(stderr, "load_fuzz: seed %d refused\n", s);
            return 1;
        }
        for (unsigned k = below(5); k > 0; k--) random_key(&c);
        before = save(&c, &nb);
        if (ab_state_load(&c, m, n) != ABN_OK) {
            refused++;
            after = save(&c, &na);
            if (na != nb || memcmp(after, before, nb) != 0) {
                fprintf(stderr, "load_fuzz: case %ld: a refused image changed the calculator\n", it);
                bad++;
            }
        } else {
            uint8_t *again;
            size_t ng;
            accepted++;
            after = save(&c, &na);
            if (ab_state_load(&c, after, na) != ABN_OK) {
                fprintf(stderr, "load_fuzz: case %ld: an accepted image's own save was refused\n", it);
                bad++;
            } else if (c.load_dropped) {        /* unit 112: a repair leaves a state the loader takes as it is */
                fprintf(stderr, "load_fuzz: case %ld: an accepted image's own save needed a repair (%u)\n", it,
                        (unsigned)c.load_dropped);
                bad++;
            }
            again = save(&c, &ng);
            if (ng != na || memcmp(again, after, na) != 0) {
                fprintf(stderr, "load_fuzz: case %ld: save, load, save differ\n", it);
                bad++;
            }
            free(again);
            {                                   /* unit 089: the device's save, its page with it, the same */
                size_t r1 = ab_state_save_rows(&c, NULL, 0), r2;
                uint8_t *p1 = malloc(r1 ? r1 : 1), *p2;
                ab_state_save_rows(&c, p1, r1);
                if (ab_state_load(&c, p1, r1) != ABN_OK) {
                    fprintf(stderr, "load_fuzz: case %ld: an accepted image's own save with its page was refused\n", it);
                    bad++;
                }
                r2 = ab_state_save_rows(&c, NULL, 0);
                p2 = malloc(r2 ? r2 : 1);
                ab_state_save_rows(&c, p2, r2);
                if (r2 != r1 || memcmp(p1, p2, r1) != 0) {
                    fprintf(stderr, "load_fuzz: case %ld: save with the page, load, save differ\n", it);
                    bad++;
                }
                free(p1);
                free(p2);
            }
            for (int k = 0; k < 40; k++) random_key(&c);   /* whatever was accepted must run */
        }
        free(m);
        free(before);
        free(after);
    }
    for (int i = 0; i < 10; i++) free(seeds[i]);
    printf("load_fuzz: %ld cases, %ld refused, %ld accepted, %ld violations\n", iters, refused, accepted, bad);
    return bad ? 1 : 0;
}
