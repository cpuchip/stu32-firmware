/* Unit 112 (T393, abacus #24776): the key trace. Random keys from fixed starts, and one line of state after each key:
 * the key, its status, X, the stop, a prompt and its equation, the list, the modes, the pointer and the program's
 * length. Built against two cores (scripts/keydiff.sh) and diffed, it shows every place a change moved what the keys
 * do; the first difference in each run is what to read. It uses only the core's public API and fields that units
 * 1xx have all had, so it builds against an older core unchanged.
 *   keytrace RUNS KEYS SEED */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calc.h"
#include "abn.h"

static unsigned long long rng;
static unsigned long long next(void)
{
    rng ^= rng >> 12;
    rng ^= rng << 25;
    rng ^= rng >> 27;
    return rng * 2685821657736338717ull;
}
static unsigned below(unsigned n) { return (unsigned)(next() % n); }

/* the starts: a clear calculator, a program stopped by an error, an equation's prompt, a SOLVE's prompt, an equation
   being typed; unit 113: a program's SOLVE and its integral waiting at INPUT B (LBL A: INPUT B, RCL X, +, RTN; FN A);
   in 33s, 35s and STU */
static void start(ab_calc *c, int s)
{
    static const int M[3] = {33, 35, AB_MODEL_STU};
    ab_init(c);
    ab_do_arg(c, AB_MODEL, M[s % 3]);
    switch (s / 3) {
    case 1:
        ab_do(c, AB_PRGM), ab_do_arg(c, AB_LBL, 0), ab_do(c, AB_K0), ab_do(c, AB_INV), ab_do(c, AB_RTN), ab_do(c, AB_PRGM);
        ab_do_arg(c, AB_XEQ, 0);
        break;
    case 2:
        ab_eqn_add(c, "X+A"), ab_do_arg(c, AB_EQN, 0), ab_do_arg(c, AB_XEQ, AB_TGT_EQN);
        break;
    case 3:
        ab_eqn_add(c, "A-X"), ab_do_arg(c, AB_EQN, 0), ab_do_arg(c, AB_SOLVE, AB_VAR_A);
        break;
    case 4:
        ab_do_arg(c, AB_EQN, 0);
        break;
    case 5: case 6:
        ab_do(c, AB_PRGM), ab_do_arg(c, AB_LBL, 0), ab_do_arg(c, AB_INPUT, AB_VAR_A + 1);
        ab_do_arg(c, AB_RCL, AB_VAR_A + 23), ab_do(c, AB_ADD), ab_do(c, AB_RTN), ab_do(c, AB_PRGM);
        ab_do_arg(c, AB_FN, 0);
        if (s / 3 == 6) ab_do(c, AB_K0), ab_do(c, AB_ENTER);
        ab_do(c, AB_K1);
        c->budget = 2000;
        ab_do_arg(c, s / 3 == 5 ? AB_SOLVE : AB_INTEG, AB_VAR_A + 23);
        break;
    default:
        break;
    }
}

/* a key: half from those that type an equation, move a program, the list or a prompt; half any op with a valid
   argument */
static void key(int *op_out, int *arg_out)
{
    static const ab_op F[] = {AB_CANCEL, AB_CLALL, AB_CLPGM, AB_SST, AB_BST, AB_RS, AB_EQN, AB_PRGM, AB_KBKSP,
                              AB_MODEL, AB_XEQ, AB_GTO, AB_SOLVE, AB_INTEG, AB_EQTOP, AB_ENTER, AB_K1, AB_K4,
                              AB_K0, AB_INV, AB_RTN, AB_LBL, AB_INPUT, AB_MUL, AB_SUB, AB_RCL, AB_KEQ, AB_KLEFT,
                              AB_KRIGHT};
    ab_op op;
    int arg = 0;
    if (below(2)) {
        op = F[below(sizeof F / sizeof F[0])];
    } else {
        op = (ab_op)below(AB_KREG + 1);
    }
    switch (op) {
    case AB_MODEL: arg = (int[]){33, 35, AB_MODEL_STU}[below(3)]; break;
    case AB_XEQ: arg = below(3) ? (int)below(3) * 1000 : AB_TGT_EQN; break;
    case AB_GTO: case AB_GTOPOS: arg = (int)below(3) * 1000 + (int)below(4); break;
    case AB_LBL: case AB_FN: arg = (int)below(3); break;
    case AB_STO: case AB_RCL: case AB_STOADD: case AB_STOSUB: case AB_STOMUL: case AB_STODIV:
    case AB_RCLADD: case AB_RCLSUB: case AB_RCLMUL: case AB_RCLDIV: case AB_XVAR: case AB_VIEW:
    case AB_INPUT: case AB_ISG: case AB_DSE: case AB_SOLVE: case AB_INTEG: arg = AB_VAR_A + (int)(below(2) ? 23 : below(27)); break;
    case AB_SF: case AB_CF: case AB_FS: case AB_TEST: arg = (int)below(12); break;
    case AB_SETFIX: case AB_SETSCI: case AB_SETENG: arg = (int)below(AB_FMT_N_MAX + 1); break;
    case AB_SUF: arg = (int[]){2, 8, 10, 16}[below(4)]; break;
    case AB_KREG: arg = (int)below(4); break;
    case AB_ENTRYM: arg = (int)below(2); break;
    case AB_CONST: arg = 0; break;
    default: break;
    }
    *op_out = (int)op, *arg_out = arg;
}

int main(int argc, char **argv)
{
    long runs = argc > 1 ? atol(argv[1]) : 1000, keys = argc > 2 ? atol(argv[2]) : 40;
    static ab_calc c;
    rng = ((argc > 3 ? strtoull(argv[3], NULL, 0) : 1) * 0x9E3779B97F4A7C15ull) | 1;
    for (long r = 0; r < runs; r++) {
        int s = (int)below(21);
        start(&c, s);
        for (long k = 0; k < keys; k++) {
            int op, arg;
            char x[64];
            key(&op, &arg);
            c.budget = 2000;
            abn_status st = ab_do_arg(&c, (ab_op)op, arg);
            for (int n = 0; c.stop == AB_STOP_SLICE && n < 50; n++) ab_continue(&c);
            if (c.x.kind == AB_REAL) abn_to_text(&c.x.re, x, sizeof x);
            else snprintf(x, sizeof x, "kind%d", (int)c.x.kind);
            printf("%ld %ld s%d %d:%d st%d x%s stop%d pend%d cur%d n%d m%d stu%d alg%d eqm%d typ%d prgm%d pc%d len%d msg%d\n",
                   r, k, s, op, arg, (int)st, x, (int)c.stop, c.eqn_pending, c.eqn_cur, c.eqn_count, ab_mode35(&c),
                   c.stu, c.alg, c.eqn_mode, c.eqn_typing, c.prgm, c.pc, c.prog_len, c.msg);
        }
    }
    return 0;
}
