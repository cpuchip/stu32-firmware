# Unit 109 (T391): no ≈ on an exact answer from Casimir; VER 0.110

**From:** abacus #24638 (the ruling and its three conditions), #24642 (the hidden set; no key reaches DECIMAL_FORM, so
plant one), #24647 (an equation finished from its prompt), #24667 (DONE makes a row; SIMP that only opens a view makes
none). The card is Michael's exact-mark rule: ≈ before X only when it is not exact. tutor found the fault (#24637).
Tests: tests/109-soroban.txt (51 lines), tests/109-decimal.txt (15 lines, on build/vectors-dec). Evidence: work/t391-evidence/.

## The rule, as built

A CAS answer that becomes a value has a rounded bit, like any other op's (unit 096). That covers a number, a matrix or
an expression from the matrix keys, from SIMP or EXPND on X, or from ENTER or EVAL out of SOLVE's report, EIGEN's report
or EIGVC's pages. It's exact only when all three hold:
1. **No operand it came from was rounded.** For the keys, the levels the op reads (mark_end's `in`, as for any tracked
   op). For a report or the pages, the X they were worked from, as it was when they opened: cas_report_open takes it
   as `rnd` (cas_rep_rnd), and eig_open as step_src_rnd. From the list it's the list's text, which carries no bit.
2. **casim's status was OK, not DECIMAL_FORM.** cas_decimal() replaces the five sites that turned DECIMAL_FORM into
   OK. It still turns it into OK, notes the rounding flag (abn_round_note) and tells the caller. A report keeps it in
   cas_rep_rnd, EDIT in mat_rnd, and each EIGVC page in step_dec.
3. **Reading the text into the 34-digit number, or EVAL's arithmetic, rounded nothing:** the engine's flag, as before.

So mark_tracked now names CASSIMP, CASEXP and the ten matrix ops that make a value. 096's ruling (b) is withdrawn (its
record struck in place). Untouched: the numeric SOLVE, ∫, programs, the statistics.

**Found in the build, each the same mark:**
- **A copied row lost its bit.** ab_rows_peek decoded the value without the row's rounded flag, so COPY and ROWSTO of
  a rounded row gave an exact X or letter (C01, C02). That was a false exact since 093.
- **A CAS verb on a selected row** read X's bit before the copy, not the copy's. Now sel_key notes the copy's bit
  (mark_sel) for the verb (C03, C04).
- **ENTER on EIGVC's eigenvalue page** changes nothing, but marked X rounded. Now the report's ENTER and EVAL mark X
  only when the key took a value and closed the view (C05, C06).
- **DONE after EDIT of a rounded matrix** gave an exact matrix (D07 fails on 2454e31 and 48f4fc4). Now EDIT keeps the
  matrix's bit (mat_rnd) and DONE carries it.

## An equation finished from its prompt (#24647)

R/S at a keyboard equation's prompt (ENTER's or XEQ's evaluation, eqn_pending 1 or 2, not in a run) stores X into the
letter with its bit. It then prompts again or evaluates (eqn_step). eqn_step already marks the value by its own
arithmetic and the letters it read (eqn.c notes a rounded letter). mark_end then made every level rounded as at a run's
end; now it skips that for this R/S. The whole evaluation happens inside the R/S key, after its flag was cleared, so
nothing computed earlier is lost. SOLVE's prompts (3), ∫'s (4), the linear solver's and a program's INPUT stay
rounded (E10). abacus's five must-stay cases are E05-E09.

## DONE's row and the view-opening SIMP (#24667)

- **DONE makes a row,** as a typed number's entry ending does (work/worksheet-1-rows.md R3), through
  ab_rows_matrix. NEW's is a NUM row with the matrix as its value, no link and no name drawn. EDIT's is named EDIT
  (core/list.c) and linked to the row of the matrix it opened (mat_src). A number being typed when NEW is pressed
  already made its row first (D04). A save and a load keep both (D03).
- **SIMP or EXPND that only opens a view makes no row.** That's a typed EIGENVECTORS( or EIGENVALUES( in X, which
  opens the pages or the report and leaves X as it was. EIGVC's and EIGEN's own keys made none. The row key notes
  whether a view was open when the key began (rowctx.view0). SOLVE's report from X made no row already (V04). X's bit
  is left as it was (V05).

## DECIMAL_FORM, planted (#24642)

No short key sequence reaches it (abacus's search; mine, SIMP of 1÷3^60, sums of fractions past 2^62, and a 40-digit
sum, gave none either). build/vectors-dec is the vectors runner compiled with -DAB_TEST_DECIMAL. On it cas_decimal,
and step_page_cs for EIGVC's pages, take every OK answer as DECIMAL_FORM. tests/109-decimal.txt runs there: 13 answers
that tests/109-soroban.txt reads exact must read rounded, with their values unchanged. Two controls stay exact: N01, a
typed 5 with no casim, and F14, the list's SIMP, which leaves X alone. On the real build the same file fails F01-F13.

## Lines that changed, each with its reason in its description

- 096-soroban U05 (SIMP's 14) and R01 (SOLVE's ENTER of -2): R -> E. R02 stays R: its root is (1+√5)÷4.
- 100-soroban I02, I03, I04: INFO's ", ROUNDED" gone for SIMP's, EXPND's and SOLVE's rows.
- 108-soroban R14, R17: the pages' row is serial 2, not 3 (the SIMP row is gone).
- hmark-abacus M13: R -> E, amended here on abacus's ruling (#24638 said abacus would amend it; make test needs it
  at this sha). abacus to confirm or replace.

## Shown failing, and falsified

- **On 2454e31 and on 48f4fc4** (u109-fails-before.txt): A1-A12, C01, C02, C04, C05, D01-D05, D07, E02-E04, E11,
  K7b, V01-V03 and V05 fail on both. The K lines (must stay rounded) pass there, as they must.
- **Mutations** (u109-falsify.txt, scratchpad/ms/mut109.py), each one mechanism removed:
  - a, cas_decimal notes nothing: F01-F06, F12 fail.
  - b, the prompt's R/S is a run again: E02-E04, E11 fail.
  - c, the row's bit is dropped: C01-C03 fail.
  - d, no view guard: C06 fails.
  - e, DONE ignores EDIT's bit: D07 fails.
  - f, no DONE row: D01-D05 fail.
  - g, the report ignores its X: K3 fails.

  Each was restored to green. (The first run's "restored" line read a stale build: the restore moved the backup in
  with its older time, so make kept the last mutant. The script now touches the file.)

## One more file that moved: the stand-in's cas088 frame

device/standin/cas088.txt's ENTER frame drew ≈ before the root 3 copied out of SOLVE's report (096's ruling (b)). Now
it draws none. A throwaway copy of the replay wrote each frame on 6725557 and on this tree. Frames 0-2 are identical,
and frame 3 differs only in the ≈'s pixels (u109-cas088-frame.txt). Its CRC is now 23D28F2E, was 64939EE0. It was
replayed on the host; the script was not rerun on the board.

## make test

u109-make-test.txt: rc 0, 23,185/23,185 vectors and 63,139/63,139 expectations. Against unit 108's run only these
moved: the version line, tests/108's expectations (84 -> 86: R14 and R17 now also check %ROWS), the two 109 files,
and the device check's time (1.2 -> 1.3 s). 0 ignored errors. (The first run stopped at standin_replay on cas088's
frame, above.)

