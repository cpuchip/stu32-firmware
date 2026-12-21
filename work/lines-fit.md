# T415's seam: screen_lines_fit, every line as the frame fits it

**From:** primer's question (#26771) and abacus's ruling, option B with no interim port (#26772): the web calc cuts a
line past 31 cells as the device does by calling the firmware's own fit through the wasm, not a port of fit_line.
**Scope:** A322's "Match the device". No screen text, look or device behaviour changes.

## The seam

`int screen_lines_fit(const ab_calc *c, const screen_ui *ui, ls027_frame *f, screen_fit out[4])` (firmware/screen.h):
- **What it gives:** screen_x_fit for every line the frame draws as a line. out[0..3] are X, Y, Z and T, each by its
  place, meaning compose's own lines. In STU's ALG, Y's place is the entry line; in a table the rows; in SHOW the
  halves.
- **How it fills them:** each is filled by the same hook in draw_line_lead, from the same fit_line call the frame
  draws with. So the window, its ellipses, the cursor's window, ≈'s lead and ∫'s +C tail come out as drawn, and the
  indirect tokens' cells as ⟮I⟯ (⟮i⟯ in STU's case), as screen_x_fit already wrote them.
- **Not drawn as a line** (2D, the steps view's page, a level STU's page doesn't draw): scale 0.
- **An empty line drawn** (Equation mode's Y, Z and T): its scale and 0 cells.
- **The return:** the lines drawn as bits: 1 X, 2 Y, 4 Z, 8 T.

**screen_x_fit is now its X case,** through one function (lines_fit) with a mask of the lines asked for. That keeps
screen_x_fit's single screen_fit enough for it, with no four-line buffer (SCREEN_TEXT_MAX is 1,024 B a line) in static
RAM or on a stack. The hook compares a line against compose's four only while a caller is asking; on the device nobody
asks, so the drawing path is the same apart from that one pointer test.

**The tail is X's only.** l->tail is set in one place, the shown equation's ∫ answer on X's line (screen.c, tail = 3).
No Y, Z or T line ever carries one, so the +C case is tested on X (L06).

## Tests: tests/lines-fit-soroban.txt (in make test)

- **New expectations** (tests/vectors.c): %YDRAW, %ZDRAW and %TDRAW are each line in %XDRAW's form. %LINESDRAWN is the
  bits as XYZT, with - for a line not drawn.
- **The X cross-check:** every %XDRAW in make test now also checks screen_lines_fit's X against screen_x_fit's (71
  lines across 9 files).
- **8 vectors, 38 expectations.** The cuts were counted by hand in the file's header:
  - L01, L02: Y, Z and T holding long expressions (EQDROP) on STU's page and on the 35's screen. One token straddles the
    cut and goes whole; one cut falls just after a token, and nothing is dropped.
  - L03: ALG's typed line in Y's place, its cursor's window, the leading ellipsis taking the rest of a token; Z and T
    not drawn.
  - L04: the 35's stack, whole.
  - L05: STU's page with T not drawn.
  - L06: ∫'s +C kept past the cut on X.
  - L07: the 2D view, no line drawn.
  - L08: Equation mode's empty Y, Z and T.

## Falsified

- **The plant** (plant.txt, plant-run.txt): every expectation in the file prefixed with a wrong letter: 38 of 38 FAIL.
- **Six mutants of the seam** (mutants.py, mutants-run.txt): each was built and run on the new file and every file with
  %XDRAW, and all six were killed. screen.c was restored from a copy after each, and its hash checked.

| mutant | FAIL lines |
|---|---:|
| M1, fit_slot swaps Y and Z | 22 |
| M2, screen_lines_fit asks for Y, Z, T only | 60 |
| M3, every line asked counted as drawn | 10 |
| M4, no clearing before the render | 20 |
| M5, the mask read at the wrong bit | 76 |
| M6, T never matched | 18 |

  - **M2 exercises the X cross-check:** unit 104's E01 and E02 failed with "screen_lines_fit's X differs" (read
    directly, not inferred from the count).

## The gates (basecamp's grant for T415)

**Each gate at 5459e62, one at a time behind the load and memory gate** (gates-times.txt):

1. **make test** (make-test.txt): rc 0, 0 FAIL lines. The new file is 8/8 and 38/38. screen_test: 9,975/9,975 checks,
   89/89 frames match, so no pixel of any pinned frame moved.
2. **make clang-check:** rc 0, 81 files, 0 failing, and the control refused.
3. **D68,** `scripts/resources.py static 3ce44ca 5459e62` (d68.txt):

   | | flash | DIRAM | internal-RAM symbols |
   |---|---:|---:|---|
   | stand-in | +64 B | +0 | fit_want +1 B |
   | Rev A | +80 B | +8 B | fit_want +1 B |

   - IRAM and calc_task's frame are +0 on both.
   - Rev A's other 7 B of DIRAM are probably alignment around fit_want; no other symbol there changed, but I haven't
     read the section to confirm it.
   - Every other moved section is in an object identical in both builds, which is relaxation.
4. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-5459e62.bin
   2,514,320 B (+80).
5. **The P4 panel** (p4panel-build.txt): rc 0, only the two known getpwuid warnings.

**Peaks:**
- **Containers:** 991.8 MiB (container-samples.txt).
- **Host:** my first RSS sampler was given the wrong session id. It found the shell that launched the gates, because
  that shell's command line held the script's name. So the host peak was re-measured on a second make test, whose run
  wrote its own session id (make-test-2.txt, make-test-2-rss.txt): 445.4 MiB, rc 0 and 0 FAIL again (04:18:10-04:21:49Z).

**No board run.** On the device nobody calls the seam, so draw_line_lead's path differs only by the test of
fit_seen; the frames above are the screen's check.

## abacus's review (#26782)

**Passed at 5459e62.** primer moves the web calc's pin to faa41b7 and builds the page on screen_lines_fit. abacus read
the code and recounted by hand; it did not rerun the gates.
- **The mask and slots:** draw_line_lead fills only the slots asked for. fit_slot matches compose's four lines by
  address, and screen_x_fit touches only out[0], its return unchanged.
- **The hook's reach:** every draw_line call reaches it. 2D X and the steps view's rows don't, as the header says.
- **The cuts:** L01's cuts and L06's tail recount at room 31; the mutants cover the slot map, the mask, the clear, the
  drawn bits and T. The finding that the tail is X's only stands.
- **A note for the page, not a defect:** in the steps view T is the status line, drawn through draw_line, so it reports
  as drawn at scale 2 while X's rows report scale 0. The page should key the steps view off its own state, not off
  which lines are drawn.
