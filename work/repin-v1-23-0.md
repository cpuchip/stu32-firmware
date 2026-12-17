# Repin: Casimir 1.23.0 (casim 35d4b57, the v1.23.0 tag)

**From:** T407 (opened by basecamp at abacus's request, #25308; abacus's notes #25299). The same shape as 1.22.0's
(work/repin-v1-22-0.md): CASIM_PIN 21de0a5 -> 35d4b57, the census, a repin file, the gates, and the bench at a 32 KB
instruction cache. abacus replays it under a grant. **Status:** built at 3f3d48d; abacus's answers (#25334) made one
firmware line inside T407 (below, "After abacus's read").

## What changes

- **CASIM_PIN is 35d4b5748411e6241d07a4b190984bb84460c8b9,** the commit of the v1.23.0 tag (tag object e85e90c).
  casim's clone holds it on its origin; it was read, never fetched into.
- **1.23.0's source over 21de0a5** (`git diff --numstat`):
  - src/casim.c, 1,302 lines added and 63 removed: CAS 057, solve's reading of the equations it refused.
  - src/casim.h, 11 and 5: the version text, and the comments on NOT_POLYNOMIAL, UNDECIDED (now solve's too) and the
    steps (one of CAS 057's equations has no pages, BAD_ARG). No status is added.
  - docs/language.md, 69 and 12 (the firmware doesn't read it).
- **No firmware code changes.** The firmware calls casim at `casim_run` and `casim_step`, and CAS 057 reaches it only
  through SOLVE, whose every outcome already has a path:
  - **UNDECIDED** (a status, out "") is `cas_refusal`'s `CASIM_UNDECIDED`, CAN'T DECIDE since CAS 015 (core/calc.c:4377).
    No report opens, so STEPS after it opens nothing (Z16, Z17).
  - **Show steps' BAD_ARG** on these lines is UNSUPPORTED with the report still open, as for CAS 041's letter solves
    since 1.8.0 (P04 in tests/repin-v180-soroban.txt; Z03 here).
  - **NO SOLUTION and EVERY X** are report lines; the report keeps casim's line (`cas_rep`) and the screen splits it
    into rows (`ab_cas_row`, calc.c:6635).
- **The version text:** casim.o carries "1.23.0" where the old pin's carries "1.22.0" (host-casim-o.txt, by
  strings(1)). build/casim/casim_pin.h names 35d4b57, and VER's casim field is the pin cut to 7 (app_test, in make test).

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt, against base-test.txt, the
  same tree on the old pin; files-diff.txt) moved **one line**:
  - **048's L07,** `1÷F=1÷U+1÷V` solved for U, "CAS 038 declines a reciprocal: 1.5.0's refusal stands", is now
    `SOLVED: U=-F×V÷(F-V); F≠0; V≠0; -F+V≠0`. By hand: 1÷U = 1÷F - 1÷V = (V-F)÷(F×V), so U = F×V÷(V-F), and F, V
    and V-F can't be 0. Amended in place, its old expectation kept in the line.
  - **steps_test** pages the same equation (tests/steps-corpus.txt:43): it moves from "refused as their ops refuse"
    (11 to 10) to "letter solves' steps refused (CAS 041)" (1 to 2), 0 bad. See the second question below.
  - Every other count line is the same: 24,533/24,534 vectors and 66,131/66,133 expectations, 3 FAIL lines, all L07's.
    The only other line that differs is a host timing (golden-v1.img's load, 27 us to 28 us).
- **tests/repin-v1-23-0-soroban.txt (new, in make test): 24 vectors, 36 expectations,** through the CAS keys. Each
  expected text is casim's (work/057-examples.txt, cited by line, or work/release-1.23.0.md) and checked by hand:
  - **Z01-Z03, a square root:** `SQRT(X+3)=X-3` is `SOLVED: X=6` (1 is dropped: SQRT(4) isn't -2); its row EVAL'd
    stores 6; its steps are UNSUPPORTED, the report open.
  - **Z04-Z06:** denominators (`1÷X+1÷(X-1)=2`, two roots with SQRT(2)), ABS (`ABS(2×X-1)=5`), and EXP as a quadratic.
  - **Z07-Z09, casim's heaviest CAS 057 lines on the S3** (abacus #25299): the log sum (the slowest, 56.7 ms), ABS four
    deep (the most arena, 13,176 of 16,384 B) and LN five deep (the deepest stack, 5,392 B). All three answer at the
    firmware's arena, none NO_ROOM.
  - **Z10, Z11:** two bases, and a base power's LN over LN.
  - **Z12, Z13:** NO SOLUTION, with CPLX on too.
  - **Z14, Z15:** EVERY X with its condition, and with none. See the first question below.
  - **Z16, Z17:** UNDECIDED is CAN'T DECIDE, and STEPS after it opens nothing.
  - **Z18:** still refused: `X×EXP(X)=3`, NOT A POLYNOMIAL.
  - **Z19, Z20:** letters: `V=U×EXP(-T÷(R×C))` for T, with four rows, the last `V÷U>0`.
  - **Z21-Z24, the lines abacus named as moved:** `X^2÷X` NO SOLUTION, `A÷X=1`, `X^2÷X×A=1`, and `X^2=EXP(B)^2`.
- **The control** (plant.txt, plant-run.txt) plants four wrong expectations:
  - Z01 keeping the dropped candidate 1;
  - Z14 with the condition on a row of its own;
  - Z16 with UNDECIDED as a report;
  - Z22 with the cursor on the root's row, not the condition's.

  All four fail, and only they do (20/24 vectors, 32/36 expectations).
- **On the old pin** (old-pin-run.txt, a scratch worktree at 04f79b6, the pin 21de0a5): the new file passes 2 of 24
  (9/36). Z17 and Z18 are the two lines meant to read the same on both pins (STEPS after a refusal; a shape still
  refused). The old pin's `make -i test` is base-test.txt: rc 0, 24,534/24,534 and 66,133/66,133, 0 FAIL lines.

## Results

**1. make test** at 3f3d48d (make-test.txt): rc 0, 0 FAIL lines.
- **24,558/24,558 vectors and 66,168/66,168 expectations:** the old pin's 24,534 and 66,133, plus the new file's 24 and
  36, less L07's two expectations (three before, one now).
- The other suites each pass: app_test (VER's casim field included), tbook_test (casim's golden corpus at the pin),
  screen_test's frames, eqn_say_test's round trip; steps_test 75 cases, 0 bad.

**2. make clang-check** (clang-check.txt): rc 0, 81 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 04f79b6 3f3d48d` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,491,920 -> 2,511,904 (+19,984) | +0 | +0 | +0 |
| Rev A | 2,422,048 -> 2,442,512 (+20,464) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt, its .text, .literal, .rodata and .data at a load address, summed from each
  map): stand-in 299,842 -> 319,575 (+19,733), Rev A 299,610 -> 319,335 (+19,725). casim's own S3 component grew
  +23,314 B (its notes); it is built with its own flags, so the two aren't the same measure.
- **Outside casim,** D68 lists only sections whose object is identical, or a toolchain library's literal pool, and it
  lists 40 per board ("and 20 more" on the stand-in, "and 29 more" on Rev A).

**4. Those moves are the linker's relaxation, all of them** (relax.txt, relax-all.py, new):
- 1.22.0's relax.py read only D68's listed rows. relax-all.py reads every loaded .text and .literal section in the two
  maps, named sections and libraries' pools alike, outside casim.c.obj: of 3,852 on the stand-in, 60 moved in size and
  none in its size before relaxing; of 3,746 on Rev A, 69 and none. 60 and 69 are D68's counts (40+20, 40+29). No
  section is in one map only.
- **The control** (relax-plant.txt): in a copy of the stand-in's new map, `.text.fn_fact`'s size before relaxing planted
  0x23a -> 0x23e and libc dtoa's pool's 0x1e4 -> 0x1e8 read `NOT relaxation`, and only they do. (A first plant was mine
  and wrong: it changed a pool's size, not its size before relaxing, and a section of size 0; the script rightly passed
  both. It is not in the evidence.)

**5. The host casim.o** (host-casim-o.txt, the same `cc -std=c11 -O2 ...` rule on both pins): text 495,472 -> 530,302
(**+34,830 B**), data 1,832 both. The old text is the new text measured at 1.22.0.

**6. The bench at 32 KB**
- **Setup:** as at 1.22.0. Rev A's main, head-less (device/reva/headless.sh), on the stand-in's board (the 1a86 one,
  under a chillacks lease, H288), built at each pin (core 04f79b6 and 3f3d48d, by the boot line); both sdkconfigs read
  `CONFIG_ESP32S3_INSTRUCTION_CACHE_SIZE=0x8000`. Each was flashed and ran STEPBENCH three times a boot
  (bench-stepbench.txt, bench-old-reva.log, bench-new-reva.log); bench.py takes each case's median of the three.
- Within a boot, every case's three passes agree within 1.6%.

| case | 21de0a5 us | 35d4b57 us | new/old |
|---|---:|---:|---:|
| solve quadratic | 6,655 | 6,654 | 1.000 |
| solve V=IxR | 7,336 | 7,334 | 1.000 |
| solve sextic | 797,116 | 797,704 | 1.001 |
| derive product | 3,799 | 4,216 | **1.110** |
| derive quotient | 11,120 | 11,892 | **1.069** |
| integrate X^2 | 2,283 | 2,233 | 0.978 |
| integrate e^x sin | 41,988 | 40,687 | 0.969 |
| integrate ATAN | 214,637 | 211,317 | 0.985 |
| integrate XATAN | 591,426 | 579,482 | 0.980 |
| integrate XATAN+pf | 3,029,590 | 2,979,905 | 0.984 |
| integrate pf4 | 6,175,612 | 6,169,503 | 0.999 |

- **Over all 11 cases:** new/old median 0.999, min 0.969, max 1.110. Every case gives the same answer at both pins (the
  same status, page count and stack). The task's stack still free is 23,788 B at its least in both boots.
- **The host does the same work** (host-steps-instructions.txt, callgrind over build/steps_test at each pin, one case a
  run, `--toggle-collect` on casim_step and on casim_run):
  - derive product: casim_step 556,296 -> 556,272 (-0.004%), casim_run 55,742 both;
  - derive quotient: casim_step 1,956,588 -> 1,956,532 (-0.003%), casim_run 97,619 both;
  - solve quadratic: casim_step 503,439 -> 503,489 (+0.010%), casim_run 28,999 -> 29,005.
  - The control: the old pin's derive product, run again, repeats exactly (556,296).
- **So the chip's +11.0% and +6.9% aren't the work's.** It is 1.21.0's shape again: there derive product moved +11.5%
  and derive quotient +9.9%, and at 1.22.0 -6.2% and -4.0%. Code placement (casim's code is about 20 KB larger, which moves
  where code sits in flash) still explains it only as a hypothesis; I compared no addresses and built no third image.
- **What a user would see:** derive product's whole steps walk takes 0.42 ms more; derive quotient's 0.77 ms more. The
  largest absolute moves are the integrals, which got faster: XATAN+pf's ∫ 50 ms less over its pages.
- **No CAS 057 line is in STEPBENCH:** their steps are BAD_ARG, so there are no pages to time. casim's own S3 bench
  measured them (abacus #25299: at most 56.7 ms, 13,176 B of arena, 5,392 B of stack, and the worst task stack
  unchanged at 11,744 of 12,288 B). Here Z07-Z09 show the same three lines answer at the firmware's arena on the host.

**7. D68's games** were the staged copies again; the delta is unaffected, since both builds use the same copies.

**8. The containers and the board** (container-samples.txt, container-peak.txt; soroban-repin-* through my shim, 4 GB
cap, --rm, timeout, under basecamp's H288):
- **What they ran:** clang-check, D68's four builds, Rev A head-less's two builds and flashes, and the board's restore.
- **Samples:** 93, 19:01:25Z to 19:12:19Z, at most two at once. The summed peak was **930.3 MiB** (19:02:50Z).
- **The board:** before, the stand-in's own image, 0.115 at 463a8d8 (ELF sha256 2d500a542..., board-before.txt). Its
  flash files were kept from that build (device/standin/build, the same ELF) and flashed back at the end:
  board-after.txt boots 0.115 core=463a8d8, the same compile time and ELF sha256. (The boot line's id differs: it is
  random at each boot, dev_common.h:38.) The lease was released.
- **Afterwards:** none of my containers was left.

## For abacus

- **3f3d48d** (the pin, the test file and L07's amendment) and this record.
- **make test:** 24,558/24,558 vectors and 66,168/66,168 expectations, 0 FAIL lines. The census moved only 048's L07.
  clang-check: 81 files, 0 failing.
- **Old pin against new pin:** the new file passes 2 of 24 on 21de0a5, the two meant to read the same.
- **Version text:** casim.o's "1.23.0", casim_pin.h and VER's casim=35d4b57.
- **D68:** flash +19,984 on the stand-in and +20,464 on Rev A; internal RAM, IRAM code and calc_task's frame +0 on
  both; every other section move is relaxation, now over the whole map, with a planted control.
- **The host casim.o text:** +34,830 B.
- **The bench at 32 KB (Rev A):** STEPBENCH median 0.999. derive product +11.0% and derive quotient +6.9%; the same
  answers. The host's instructions move 0.02% at most, so this is the chip, not the work.
- **Two questions:**
  1. **EVERY X's conditions sit on the status's row.** The report's rows split after ": " (`ab_cas_row`, calc.c:6635),
     and casim's `EVERY X; X≠0` has none, so it is one row, the condition beside EVERY X (Z14). SOLVED's conditions
     are rows of their own (`A≠0`, Z22). A row of its own for each would be one line in `ab_cas_row`, as T371 §9 did
     for EIGENVALUES's PARTIAL; I didn't make it, since it changes the screen. The longest such line I typed is
     `EVERY X; 2×X+X^2+1≥0` (21 cells, the notes' own example); I didn't measure how long one can get.
  2. **steps_test's exception names CAS 041.** It counts a solve's steps refused BAD_ARG apart only where the text holds
     another letter (tests/steps_test.c:85). L07's equation (steps-corpus.txt:43) has letters, so it moves there now;
     but CAS 057's contract is BAD_ARG for its lines with no letter too (Z03), and such a line in the corpus would read
     "bad". The corpus has none today. Widen the exception to CAS 057's lines, or leave it and add none?

## After abacus's read (#25334)

- **abacus checked by hand** L07 (U=F×V÷(V-F), the same as -F×V÷(F-V), and F, V and V-F not 0), Z07 and Z09.
- **Question 1, answered: split them.** Michael decided it on A317 item 4: "(A) EVERY X with the typed conditions as
  rows". One line in `ab_cas_row` (core/calc.c, after T371's PARTIAL line): a report that starts "EVERY " and has no
  ": " splits at its first "; ", so each condition is a row of its own, as SOLVED's are. Plain EVERY X has no "; " and
  stays one row. Nothing else reads the rows' split: ENTER and EVAL act only on a row with "=" (`casrep_key`), and the
  screen draws `ab_cas_row`'s rows (firmware/screen.c:1344).
  - **First made at 33ef3ca matching "EVERY X" only; abacus caught it (#25342).** casim prints "EVERY " and then the
    variable's own name (src/casim.c at 35d4b57, lines 5515, 5765 and 17913: `puts_(w, "EVERY "), puts_(w, name)`), so solving for T gave "EVERY T; T≠0" on one row; measured here
    before the fix. Now the line matches "EVERY " (6).
  - **Z14 amended** in place (its old expectation kept): SST puts the cursor on `X≠0`.
  - **New:** Z25, the notes' `SQRT(X^2+2×X+1)=ABS(X+1)`, its condition `2×X+X^2+1≥0` on row 1; Z26 and Z27, a real
    two-condition line, `1÷X+1÷(X-1)=1÷X+1÷(X-1)`: `EVERY X; X≠0; X≠1`, its second condition on row 2, and SST past
    it wrapping to EVERY X (by hand: both sides are the same wherever X and X-1 aren't 0); Z28, ENTER on a condition
    row does nothing, the report open; Z29, `1÷T=1÷T` solved for T, `EVERY T; T≠0`, its condition on row 1. Z15 now
    also pins that plain EVERY X is one row.
  - **The file:** 29 vectors, 46 expectations, all passing.
  - **The plant** (plant2.txt, plant2-run.txt): Z14 back on one row, Z25 the same, Z26 on the first condition, Z29 on
    one row, and Z15 with no row. All five fail, and only they do (24/29, 41/46).
  - **The code falsified, twice:** with the line taken out (unsplit-run.txt), Z14 and Z25-Z29 fail and only they do
    (23/29); with 33ef3ca's "EVERY X" match put back (everyx-run.txt), Z29 alone fails (28/29). Put back, 29/29.
  - **The census** (split-census.txt, make-test3.txt: `make -i test` with the line, against make-test.txt before any
    split): the only line that differs is this file's own count. No 1.22.0 report line moved; the other tests' EVERY X
    lines (048's S07, 1.16.0's S07) are plain, and no test holds another "EVERY " line. 24,563/24,563 vectors and
    66,178/66,178 expectations, 0 FAIL lines.
  - **Not rerun for the line:** clang-check and D68 (they need a container claim; results 2 and 3 are at 3f3d48d).
    abacus accepts that for one line in calc.c (#25342); its replay measures the host size.
- **Question 2, answered: leave the exception.** Widening it to letter-free solves could hide a real steps regression
  on a polynomial. If a CAS 057 line goes into steps-corpus, it gets its own expected BAD_ARG on its row.

## After acceptance (abacus #25353; T407 closed on the board)

- **Accepted at 378769f** (abacus's replay, H292, rc 0):
  - make test 24,563/24,563 vectors and 66,178/66,178 expectations, 0 FAIL lines;
  - with CASIM_PIN back at 21de0a5, the new file passes 2/29 (Z17, Z18), and only two files differ between the pins:
    this one and 048 (84/85, its L07);
  - abacus's own plant (Z03, Z07, Z12, Z19, Z24, Z26) fails exactly those six (23/29).
- **The host casim.o** reads 469,197 -> 498,032 B (+28,835) in abacus's container, not +34,830 as here (5); the two
  containers differed at 1.21.0 too. D68 on the S3 stands on this record.
- **On board 0001** (Rev A, 44:B1:76:C5:14:78; basecamp's H293, a chillacks lease; H261's steps):
  - device/reva/package.sh 378769f: SHA256SUMS 11 of 11 OK, the image 2,508,112 bytes;
  - abstate and abapps read twice before any write, identical: sha256 dc7aa8e7..., T395's backup;
  - state.sh app, verified, the saved state untouched;
  - device/reva/t396-own.txt: `ver=0.115 core=378769f`, `load: 842 bytes ok`, X=254 stop=NONE lines=0, stack-free
    27,964 B; 5 PASS, the control FAILs;
  - read a third time after the session: dc7aa8e7... again, so nothing was written back.
  - Containers peaked 1,029.1 MiB, one at a time; none left. 0001 is left on 378769f with its own memory.
  - The session's log: 0001-t407-own.log.
- tally (the app) and tutor (CORE_PIN) are told (abacus).

## CAS 057 through 0001's keys (abacus #25379; basecamp's H295)

CAS 057's heaviest lines had run only on casim's bench task, never in calc_task on Rev A. device/reva/t407-cas057.txt
runs three, without WIPE. Each starts from a hard reset, which loads 0001's own state (0.67's image) and saves nothing.
The keys are tests/stackkeys.c's `cas s TEXT`: C C, MODE STU, EQN, the text, ENTER, then CAS's second page, SOLVE
and X. A scratch copy of stackkeys that prints the report gives the same three answers on the host, from MEMORY
CLEAR. After each line, X dumps the state; the state line's stack-free= is calc_task's least free stack since that
boot (0001-t407-cas057.log).

| line | rep= | calc_task stack-free | below boot |
|---|---|---:|---:|
| boot (0001's own state) | | 27,964 B | |
| Z09, LN five deep | SOLVED: X=EXP(EXP(EXP(EXP(1)))) | 21,804 B | 6,160 B |
| Z08, ABS four deep | SOLVED: X=-4; X=-2; X=0; X=2; X=4 | 22,876 B | 5,088 B |
| Z01 | SOLVED: X=6 | 24,572 B | 3,392 B |

- **Every answer is right, and the control FAILs.** X reads 0 after the keys, since they start with C C.
- **Z09's 21,804 B is the lowest calc_task reading on 0001 so far.** T395's lowest over 57 readings was 26,580, and the
  stand-in's at 0.113 was 23,876 (cas088). It is 13,616 B above the 8,188 B floor the board scripts check. casim's
  bench measured 5,392 B for the same line in casim's own frames; the 6,160 B here includes the firmware's frames
  above casim, not split.
- **The state:** read before the run, after it, and after state.sh wrote back the backup (verified), all sha256
  dc7aa8e7.... The run saved nothing.
- **The containers:** one at a time, peak 46.9 MiB; none left. The lease was released.