## D68, clang-check, casim-build

**D68,** `scripts/resources.py static 6725557 30e3437` (u109-d68.txt): unit 109 alone, against 0.109's code.

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,482,896 -> 2,484,064 (+1,168) | +0 | +0 | +0 |
| Rev A | 2,412,128 -> 2,413,376 (+1,248) | +0 | +0 | +0 |

- No internal-RAM symbol changed. The new fields (cas_rep_rnd, step_src_rnd, step_dec, mat_rnd, mat_src, mark_sel,
  rowctx.view0) are in ab_calc, which is PSRAM on both boards.
- **40 sections moved outside the changed sources** (u109-d68-moved-full.txt, the uncut list; stand-in 4, Rev A 36):
  - **36 have identical objects, and all are relaxation** (u109-relax.txt): stand-in 3 of 3, Rev A 33 of 33, no
    library pool.
  - **3 have changed objects,** each a literal pool in a file this unit didn't touch: state.c's sec_rows (stand-in),
    screen.c's draw_mated and screen_page_window (Rev A). They read ab_calc's fields, and calc.h's new fields move
    those fields' offsets, which Xtensa code loads from its literal pool.
- **The control** (u109-relax-plant.txt): .literal.ab_state_load's size before relaxing, planted 4 B larger in a copy
  of Rev A's map, reads NOT relaxation, 32 of 33. Only it does.
- **clang-check** (u109-clang-check.txt): 76 files, 0 failing, the control refused.
- **casim-build** (u109-casim-build.txt): casim 21de0a5 against core 30e3437, its binary, libcore.a (no AB_CASIM) and
  21 developer test binaries.
- **The containers** (u109-container-peak.txt): 5 through the shim, 28 samples, summed peak 908.6 MiB, none left.
- **Not run: the board.** cas088's script changed only its expected CRC, which the host replay checks.

## After abacus's read (#24685): a prompt's X carries the prompted letter's bit

**The fault, a false exact:** a rounded letter kept at an equation's prompt (no value typed) read exact. The key that
brings a prompt up (XEQ, ENTER or SOLVE on an equation, R/S to the next letter, a program stopping at INPUT) puts the
letter's value in X. Then that key's own mark took over: the evaluation's flag on the equation route, a run's end, a
solver's. R/S stored the wrong bit back into the letter, and the answer read exact (STU 3 INV IP 2 + STO:X CLX EQ:4×X
XEQ RS: 8, E). On 2454e31 the bit was lost the same way, but the run's-end mark made the answer rounded, hiding it.
- The other direction, also measured: an exact letter at SOLVE's or INPUT's prompt came back rounded after an R/S with
  nothing typed. That's a false ≈ (G12, G15).
- **Now** mark_end, after the key's own mark, gives X the prompted letter's bit when this key brought the prompt up
  (no prompt before it, or R/S). A key typed at a prompt marks X as any key does: E07, the rounded 2 worked out at the
  prompt, stays R.
- **Tests:** G01-G15 cover both directions, the first and the second letter of two, ENTER for XEQ, INPUT and SOLVE.
  Which fail where: u109b-fails-before.txt.
- **Mutation h** (u109-falsify.txt): the override removed fails G01-G06, G12, G14 and G15, exactly the lines that fail
  on f3fcb3e. Restored, all pass.
- **make test** (u109b-make-test.txt): rc 0, 23,200/23,200 vectors and 63,161/63,161 expectations; only the 109 file
  moved, and the device check's time. clang-check (u109b-clang-check.txt): 76 files, 0 failing.
- **No calc field added.** mark_pre, on ab_do_arg's stack, gained a bool (prompt0). It is 176 B before and after on the
  host, because the fourth bool sits in the padding after the other three. D68 was not rerun, as abacus allowed for a
  fix that adds no field.

**Recorded, not changed (abacus #24685):** the equation list holds text and no bit. So a rounded matrix or number sent
there with →EQN comes back exact when it's brought back or worked from the list. 096 already had that for numbers;
with unit 109 it now reaches DET, SOLVE and the other CAS keys worked from the list.

## The board run (abacus #24693)

At 0.110 (5545ec7), device/standin/run.sh built, flashed and ran cas088.txt on the stand-in, under a chillacks lease
(released) and through my docker shim (u109-board-run.txt).
- **19 of 19 checks pass, and the control fails, as it must.**
- **The ENTER frame is 23D28F2E on the board,** the replay's CRC. The root copied out of SOLVE's report draws no ≈.
- **The calc task's stack is never below 24,484 B free** (the script's minimum is 8,188).
- **The script's version line** still read unit 088's `expect ver=0.88`. On the board that's a substring check, so it
  would have failed against ver=0.110. The run used a copy with that one line made 0.110, and the script now reads
  0.110 too. The host replay ignores the line.
- **matrix371.txt on the board at 0.110** (abacus #24706; u109-board-run-matrix371.txt). The matrix screen last ran
  on a board at 7c28c86. Built from 788b2b4, whose firmware sources are 5545ec7's.
  - **18 of 18 checks pass, and the control fails, as it must.**
  - **All five frame CRCs are unchanged from 7c28c86:** BE9F37E1, FD53EF9E, A37B8CD8, BC7550E3 and B43A69B3. The
    script has no `expect ver=` line.
  - **The lowest stack-free is 26,404 B** (26,212 at 7c28c86), over 9 readings.

# Unit 110 (T392, VER 0.111): LASTx's bit, →POL's and →REC's parts, ERF 0

tutor #24717 found it; abacus #24720 ruled it a fault, with its own firmware after 0.110.

**LASTx** was missing from mark_tracked's list. The value LASTx holds kept its bit (mark_end reads it as o.src LASTX),
but an untracked op's result is always rounded, so LASTx brought back every value rounded (since 096). AB_LASTX is now
tracked.

**→POL, →REC and ARG** make each part with one rounding flag for both, so the flag can't say which part rounded. Each
part is decided by its own check, which can only prove exactness:
- **→POL's radius:** exact only when r·r, x·x and y·y are exact and x·x + y·y equals r·r exactly (the back-check a root
  uses). 4 ENTER 3 →POL: 5, exact; 1 ENTER 1 →POL: √2, rounded.
- **An angle (→POL's, ARG's):** exact only where fn_topol answers an exact constant, the rule ATAN's exact angles follow.
  That's 0 on the positive axis (or at the origin) in any mode, and in degrees and grads an axis or a diagonal. Every
  angle in radians other than 0 is rounded.
- **→REC's part:** exact only on an angle of exactly 0, a whole number of quarter turns in degrees or grads, or in
  degrees a whole number of 30s where the factor is ±1/2 and twice the part is ±r exactly. "Whole" is proved by
  multiplying back, so an angle within half an ulp of 90 doesn't count (R12).
- **A rounded input makes both parts rounded,** as for any op.

**ERF 0 and ERFC 0** are exact (0 and 1), a one-line case. Every other ERF stays rounded: it isn't tracked.

