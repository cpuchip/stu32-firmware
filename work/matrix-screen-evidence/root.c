/* Draws texts with the firmware's own textbook code (tb_parse, tb_fit, tb_draw), one under another, and writes the frame
   as raw bytes (ls027_frame, 240 rows of 50) on stdout; root-png.py makes it a PNG. Built with tbook_test's sources
   (make -n build/tbook_test) and this file in place of tests/tbook_test.c. Usage: root MAXW TEXT [MAXW TEXT ...] */
#include <stdio.h>
#include <string.h>
#include "ls027.h"
#include "screen.h"
#include "tbook.h"
static ls027_frame f;
int main(int argc, char **argv)
{
    screen_clear(&f);
    int top = 4;
    for (int i = 1; i + 1 < argc; i += 2) {
        static tb_tree t;
        memset(&t, 0, sizeof t);
        int maxw = 0; sscanf(argv[i], "%d", &maxw);
        if (tb_parse(&t, argv[i + 1]) != 0) { fprintf(stderr, "parse %s: err %d\n", argv[i + 1], t.err); return 1; }
        int s = tb_fit(&t, maxw, 182);
        int h = t.n[t.root].h;
        fprintf(stderr, "%s: scale %d, %dx%d\n", argv[i + 1], s, t.n[t.root].w, h);
        tb_draw(&t, &f, 10, top, 236, 0);
        top += h + 10;
    }
    fwrite(&f, sizeof f, 1, stdout);
    return 0;
}
