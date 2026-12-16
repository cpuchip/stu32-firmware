/* throwaway (unit 114 prototype): the same keys by hand and as a program must leave the same bits */
#include "calc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long rng = 88172645463325252ull;
static unsigned next(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (unsigned)rng; }
static unsigned below(unsigned n) { return next() % n; }
typedef struct { int op, arg; } key;
static const int OPS[] = {AB_ADD, AB_SUB, AB_MUL, AB_DIV, AB_SQ, AB_SQRT, AB_INV, AB_ENTER, AB_RDN, AB_XY,
    AB_SIGMAPLUS, AB_LASTX, AB_PI, AB_SIN, AB_LN, AB_EXP, AB_POW, AB_XROOT, AB_IP, AB_FP, AB_ABS, AB_PCT,
    AB_CLX, AB_NSUM, AB_XBAR, AB_SUMX, AB_TOPOL, AB_TOREC, AB_ERF, AB_FACT, AB_IDIV, AB_RMDR, AB_SX};
static int gen(key *k, int n)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        unsigned r = below(10);
        if (r < 3) {                          /* a number: 1-3 digits, maybe a point */
            int d = 1 + below(3);
            for (int j = 0; j < d; j++) k[m++] = (key){AB_K0 + (int)below(10), 0};
            if (below(3) == 0) { k[m++] = (key){AB_KPOINT, 0}; k[m++] = (key){AB_K0 + (int)below(10), 0}; }
            k[m++] = (key){AB_ENTER, 0};
        } else if (r < 5) {
            k[m++] = (key){below(2) ? AB_STO : AB_RCL, AB_VAR_A + (int)below(3)};
        } else {
            k[m++] = (key){OPS[below(sizeof OPS / sizeof OPS[0])], 0};
        }
    }
    return m;
}
static int bits(const ab_calc *c, char *o)
{
    return sprintf(o, "x%d y%d z%d t%d L%d A%d B%d C%d s%02x", c->x.rounded, c->y.rounded, c->z.rounded, c->t.rounded,
                   c->lastx.rounded, c->var[0].rounded, c->var[1].rounded, c->var[2].rounded, c->stat_rnd);
}
static bool same_vals(const ab_calc *a, const ab_calc *b)
{
    const ab_val *u[] = {&a->x, &a->y, &a->z, &a->t, &a->lastx, &a->var[0], &a->var[1], &a->var[2]};
    const ab_val *v[] = {&b->x, &b->y, &b->z, &b->t, &b->lastx, &b->var[0], &b->var[1], &b->var[2]};
    for (int i = 0; i < 8; i++)
        if (u[i]->kind != v[i]->kind || memcmp(&u[i]->re, &v[i]->re, sizeof u[i]->re)) return false;
    return memcmp(a->stat, b->stat, sizeof a->stat) == 0;
}
int main(int argc, char **argv)
{
    long runs = argc > 1 ? atol(argv[1]) : 1000;
    if (argc > 2) rng = strtoull(argv[2], NULL, 0) * 0x9E3779B97F4A7C15ull | 1;
    static ab_calc a, b;
    static const int M[3] = {33, 35, AB_MODEL_STU};
    long cmp = 0, valdiff = 0, err = 0, bad = 0;
    for (long r = 0; r < runs; r++) {
        key k[400];
        int n = gen(k, 2 + (int)below(25)), mo = M[below(3)];
        ab_init(&a); ab_do_arg(&a, AB_MODEL, mo); ab_do(&a, AB_RAD);
        ab_init(&b); ab_do_arg(&b, AB_MODEL, mo); ab_do(&b, AB_RAD);
        bool e = false;
        for (int i = 0; i < n; i++) if (ab_do_arg(&a, (ab_op)k[i].op, k[i].arg) != ABN_OK) { e = true; break; }
        ab_do(&b, AB_PRGM); ab_do_arg(&b, AB_LBL, 0);
        for (int i = 0; i < n; i++) ab_do_arg(&b, (ab_op)k[i].op, k[i].arg);
        ab_do(&b, AB_RTN); ab_do(&b, AB_PRGM);
        b.budget = 100000;
        abn_status sb = ab_do_arg(&b, AB_XEQ, 0);
        if (e || sb != ABN_OK) { err++; continue; }
        if (!same_vals(&a, &b)) { valdiff++; continue; }
        cmp++;
        char ba[96], bb[96];
        bits(&a, ba), bits(&b, bb);
        if (strcmp(ba, bb)) {
            if (bad++ < 6) {
                printf("DIFF mode %d: hand %s | prog %s\n  keys:", mo, ba, bb);
                for (int i = 0; i < n; i++) printf(" %d:%d", k[i].op, k[i].arg);
                printf("\n");
            }
        }
    }
    printf("markfuzz: %ld runs; compared %ld (values equal), %ld values differ, %ld errored; bits differ in %ld\n", runs, cmp, valdiff, err, bad);
    return bad != 0;
}