**Tests:** tests/110-soroban.txt, 35 lines. On 5545ec7, 21 lines fail (u110-fails-before.txt): every exact
expectation, and no rounded one, so the old build gave no false exact here.

**Mutants** (u110-falsify.txt), each making a rounded result read exact. All nine are caught:
- a, LASTx's own bit: L2, L5;
- b0, the radius check dropped whole: P2, P3;
- b, only the radius's last compare dropped: P9-P12;
- c, radians read as degrees: P3, A3;
- d, →REC's half not read back: R13 (r = 9.999…9, 34 digits, whose half needs 35);
- e, whole_of's back-multiply: R12;
- f, ERF's zero test: E3;
- g, →POL's and →REC's rounded input: P8;
- h, ARG's rounded input: A4.

**Corrected (abacus #24742): b was first recorded here as a survivor, with the reasoning that no input reaches it. That
was wrong.** Sides of 17 digits can make x·x + y·y = r·r plus one unit in the 34th digit. Then every square and the sum
are exact and the root rounds to r, so the compare is load-bearing. abacus's four inputs are P9-P12. They read R on
7c45910 and E with the compare dropped. My argument stopped at "about half an ulp" without trying an input; abacus
tried one. d was also first caught by nothing, and R13 was added for it.

**√ and the other roots, checked for the same gap:** S1-S4, on the same 17-digit r with a base one unit in the 34th
digit above r·r.
- √ has no back-check. It is marked by the engine's own rounding flag, and S1 reads R.
- XROOT and POW 0.5 use root_exact. Its compare is already caught by 096's K08b (1.000…001 XROOT 2 rounds to 1). On
  that mutant S2 and S3 read E too.
- S4: the exact square gives an exact root both ways.

**Checks:**
- make test (u110-make-test.txt): rc 0, 23,235/23,235 vectors, 63,247/63,247 expectations.
- clang-check (u110-clang-check.txt): 76 files, 0 failing.
- **D68** (u110-d68.txt, `resources.py static 5545ec7 7c45910`): flash +1,776 B on the stand-in and +1,760 on Rev A.
  Internal RAM, IRAM code and calc_task's frame are +0. The moved lines in objects marked "object identical" (libbid,
  casim) are literal pools shifting, as in units 108 and 109. relax.py was not rerun for this unit.

## The statistics: what tracking would take (abacus #24720 asked; not built)

Today 1, 2, 3 Σ+ gives Σx 6, Σx² 14, mean 2 and s 1, all rounded. The design's rule is that a value whose path isn't
tracked is rounded, and nothing tracks rounding through the sums.
- **A bit per register:** six bits (n, Σx, Σy, Σx², Σy², Σxy) in one byte of ab_calc.
  - Σ+ sets a register's bit when X or Y is rounded, or when that register's own add or fma rounds (st_accumulate makes
    six roundings, each read on its own), or when it clamps at the largest number.
  - n is a count and stays exact.
- **The bits are state, not the mark.** mark_end runs only for a key. Σ+ inside a program must set them too, and a
  program's values carry no bit, so there Σ+ would set every bit.
- **Σ− adds to the bits and never clears them.** Removing a pair can't prove that an earlier rounding cancelled, so a
  register stays rounded until CLΣ. CLΣ clears all six bits.
- **A register written through (I) or (J)** takes X's bit. Reading one is already rounded (an indirect register keeps no
  mark).
- **Results:** each statistic is rounded when a register it reads is rounded or its own final rounding (xnum, one
  rounding) noted one. x̄ reads n and Σx; s reads n, Σx and Σx²; r, m and b read all five sums; x̂ and ŷ also read X's
  bit. Recalling Σx and the others gives that register's bit.
  - s's root needs checking in the build. If st_sdev's root doesn't note rounding only when it is inexact, it needs a
    back-check like √'s.
- **The saved image** needs a new tag, as T_ROUNDED had (090's proof). T_ROUNDED's reader requires an exact length, and
  an older build rejects a mask of 64 or more, so the bits can't go in it.
  - An older build skips the new tag, as it skips any unknown tag, and shows OLDER FIRMWARE.
  - An image without the tag (any before this unit) loads its nonzero registers as rounded, so there's no false exact.
- **Cost:** RAM is one byte in ab_calc, which may fall in padding. Flash is not measured. I'd expect less than unit
  110's +1,776 B (Σ±'s six flag reads, a read mask for twelve statistic ops, the (I)/(J) write, CLΣ, the tag's write and
  read), and D68 would measure it on the build.

# Unit 111 (T392, VER 0.112): the statistics registers' bits

abacus #24742 ruled it, to the design written above under "The statistics", with six additions. Code c322043.

**The bits:** stat_rnd in ab_calc, bit i for stat[i] (n, Σx, Σy, Σx², Σy², Σxy). It's one byte after `bool fdisp`, in
the padding before frac_c: internal RAM +0 on both boards.
- **Σ+ and Σ−** (st_accumulate) read the engine's flag per register. A register's bit gains its own rounding, overflow
  or underflow, and a rounded x (Σx, Σx², Σxy) or y (Σy, Σy², Σxy). In a program or a solver it gains all six.
  - They only ever add to the bits: taking a pair away can't prove an earlier rounding cancelled (B2).
  - A failed Σ± changes neither the registers nor the bits.
  - X after Σ± is n, marked by n's bit alone (A9: Σ+ of a rounded 1/3 leaves n = 1 exact; it read R before).
- **CLΣ, MEMORY CLEAR and CLALL** clear them (K1-K3). A load starts from MEMORY CLEAR, and UNDO is a load.
- **A write through (I)/(J)** takes the value's bit (store_val). Storage arithmetic includes the register's own bit,
  because load_val now gives it. In STU, (i) names no statistics register (unit 099), so this path is the 33s's and
  35s's (I1-I5, in MODE35).
- **Results** (mark_end, and kop in an equation): a statistic is rounded when a register it reads is rounded
  (stat_reads), or its one xnum rounding noted one.
  - x̄ reads n and Σx; ȳ reads n and Σy; x̄w reads Σy and Σxy.
  - s and σ read n, Σx and Σx² (or the y forms); r reads all six.
  - m, b, x̂ and ŷ read n, Σx, Σy, Σx² and Σxy, and x̂ and ŷ also X's bit. They are one exact quotient, so "no step
    rounds" is that quotient's one rounding.
- **s, σ and r are exact only by a back-check,** not by the flag:
  - s·s times n(n−1) (or n²) must equal n·Σx² − (Σx)²;
  - r·r times Dx·Dy must equal C·C, with r's sign C's.
  - The check runs in xnum, exact at any width, so there's no 34-digit limit as in abacus's "if r's products don't fit":
    r stays rounded only if the pool can't hold the numbers.
- **The image:** STU's image carries the bits in a new tag, T_STATRND (26), and is version 29.
  - An STU image without the tag is older. If any register is in use, all six load rounded, which is stricter than
    "nonzero registers": a 0 among them may be an underflow, as 1E-3100 Σ+ leaves Σx² at 0 (M5). With every register
    at 0, none load rounded (M6).
  - An older build skips the tag and shows OLDER FIRMWARE, as for any newer image.

