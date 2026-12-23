/* frames: the report drawn on the real screen, a PNG for each case. Usage: frames OUTDIR */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "calc.h"
#include "screen.h"
#include "ls027.h"
#include "state.h"
#include "pngdump.inc"
int main(int argc, char **argv)
{
    if (argc < 2) return 1;
    static ab_calc c; static ls027_frame f; char path[512], row[AB_EQN_LEN];
    static const struct { const char *name, *eq; int var, bst, sst, enter; } T[] = {
        {"1-status", "EXP(X)=2", 'X', 0, 0, 0}, {"2-family", "EXP(X)=2", 'X', 0, 1, 0}, {"3-k-integer", "EXP(X)=2", 'X', 1, 0, 0},
        {"4-two-families", "EXP(2×X)+EXP(X)+1=0", 'X', 1, 0, 0}, {"5-long-row", "ALOG(2×X)-2×ALOG(X)+3=0", 'X', 0, 1, 0},
        {"6-long-all", "ALOG(2×X)-2×ALOG(X)+3=0", 'X', 1, 0, 0}, {"7-partial", "(EXP(X)-2)×(X^4+1)=0", 'X', 1, 0, 0},
        {"8-n-integer", "EXP(K)=2", 'K', 1, 0, 0}, {"9-copied", "EXP(X)=2", 'X', 0, 1, 1},
        {"10-long-copied", "ALOG(2×X)-2×ALOG(X)+3=0", 'X', 0, 1, 1}};
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) {
        screen_ui ui; screen_ui_default(&ui);
        ab_init(&c); ab_do_arg(&c, AB_MODEL, AB_MODEL_STU); ab_do(&c, AB_RAD); ab_do(&c, AB_CASCPLX);
        if (ab_eqn_add(&c, T[i].eq) != ABN_OK) puts("eqn_add failed");
        abn_status st = ab_do_arg(&c, AB_CASSOLVE, T[i].var - 'A');
        for (int k = 0; k < T[i].sst; k++) ab_do(&c, AB_SST);
        for (int k = 0; k < T[i].bst; k++) ab_do(&c, AB_BST);
        if (T[i].enter) ab_do(&c, AB_ENTER);
        screen_render(&c, &ui, &f);
        snprintf(path, sizeof path, "%s/%s.png", argv[1], T[i].name); write_png(path, &f);
        printf("%s: st %d, %s", T[i].name, (int)st, ab_cas_report(&c) ? ab_cas_report(&c) : "-");
        for (int r = 0; ab_cas_report(&c) && ab_cas_row(&c, r, row, sizeof row); r++) printf("%s[%s]", r ? " " : "\n   rows: ", row);
        static screen_fit four[4]; static ls027_frame g; screen_lines_fit(&c, &ui, &g, four);
        for (int l = 3; l >= 0; l--) printf("\n   %c %d:%s", "XYZT"[l], four[l].scale, four[l].text);
        puts("");
    }
    return 0;
}
