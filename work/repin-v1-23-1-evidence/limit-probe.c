/* soroban's probe for the 1.23.1 repin: CAS 058's limit rows through casim_run, linked as the firmware links casim.o,
   at the firmware's 16,384 B arena; the firmware has no key for CASIM_LIMIT, so this is the only way in */
#include <stdio.h>
#include <string.h>
#include "casim.h"
static unsigned char arena[16384] __attribute__((aligned(8)));
static void run(const char *e, const char *pt) {
    char out[256] = "";
    casim_req rq = {.op = CASIM_LIMIT, .eqn = e, .model = 0, .var = 'X' - 'A', .repl = pt, .angle = CASIM_RAD, .repl2 = ""};
    casim_status s = casim_run(&rq, out, sizeof out, arena, sizeof arena);
    printf("%s %d [%s] %.40s... at %s\n", casim_version(), (int)s,
           s == CASIM_NO_ROOM ? "NO_ROOM" : s == CASIM_UNDECIDED ? "UNDECIDED" : out, e, pt);
}
int main(void) {
    char cf[512] = "", sq[512] = "";
    for (int i = 0; i < 21; i++) strcat(cf, "1÷(2+");
    strcat(cf, "X"); for (int i = 0; i < 21; i++) strcat(cf, ")");
    for (int i = 0; i < 21; i++) strcat(sq, "SQRT(1+");
    strcat(sq, "(X^2)"); for (int i = 0; i < 21; i++) strcat(sq, ")");
    run(cf, "π÷2");
    run(sq, "π÷2");
    run("SIN(X)÷X", "0");      /* the control: an ordinary limit answers on both */
    return 0;
}