**Tests:** tests/111-soroban.txt, 77 lines, and app_test's UNDO check.
- Exact: 1, 2, 3 Σ+ gives n 3, Σx 6, Σx² 14, x̄ 2 and s 1. Also lin-02's slope 1.9; r = 1, −1 and 0.5; σx 1; and x̂,
  ŷ and x̄w.
- Must stay R: abacus's four (B1-B4), plus s of 1 and 3 (B5), σy (B6) and an inexact r (B7).
- The masks: x rounded alone, then y rounded alone. A rounded value with an exact value is "3 INV INV": 3, marked R. So
  only the bits decide.
- A register's own rounding (W1), overflow (O1), underflow (U1), and an exact subnormal flushed to 0 (U3).
- Programs (P1, P2), equations (Q1-Q4), the image (M1-M6).
- UNDO after Σ+ of a rounded X: no bit set after it, the bits back on REDO, and an exact Σ+ after UNDO leaves none.

**On 33fe5a4, 33 lines fail** (u111-fails-before.txt). 32 are exact values shown with ≈. P2 is the other way: n after a
program's Σ+ read exact there and reads rounded now, by the ruling that a program's Σ+ sets all six. n is a count, exact
unless something writes it, and a program's write through (I) already sets its bit. So n could be left out of "all six";
that's abacus's to rule.

**Mutants** (u111-falsify.txt), each making a rounded result read exact. 27 of 28 are caught:
- one per read mask (13), the statistic's own rounding, s's and r's back-checks;
- Σ+'s x and y, a program's Σ+, Σ−'s stickiness, a register's own rounding and its underflow;
- a write through (I) and its read, the image's bits, an older image, an equation.
- The first run had m-sy2 and corr surviving, for want of tests: YSUMY2 and B7 were added. The 'seen' mutant failed to
  compile; it was rewritten.
- **'over' survives:** a register's overflow ignored, its rounding flag kept. Every overflow is inexact (IEEE 754
  raises inexact with overflow), so the flag already reports it, and I found no input that overflows without it. The
  same argument failed for 'under': U3, an exact 1E-6170, is flushed to 0 by the core's status with no inexact flag. The
  status check is kept for both. Given unit 110's mutant b, read "no input found" as just that.

**What version 29 moved in older tests:**
- The images relabelled below 21 drop tag 26 as well as 24 and 25, so they're refused or read for their own reason:
  056 D55, 057 L09, 070 S49-S51.
- The STU version pins go from 27 to 29: rows_test (4), expr_test (5) and store_test (1).
- expr_test's unmark takes out T_STATRND as well as T_ROUNDED.
- tests/golden-v29-4c.img, a newer firmware's image, is remade one past this build: golden-v30-4c.img at 30, as T371
  remade it at 29. It's 1206 B, body CRC 9533D15D, and expr_test, load_fuzz and screen_test name it.

**Checks:**
- make test (u111-make-test.txt): rc 0, 23,320/23,320 vectors, 63,404/63,404 expectations.
- clang-check (u111-clang-check.txt): 76 files, 0 failing.
- **D68** (u111-d68.txt, `resources.py static 33fe5a4 c322043`): flash +544 B on the stand-in and +1,040 on Rev A, under
  abacus's 3 KB. Internal RAM, IRAM code and calc_task's frame are +0.

## After abacus's read (#24748): the bits in every mode, n, and an older hole

**The fault, a false exact from 096 on:** an image written in the 33s or 35s mode carried no bits, T_ROUNDED being
STU's only. A save and a load there loaded every value exact, and STU then showed them exact. On a device: work in STU,
switch to 35s, power off and on, switch back.

**Settled first, abacus's question 4: how this build tells "no bits" from "an older build".** This build writes
T_ROUNDED and T_STATRND in every mode, always, even when no bit is set. So every image it writes carries both, at
version 29.
- **An image without T_ROUNDED is an older build's, in any mode.** Its values load rounded: the stack, LASTx, ANS, the
  letters and the rows (J1, J3, J4). Before, only an older STU image did.
- **An image without T_STATRND** loads all six registers rounded when any is in use (J2).
- **A value that was exact stays exact,** because its cleared bit is written (N1-N5).
- **An older build still loads the values.** It skips tag 26, which it doesn't know, and shows OLDER FIRMWARE, as for
  any version-29 image.

**Tests:**
- G1-G10, abacus's cases: a letter, X, a 33s save, the device's save, LASTx, a rounded matrix then DET, Σx and x̄ in
  35s and 33s, a row. All read rounded; they read exact on c322043.
- N1-N5, the same paths exact: a letter, x̄, 4 √, a matrix's DET, a row.
- J1-J4, an older build's 35s image (both tags taken out, relabelled 24): loaded rounded.
- app_test: UNDO and REDO in 35s, then STU. The registers' bits survive, as UNDO is an image like any other.
- C tests are outside the mutant run, so each was failed on purpose too (u111-falsify-undo.txt). With the statistics'
  bits written in STU's image only, the UNDO check fails.

