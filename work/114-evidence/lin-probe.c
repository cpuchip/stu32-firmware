#include "calc.h"
#include "lin.h"
#include <stdio.h>
static void one(const char *w, int n, const char *const *t)
{
    abn coef[12], out[3];
    for (int i = 0; i < n * (n + 1); i++) abn_from_text(&coef[i], t[i]);
    abn_round_clear();
    abn_status st = lin_solve(n, coef, out);
    char b[3][64];
    for (int i = 0; i < n; i++) abn_to_text(&out[i], b[i], sizeof b[i]);
    printf("%s: st %d, rounded seen %d: %s %s %s\n", w, st, abn_round_seen(), b[0], b[1], n == 3 ? b[2] : "");
}
int main(void)
{
    static ab_calc c; ab_init(&c);   /* (the arena) */
    one("x+y=45, x-y=-29 (8, 37)", 2, (const char *const[]){"1", "1", "45", "1", "-1", "-29"});
    one("3x=1, 3y=2 (1/3, 2/3)", 2, (const char *const[]){"3", "0", "1", "0", "3", "2"});
    one("0.1x+0.2y=0.5, x=1 (1, 2)", 2, (const char *const[]){"0.1", "0.2", "0.5", "1", "0", "1"});
    one("3x3 (1, 2, 3)", 3, (const char *const[]){"2", "1", "1", "7", "1", "3", "2", "13", "1", "0", "0", "1"});
    one("3x3 with 7ths", 3, (const char *const[]){"7", "0", "0", "1", "0", "1", "0", "2", "0", "0", "1", "3"});
}