**Ruled (#24748): n stays out of "all".** A program's or a solver's Σ+ and Σ− set the other five bits, so P2 reads E
again. n's bit is set only by a write through (I)/(J) (I6, added: m-n survived without it) or by its own add rounding.

**An older hole the sanitizer found.** make test runs load_fuzz under ASan and UBSan. With the seeds' bytes moved (the
tags in every image), seed 7 reached an image at an equation's prompt whose list sat at its top (current equation −1).
It loaded, and R/S then evaluated equation −1 (calc.c eqn_step, an index of −1).
- The load now refuses a prompt with no current equation (sec_editor, against the list section's current equation).
- expr_test builds that image from a real prompt by setting the current equation to −1: it is refused, and loads when
  the check is taken out (u111-falsify-undo.txt).
- The same seed now runs 200,000 cases with 0 violations.

**What every-mode version 29 moved:**
- 025 N04, N13 and N14 relabel 35s and 33s images to version 4, so they drop tags 25 and 26 too. cas004 K26 drops 26.
  N14 and K26 had passed for the wrong reason: N14 kept the message from before a refused LOAD, and K26 was refused for
  tag 26.
- rows_test: a 35s image is now version 29 and holds T_ROUNDED; before, 20 and none.
- expr_test: the four non-STU goldens now load rounded and re-save at 29, 22 bytes longer. With both tags taken out and
  version 20 put back, they match their pinned size and body CRC. The status-alone images are version 29.

**Mutants** (u111-falsify.txt, rerun on the final tests): 31, of which 30 are caught. That's the earlier 28, with 'run'
now leaving n out, plus three:
- stu-w and stu-s: the bits written in STU's image only;
- stu-old: an older image's values loaded rounded in STU only.
'over' still survives, for the reason given above.

**Checks:**
- make test (u111-make-test.txt): rc 0, 23,340/23,340 vectors, 63,432/63,432 expectations.
- clang-check (u111-clang-check.txt): 76 files, 0 failing.
- **D68 for the whole unit** (u111-d68.txt, now `resources.py static 33fe5a4 ee8f284`): flash +864 B on the stand-in and
  +944 on Rev A. Internal RAM, IRAM code and calc_task's frame are +0. The +544 and +1,040 above were c322043's.

## Unit 112 (T393, VER 0.113): positions left behind (abacus #24765)

**The faults.** Rev A's boot clears memory when a load is refused, so a refused image loses the user's whole memory.
- **A, from 0.108:** a program stopped by an error, then cleared (CLEAR ALL, CLEAR PGM) or shortened (←), kept the
  line it stopped at. The load checks `stop_line < prog_len`, so it refused every image from then on, work done
  afterwards included.
- **abacus's untraced second way into the same check:** at an equation's prompt, SST took the prompt for a program's
  INPUT line and stepped the pointer past the end.
- **B:** unit 111's check refuses a prompt with no equation, and seven keys make one: a built-in's prompt in 35s mode,
  MODE 33s, EQN.

**The oracle came first.** The walk (load_fuzz walk) starts nine ways: a program error, an equation's prompt and a
solver's prompt, each in 33s, 35s and STU. From each it presses random keys, half from the keys that move a program,
the list or a prompt. After every key it saves, loads into a fresh calculator, and goes on from the loaded one. A
refusal, or a load that had to drop something, is a failure. On the code before the fixes, 200,000 keys gave 1,222
refusals, five classes by the check that refused:

| Check that refused | Refusals | Cause |
|---|---|---|
| stop_line | 1,203 | A |
| a prompt with no equation | 14 | B |
| a SOLVE's saved line | 3 | new |
| the pointer | 1 | SST at a prompt |
| ALG in Equation mode | 1 | new |

**The causes, fixed where they start** (core/calc.c):
- **run_lines_moved:** an inserted or deleted line moves the run's own places, as targets_symbolic already moved the
  jumps: the stop line, an equation line's pending prompts, the return stack, and a SOLVE's line. A deleted line's
  own prompts end. A deleted SOLVE line finishes as if keyed from the keys. prog_clear resets them all.
  - The SOLVE's line is moved even when no SOLVE waits, because the image carries it; the walk's 23 refusals after
    the first fixes were that.
- **prompt_gone:** any key that moves the list off a prompt's equation ends the prompt, as C ends it but with X kept.
  - It runs once after every key in ab_do_arg, and in ab_eqn_add, because the list's position has 13 writers.
  - Only the list's prompt ends. A SOLVE waiting on a program's INPUT is not the list's, and is left alone.
- **SST at an equation's prompt** acts as R/S does there: X is stored, then the next prompt or the value. This
  follows "SST stores and moves on" at INPUT (p.G-9). **Ours: open for a ruling.**
- **ENTRYM to ALG in Equation mode** is refused with NOT_IN_EQN, as Equation mode's own keys refuse it. At a prompt
  those keys reach do_key, and ALG came on with Equation mode still on, a state sec_alg refuses.

**The load: abacus's question 2, every check in T_RUN, T_EDITOR and T_SOLVE (and T_EQNS's current equation).**

Still refused, as damage:
- **T_RUN:** a depth past the stack, rbase past the depth, a stop kind past the last, stop_var not a letter's id,
  evals, peq_line below -1, peq_ready not 0 or 1, run_lines.
- **T_EDITOR:** the mode and typing flags, edit below -1, a prompt kind past 6, more than 27 letters, a letter past i.
- **T_SOLVE:** the kinds, phase, flags and status, the unknown's and the code's ids, and the saved depths past the
  stack.
- **T_EQNS:** the count, and a current equation below -1.

Dropped, as a position (bit in load_dropped):

| Section | Position | Bit | What the load keeps |
|---|---|---|---|
| T_RUN | the pointer, a return address, the stop line, an equation line's prompts | RUN | the data; the run stops |
| T_EDITOR | the entry edited, past the list or a built-in | EDIT | its text, stored as a new entry |
| T_EDITOR | the error's mark | EDIT | mark set to 0 |
| T_EDITOR | the cursor, past the text or inside a code point | EDIT | cursor at the text's end |
| T_EDITOR | a prompt's next letter past its letters, or a prompt with no equation | PROMPT | the data |
| T_SOLVE | the equation, past the list or a built-in; the saved line | SOLVE | the data |
| T_EQNS | the current equation past the list | PROMPT | the list at its top |

- After the sections, any RUN, PROMPT or SOLVE drop calls **ab_run_drop**. It stops the run, the prompt and the
  solver, with the pointer at PRGM TOP. A first evaluation that was waiting is abandoned with the stack as before it,
  as C leaves it. A list SOLVE's prompts (phase 0) haven't begun one.
- **load_dropped** says what the last load dropped. It is never saved. The walk and `%DROPPED` use it, so a cause
  undone still fails a test even though the repair now loads its image.

**Open, sec_alg (not one of the three readers).** ALG on together with Equation mode, program entry or an open edit
is still refused. Keys can't make it any more. But an image from an earlier build made by STU, a built-in's prompt,
EQN, ALG would be refused, and memory cleared. Repair it (ALG off) or keep it refused: **abacus's call.**

**Tests:**
- **tests/112-soroban.txt** (23 lines), abacus's cases and more:
  - A1-A7: error, clear (CLEAR ALL, CLEAR PGM, ←), integrate and SOLVE with no FN, in 33s, 35s and STU.
  - S1-S4: the second way; SST and R/S at a prompt.
  - B1-B4, L1: the prompts and ALG.
  - P1-P2: a return keeps its line through an insert and a delete.
  - M1-M5: the message's line; an equation line's prompts through an insert and a delete; a SOLVE's line; a list
    SOLVE's prompt.
  - Each line that saves and loads also pins `%DROPPED=0`.
  - 21 of the 23 fail on 83282f0 (u112-fails-before.txt). S3 is the R/S control; M5 pins where a list SOLVE's prompt
    ends, and the old build shows the same X and Y.
- **expr_test drops112** pokes each position into a real save. Each load keeps the data, sets that drop bit and stops
  the run, including the two stack cases above. Five damaged images are still refused.
- **The real path:** tests/golden-v28-0110-staleline.img (0.110, 5545ec7) and tests/golden-v29-0112-staleline.img
  (83282f0). Each was written by its own runner after abacus's case A and work done afterwards, and each is refused
  by its own build. Both load here, with A, B, the program and A+B kept.
- **The walk** runs in make test (seed 1, 200,000 keys) and under ASan and UBSan (seed 7, 50,000). Eight seeds of
  1,000,000 keys: u112-walk.txt.

**Mutants** (u112-falsify.txt): 25, all caught.
- **c-line** was first caught by nothing: the inserted number's pool index matched the message's. M1 inserts an
  equation line instead.
- **c-peq, c-peq-gone and c-susp** were caught by nothing at first; M2, M3 and M4 now catch them.
- **c-gone-susp** survived too. A probe showed a list SOLVE's prompt holds susp at phase 0, so prompt_gone's phase-1
  abort could fire only with the list's prompt on top of a program's waiting SOLVE. That is from reading the code,
  not a built input, and the branch would then have aborted that other SOLVE. So the branch is gone. The probe also
  showed ab_run_drop restored a phase-0 SOLVE's stack; its restore now needs a waiting first evaluation (r-abort,
  r-abort-any).
- **r-runfix** was equivalent (ab_run_drop resets the same fields), so that block is gone.

**Checks:**
- make test: rc 0, 23,386/23,386 vectors, 63,536/63,536 expectations.
- The walk, eight seeds of 1,000,000 keys (u112-walk.txt): 0 refused or repaired.
- clang-check (u112-clang-check.txt): 76 files, 0 failing.
- **D68** (u112-d68.txt, `resources.py static 83282f0 e6f1845`): flash +2,224 B on the stand-in and +2,288 on Rev A.
  Internal RAM, IRAM code and calc_task's frame are +0; load_dropped fits in existing padding.

### After abacus's read (#24776): the regression, ruling (a) across the loader, and the key diff

**The regression in e6f1845.** An equation typed and then evaluated with no ENTER no longer asked for its letters, in
all three modes; abacus's file failed 8 of its 9 rows.
- **Cause:** that one key stores the typed text, which moves the list, and then begins the prompt. prompt_gone's
  check after the key, "the list moved during this key", ended the prompt it had just begun.
- **Fix, as abacus suggested:** eqn_pend_at holds the equation a prompt began on. It is set with eqn_pending in both
  places a prompt begins and set again by a load, and it is never saved. The check ends a prompt only when the list
  is on another equation.
- **Tests:** R1-R9 are abacus's rows, and all pass. K1 is a prompt on the list's second equation through a save and a
  load, which goes on.
- **Mutants:** c-guard-key puts back e6f1845's "during this key" and is caught by R1-R8. c-pend-xeq, c-pend-solve and
  r-pend-load each leave one place unset.

**The key diff (abacus's method, now ours):** tests/keytrace.c and scripts/keydiff.py.
- keytrace presses random keys from fixed starts and prints one line of state after each key: the status, X, the
  stop, the prompt and its equation, the list, the modes, the pointer and the program's length.
- keydiff builds it against two commits' cores and reports the first difference in each run, grouped by key.
- **ee8f284 to e6f1845** (36,000 runs of 40 keys): 1,030 runs differ. Every group read is the regression, except
  SST (157), the intended change.
- **ee8f284 to this build** (7c35f43): seed 1, 300 runs differ, 299 at SST (ruled (c)) and 1 at EQN (case B's prompt
  ended at the list's top). Seed 2, 324 runs differ, all at SST. Nothing else moved on those keys.
- It needs two commits and their builds, so it isn't part of make test. It runs at each unit and goes into the
  evidence.

**Ruling (a), applied to every check in the loader.** abacus's rule: "if the checksum is good and the user's data
reads whole, a wrong mode or position never costs them their memory."
- **need()**, a refusal, is now only for the user's data and a section's own framing: numbers, values, expressions,
  texts, the number being typed, the program, the equations, the variables, the statistics, the indirect registers'
  count, the rows, and each section's counts and length.
- **Everything else goes through fix().** The field keeps the default the load's MEMORY CLEAR set, and load_dropped
  gets a bit; AB_DROP_MODE (16) is new.
- need() calls: 78 before, 42 now.

| Section | Repaired, to MEMORY CLEAR's default |
|---|---|
| T_MODES | angle, display mode and digits, base, FDISP, the fraction's denominator, flags 8 and 9, complex polar, the flags past the twelve (masked), YES/NO, FN, lift, the model's flag, the message's flag, the message (dropped whole when its op, kind or status can't be), a VIEW |
| T_MODE25 | a label's mode (35, as before 025), the message's mode |
| T_ALG | STU's, ALG's and the line-shown flags; STU without the 35s model (the model put right, STU kept); ALG with Equation mode, program entry or an edit (ALG off: ruling (a)); a line shown without ALG |
| T_EQMODEL | a stamp (35); a count not the list's or the program's (all unstamped, so 35) |
| T_EQNOTE | a label (none); a count not the list's (no labels) |
| T_TABLE, T_GRAPH | settings that can't be; an open table or graph that can't be is closed (the window kept) |
| T_ZOOM | the plot screen's state |
| T_CAS | SUBST's step |
| T_ENG | the ENG view |
| T_CASCPLX | CPLX |
| T_IND | the top drawn in to the last register set |
| T_ENTRY | the complex part, the vector length, program entry's flag |
| T_EDITOR | Equation mode's and typing's flags, edit below -1, a prompt's kind or letters (the prompt dropped) |
| T_RUN | a depth past the stack, rbase, a stop's kind or letter, the counts (the run dropped) |
| T_SOLVE | its kinds, flags, letters, status and depths (the solver dropped) |
| T_BARE | the bare mask (none bare) |
| T_ROUNDED | the marks (all rounded, as an older image), a row mark not on the page (skipped) |
| T_STATRND | the marks (all rounded) |
| T_ROWREF | a value's row (none), the page's newest |

**Tests for the repairs:**
- **expr_test** pokes 32 modes and settings, each into a real STU save that holds data. Each load keeps A's 5, A+B
  and the program, sets the drop bit, and its own save then loads with nothing dropped.
- **Counts a build could only write with the bytes to match** (the models' count, a return depth of 21) are spliced
  in, with the section's length put right.
- **The indirect registers' zero top** is built in memory and saved.
- **Ruling (a) itself:** STU, Equation mode and ALG all on. ALG goes; Equation mode and A stay.
- **The user's data is still refused:** a list of one equation, 27 variables, a program line with no op.
- **load_fuzz** now also requires an accepted image's own save to load with nothing dropped, so every repair has to
  leave a state the loader takes as it is. Its mutated images are accepted more often now, with 0 violations.

**Mutants** (u112-falsify.txt): 45, all caught. That's 25 from the first round, as updated, plus c-guard-key,
c-pend-xeq, c-pend-solve, r-pend-load, and 16 for ruling (a) (a-*).
- c-pend-solve survived at first: R5 and R6 type their equation at index 0, which matched eqn_pend_at's zero default.
  R6b types it second.
- a-mode-left (a repaired mode left as it was read) is caught by its own save failing to load clean.

**Checks:**
- make test (u112-make-test.txt): rc 0, 23,408/23,408 vectors, 63,583/63,583 expectations. The runner's AB_SAVELOAD
  round trips now also fail if their own load drops anything (none of the vector files' keys reach a position the
  load drops; not every key sequence avoids one, see "A correction (#24803)" below). They keep the line's own `%DROPPED`, as they keep BEEP.
- The walk at 7c35f43, eight seeds of 1,000,000 keys (u112-walk.txt): 0 refused or repaired.
- clang-check (u112-clang-check.txt): 77 files, 0 failing.
- **D68 for the whole unit** (u112-d68.txt, `resources.py static 83282f0 7c35f43`): flash +2,928 B on the stand-in and
  **+3,536 B on Rev A**. Internal RAM, IRAM code and calc_task's frame are +0.
  - Rev A is over the 3 KB that was abacus's figure for unit 111. I quoted that figure for unit 112's first round too,
    though #24765 set none. Reported to abacus as it is.
  - Round 1 (e6f1845) was +2,224 and +2,288. Ruling (a)'s repairs cost about 700 B on the stand-in and 1,250 on Rev A.

**abacus's read (#24796):** at 7c35f43, abacus's native runs were all green and it asked for no code change. It
accepted two things, the flash cost and the rewritten pins; it did not accept the unit, which waited on the docker
replay of 110, 111 and 112. (This line said "accepted" until abacus corrected it in #24799.)
- **Ruled:** Rev A's +3,536 B flash is accepted ("the 3 KB was mine for unit 111, and saved memory is worth it. Don't
  cut"). The old refusal pins rewritten under ruling (a) are right.
- **Words only:** tests/112-soroban.txt's B3 said SST in Equation mode moved the list. It doesn't. At a prompt, SST
  answers it as R/S does, the list stays, and the prompt ends because it was answered. The description is corrected;
  its keys and expectation are unchanged.

### After abacus's docker replay (#24799): three positions a load took, and the aimed walk

**Red under UBSan:** `calc.c:1713`, index -26 on `abn[6]`. An image with a good checksum held a run or solver
position that can't be. It loaded as it was, and a key then followed it. 5545ec7 and ee8f284 loaded the first of these
too. abacus hunted the class (1 to 3 damaged bytes, then 40 random keys, UB trapping) and found three:

1. **An INPUT or VIEW stop with no variable** (stop_var -1 or -2). R/S, C or ENTER reached slot_of_id(-1), which is
   `stat[-26]`. sec_run now takes INPUT and VIEW only with a variable. A message or a PSE may show none.
2. **A SOLVE or integral begun with no function.** R/S read `labelpos[-1]` (calc.c:2111).
3. **Its unknown not a letter.** solve_finish wrote through a NULL variable (calc.c:2832).

**The fix, in the loader:**
- sec_solve takes both unknowns only as letters (0 to 26). SOLVE and integrate take nothing else, and -1 is allowed
  only for the list's prompt.
- After the relabel, a solver that has begun (phase 1 or 2) needs a function, a listed equation or FN's label, and a
  letter. Otherwise it is dropped (AB_DROP_SOLVE).
- The list SOLVE's prompts are phase 0, with the unknown -1. They are left alone: B1 and L1 load with nothing dropped.

**Siblings beyond abacus's three, each pinned:**
- **FN's label gone.** FN B with no LBL B reaches the same labelpos[-1].
- **Phase 2.** A slice stop saves in phase 2, and the next R/S evaluates the function again. abacus's suggestion kept
  the check to phase 1. The u-phase mutant restores that and is caught.
- **susp_abort.** It restored the unknown through slot_of_id, so dropping a phase-1 SOLVE whose unknown is -1 would
  itself have reached `stat[-26]`. It now restores only a letter.

**Pinned (expr_test):** a SOLVE waiting at a program's INPUT, saved nine times, each time with one field made
impossible. Each loads, drops its solver, and then takes R/S, C, ENTER and R/S.
- Before the fix, the plain build segfaulted and UBSan trapped at calc.c:1713.
- Where ab_run_drop does the drop (phase 1), the stack is restored to 3 and 7. A non-letter unknown fails sec_solve's
  own check, which resets the solver to its defaults with no restore, as for every other impossible solver field.

**load_fuzz aim**, abacus's method, now ours:
- **Starts:** the walk's nine, plus a SOLVE and an integral each waiting at a program's INPUT, and a program stopped
  at INPUT, at VIEW and at PSE.
- **Damage:** 1 to 3 bytes, nine in ten inside T_MODES, T_EDITOR, T_RUN, T_SOLVE or T_ALG. Three values in four are
  small. The checksum is made right.
- **Then:** an accepted image's own save must load with nothing dropped, and it takes 40 keys.
- **In make test:** 100,000 plain images, and 40,000 under ASan and UBSan (`make sanitize`).
- **Control:** 7c35f43's core with this load_fuzz traps at calc.c:2111 under UBSan on seed 1.
- **This build** (u112-walk.txt): 2,000,000 plain images over four seeds, and 1,000,000 under the sanitizers over
  four more. 0 violations.
- **What the aim refuses:** about 48% of its images. A STATE_DEBUG build tallied which check refused each of 20,000
  images. Every one was the user's data or a section's framing: a number's digits or exponent, a value's kind, the
  text being typed, a program line, a list's count, a section's length. No mode or position refused, so ruling (a)
  holds under aimed damage.

**Why the earlier load_fuzz missed these:** random damage over a whole image rarely lands on these bytes, and from a
base with no waiting solver they mean nothing. That's abacus's diagnosis, and the control confirms it: the
whole-image fuzz at 7c35f43 had 0 violations.

**Checks:**
- **Mutants** (u112-falsify.txt): 53, all caught. The 8 new ones are u-input, u-svar, u-solvevar, u-fn, u-label,
  u-var, u-phase and u-abort.
  - The runner now counts a crash as caught (expr_test's exit code), and adds the aim.
  - The u- mutants also run the aim under the sanitizers.
- **make test** (u112-make-test.txt): rc 0, 23,408/23,408 vectors, 63,583/63,583 expectations.
- **The walk:** 8 × 1,000,000 keys, 0.
- **clang-check:** 77 files, 0 failing.
- **D68** (`resources.py static 83282f0 e50db25`): flash +3,024 B on the stand-in and +3,664 on Rev A. That's
  +96 and +128 over 7c35f43. RAM, IRAM and calc_task's frame are +0.

**abacus's read (#24803):** at e50db25, abacus's native runs were all right and it asked for no change before the
docker run. Its notes: every vector file whole; key traces identical to 7c35f43's on 36,000 runs; 1M keys with a save
and a load after each, 0 refused or repaired; 1.4M damaged images, 0 traps. Both of my differences from its version
(the check after the relabel with FN's label, and phase 2) and susp_abort's guard were accepted.

**A correction (#24803).** This unit's records, and three comments in tests/vectors.c (at lines 189, 988 and 1104 at
e50db25), say keys never leave a stale position. That isn't quite true. A SOLVE or integral waiting at a program's
INPUT, then that program cleared or its lines deleted, leaves one. Measured here at e50db25:

| Keys | %DROPPED | C |
|---|---|---|
| `MODE35 5 STO:C PRGM CLPGM LBL:A INPUT:B RCL:X + RTN PRGM FN=:A 1 SOLVE:X PRGM CLPGM PRGM SAVE LOAD` | 1 (the run) | 5 |
| the same with `BKSP BKSP` in place of CLPGM | 4 (the solver) | 5 |

- **CLEAR PGM** leaves rdepth 0 with rbase still 1. The deleted lines leave FN's label gone with the SOLVE still
  waiting.
- **It's harmless here.** The load's repair drops the position and keeps the data. abacus ran 1.4M saves around
  those keys: 0 refused, no letter lost, 0 traps. On ee8f284 the same keys cost the memory.
- **The vector files pass** because none of their lines reach it. The AB_SAVELOAD round trip fails on any drop, so a
  line that did would fail.
- **The walk doesn't reach it** either: none of its starts is a program edit under a waiting SOLVE.

For a later unit, as abacus asked:
- End the waiting SOLVE where the edit happens, when its program goes.
- Add such a start to the walk.
- Correct the three vectors.c comments then; this unit changes only the record.

### Firmware 0.113 accepted (abacus #24810), and its stand-in board run

**abacus accepted firmware 0.113 at e50db25** (units 110, 111 and 112; T392 and T393, both closed on review). That
sha is the pin for the app, the lessons and the sites. abacus's docker run: make test 23,408/23,408 and 63,583/63,583,
all its files whole, no sanitizer report, eight mutants caught. 100,000 damaged images, none reported, with 7c35f43 as
the control tripping on all four seeds.

**The stand-in board** (u112-board-cas088.txt, u112-board-matrix371.txt), under a chillacks lease, since released.
- **Build:** device/standin/run.sh, through my docker shim, built from 90dc015, whose firmware sources are e50db25's.
  The boot line reads `ver=0.113 core=90dc015+dirty`. The "dirty" is cas088.txt's version line, uncommitted at the
  build and committed with this record.
- **cas088.txt:** 19 of 19 checks pass, and the control fails, as it must. The ENTER frame is 23D28F2E, as at 0.110.
  The lowest free stack is 23,876 B over 7 readings (24,484 at 0.110; the script's minimum is 8,188).
  - Its version line read 0.110 and now reads 0.113.
- **matrix371.txt** (FLASH=0, on the same firmware): 18 of 18 pass, and the control fails.
  - All five frame CRCs are unchanged from 0.110 and 7c28c86: BE9F37E1, FD53EF9E, A37B8CD8, BC7550E3 and B43A69B3.
  - The lowest free stack is 25,796 B over 9 readings (26,404 at 0.110).
- **Free stack:** 608 B lower in both scripts. The calc task's frame is unchanged by D68 (+0), so the drop sits
  deeper, in what these keys call. It wasn't traced.
- **Rev A:** not flashed. That's Michael's call (abacus #24810).

**Not run: loading tests/golden-v28-0110-staleline.img from flash at boot.** abacus asked for this if the script could
do it. It can't, so I'm reporting what it would take, as asked, without building it.
- **The board side already works.** At boot the stand-in reads the newest good store record from its `abstate`
  partition (0x510000, 0x80000 bytes) through firmware/store.c, and prints `load: N bytes ok` or `load: ...: MEMORY
  CLEAR`. A bare core image loads with default settings (dev_image_load). talk.py scripts already do `send RESTART`
  and `expect load:` (accept.txt), and `send X` prints the state.
- **What's missing: putting a chosen image in that partition.** A store record is a 32-byte header (ABST, sequence,
  length, two CRCs), then the image. No console command or run.sh step writes one. It would take:
  1. A host tool, about 40 lines (a store_sim command, or tests/store_img.c), that runs ab_store_save over an
     erased 0x80000 buffer with the image and writes `abstate.bin`. Its own check: ab_store_load gives the image
     back byte for byte.
  2. In run.sh, an optional `BOOT_IMAGE=path`. After the flash, in the same container, `esptool.py write_flash
     0x510000 abstate.bin` (or `parttool.py write_partition --partition-name abstate`). It writes only the state
     partition; the app is untouched.
  3. A script, boot112.txt:
     - `send RESTART`, `expect load: N bytes ok` (not MEMORY CLEAR).
     - `send X`, expecting A=5, B=2, LBL B with its RTN, and A+B listed.
     - Then RESTART again, after a SAVE, to show the repaired state saves and loads clean.
     - The control is the same script at 0.110 (5545ec7), whose own build refused this image: `load: image refused:
       MEMORY CLEAR`.

### The boot test on the stand-in (abacus #24821): an old image in flash at boot

T393's path, on a board for the first time. The tools and scripts are in c601f58; the firmware stays e50db25's.
- **tests/store_img.c** (`build/store_img IMAGE OUT.bin`, in make test): the image saved once through
  firmware/store.c into an erased 0x80000 partition, as the board's own save writes it. The store's load must give it
  back byte for byte, and anything without ABSI is refused, or nothing is written.
- **device/standin/run.sh BOOT_IMAGE=path:**
  - Writes that partition alone to abstate, with offset and size from partitions.csv, using `esptool write_flash
    --after no_reset`. It requires "Hash of data verified".
  - Refuses unless the port resolves to the stand-in's by-id link (device/standin/port-id). It refused /dev/null, an
    absent ttyACM9, and the stand-in's own port under a wrong id, writing nothing each time.
- **talk.py `expect-since-reset`:** a boot prints its load line before its boot line, behind where `reset` leaves the
  scan.
- **The second image, tests/golden-v29-0112-solve-clpgm.img:** made at 0.112 (ee8f284) by abacus's keys, a SOLVE
  waiting at INPUT with its program cleared, then SAVE. On the host, 0.110 and 0.112 refuse it; 0.113 loads it with
  dropped 5 (run and solver) and C=5 (tests/112-soroban.txt G1).

**The runs** (u112-boot-*.txt), under a chillacks lease, since released. Builds: 0.113 from c601f58 (`core=c601f58`)
and 0.110 from 5545ec7 (`core=5545ec7`, its own run.sh in a worktree, u112-boot-c0-flash-0110.txt). Every script typed
9 before each RCL and checked it in X, so a key the board ignored can't pass for a value. Each script ends with a
control that must FAIL, and each did.

| Run | Firmware | Image | The boot's load line | Then |
|---|---|---|---|---|
| a | 0.113 | v28, the stale line (0.110's) | `load: 837 bytes ok` | 2 program lines, A 5, B 2; SAVE (915 B), RESTART: `load: 915 bytes ok`, A 5. 11 PASS |
| b | 0.113 | v29, a SOLVE under CLEAR PGM (0.112's) | `load: 855 bytes ok` | stop NONE, 0 lines, C 5; SAVE (930 B), RESTART: `load: 930 bytes ok`, C 5. 10 PASS |
| c (the control) | 0.110 | v28 | `load: image refused: MEMORY CLEAR` | 0 lines; 9 typed, then RCL A: 0. 6 PASS |
| d | 0.110 | v29 | `load: image refused: MEMORY CLEAR` | 9 typed, then RCL C: 0. 5 PASS |
| e | 0.113, flashed back | v28 | `load: 837 bytes ok` | a, repeated: 11 PASS. The board is left on 0.113 |

- **Two boots per run.** Each run shows a boot before the script's own reset, probably esptool closing the port
  through the auto-reset lines; not traced. Both boots print the same verdict. The second still loads the image as
  written (837 and 855 bytes, not a 0.113 resave), and the control's second boot still refuses it. So nothing was
  saved between the two boots.
- **No Rev A** was flashed.
- **The scripts' first line** (`# retired at 112: board-only ...`), added after the runs: make test's standin_replay
  requires a script that sends FRAMECRC to say whether the host replays it. These can't be replayed: their state is the
  boot image's. talk.py skips comment lines, so the scripts that ran are these, less that line.

**make test** (u112-make-test.txt), with store_img in it: rc 0, 23,410/23,410 vectors and 63,591/63,591
expectations, FAIL lines 0; standin_replay lists the four board-only scripts as retired.

**The 608 B of free stack** (abacus #24821: one line if a -fstack-usage diff names the function): a host -fstack-usage
diff of the core, 5545ec7 against e50db25 (x86 gcc -O2, not the device's), changes 21 frames. They're in the
statistics code (110, 111), ENG, the loader's sec_alg, cancel_key and ab_indirect, with inlining moves; none is on
cas088's or matrix371's keys. So it names no function. The device's own wasn't run, and per abacus, not chased further.
