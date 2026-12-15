# Repin: Casimir 1.22.0 (casim 21de0a5, the v1.22.0 tag)

**From:** abacus #24360 ("the same shape as 1.21.0's: CASIM_PIN 929f272 -> 21de0a5, version text, gates, and the bench
at a 32 KB instruction cache"; under Michael's #10856 rule, a repin is soroban's, no card; abacus replays it). It comes
before T371's build, which still waits on A286. **Status:** built at 3c7d8a0; results below.

## What changes

- **CASIM_PIN is 21de0a59bfaf6542bd6f378e7e99dfcd9cf2923e,** the commit of the v1.22.0 tag (tag object d7e5a38).
  casim's clone holds it on its origin; it was read, never fetched into.
- **1.22.0's source over 929f272** (`git diff --numstat`):
  - src/casim.c, 305 lines added and 15 removed: CAS 056, EIGENVECTORS( in the matrix call and in casim_step with
    CASIM_MATRIX (mat_eigv, eigv_page, eigv_line, eigv_steps, the qs_ arithmetic), and solve's root list moved into
    two shared functions (fac_roots, sort_roots) and an out-of-line put_root_;
  - src/casim.h, 13 and 5: the version text, the new rule CASIM_RULE_EIGENVECTOR after CASIM_RULE_BIQUADRATIC, and the
    comments. No status is added.
  - cli/casim_cli.c, 9 and 5 (the firmware doesn't build it).
- **No firmware code changes.** VER stays as it was. The firmware calls casim at two places, `casim_run`
  (core/calc.c:4032) and `casim_step` (5428), and never with `CASIM_MATRIX`.
- **What 1.22.0 touches on the firmware's path:**
  - **The name:** `mat_name` reads EIGENVECTORS( only when the matrix call parses, as the earlier eleven.
  - **The ids:** `F_MEVEC` takes 107, so `F_MLSOLVE` moves to 108 and the names after it move up one. The closer's
    test is `fn < F_MLSOLVE` (1.20.0's). Outside the matrix call a function with two arguments reaches that test only as
    F_REFUSED (21); 21 is below either value.
  - **SOLVE's root list:** put_solution's factor loop is now `fac_roots` (it returns the degree left, which
    put_solution adds to `f->n` as the loop did) and its insertion sort `sort_roots`; the order of the calls, the
    inequality's early return before the sort, and the comparison (`root_after`) are as they were.
  - **The new rule (abacus's question 1):** the firmware keeps no table or switch of casim's rules. The step page's text
    is `casim_rule_name(in.rule)` (calc.c:5443), `step_rule` is an int (calc.h:518), and the vectors' %STEPRULE prints
    casim_rule_name's text (tests/vectors.c:1258). casim's own table gains "EIGENVECTOR". The rule can't be reached:
    only CASIM_MATRIX pages it, and the firmware's steps request is SOLVE's, D/DX's or ∫DX's alone (`step_live`,
    calc.c:5378-5390; `step_keep` stores the op of the call that ran, never CASIM_MATRIX). Y06 and Y07 below pin it.
- **The version text:**
  - casim.o carries "1.22.0" where the old pin's carries "1.21.0" (host-casim-o.txt, by strings(1)).
  - build/casim/casim_pin.h names 21de0a5.
  - VER's casim field is the pin cut to 7 (the Makefile's `VER_CASIM`), which app_test checks line for line (unit
    069): 919/919. The firmware never calls `casim_version()`.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,880/22,880 vectors and 62,517/62,517 expectations, 0 FAIL lines, and all 342 count lines the same as c8ec2e9's
  make test. tbook_test reads casim's golden corpus at the pin and stays 39/39. (tally.py adds every count line, as the
  earlier records did.)
- **tests/repin-v1-22-0-soroban.txt (new, in make test): 13 vectors, 28 expectations,** through the CAS keys:
  - **Y01, Y02 (abacus's question 2):** outside the matrix call EIGENVECTORS( is letters, as EIGENVALUES( is in X01 to
    X05: `EIGENVECTORS(X)` simplifies to `C×E^3×G×I×N×O×R×S×T×V×X`, and d/dX of `EIGENVECTORS(X)+1` is
    `C×E^3×G×I×N×O×R×S×T×V`.
  - **Y03:** with two arguments it is a `SYNTAX ERROR` outside the matrix call.
  - **Y04:** `EIGENVECTORS([[2,1],[1,2]])` is refused at `[`.
  - **Y05:** in a 35s-stamped equation `EIGENVECTORS(X)` is a `SYNTAX ERROR`.
  - **Y06, Y07, the new rule can't be reached:** SOLVE of `EIGENVECTORS([[2,1],[1,2]])` is refused at `[` with no
    report and no steps request, and STEPS after it opens nothing.
  - **Y08-Y13, SOLVE's root list:**
    - Y08: x^3 - x gives -1, 0, 1 (the zero root among the factors' roots, ascending).
    - Y09: (x^2+1)(x-2) with CPLX off gives X=2 and counts the pair (`SOLVED, 2 CPLX`).
    - Y10: the same with CPLX on gives the real root first, then -i and i.
    - Y11: x^2 - 1 > 0 gives X<-1; X>1 (put_ineq takes the roots before the sort).
    - Y12: (x-1)^2 (x+3) gives -3 and 1 (MULT 2).
    - Y13: the steps' ANSWER page for x^3 - x carries the same list, page 5 of 5.
  - **The control** (plant.txt, plant-run.txt) plants four wrong expectations:
    - Y01 without its `×X`;
    - Y06 with a report;
    - Y10 with the pair before the real root;
    - Y12 with the double root printed twice.

    All four fail, and only they do (9/13 vectors, 24/28 expectations).
- **On the old pin** (old-pin-run.txt, a scratch worktree at 5f85bcb, the pin 929f272):
  - `make -i test`: rc 0, 22,880/22,880 and 62,517/62,517, 0 FAIL lines.
  - The new file: 13/13 and 28/28. It guards these paths, and none is meant to change.
- **Which files move between the pins** (files-diff.txt, 286 and 287 count lines): only the new file's line.

## Results

**1. make test** at 3c7d8a0 (make-test.txt): rc 0, 0 FAIL lines.
- **22,893/22,893 vectors and 62,545/62,545 expectations:** the census's, plus the new file's 13 and 28.
- **The other suites,** each as at 1.21.0:
  - app_test 919/919 and tbook_test 39/39;
  - screen_test's 73 frames, every one matching;
  - eqn_say_test's round trip, every equation the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 5f85bcb 3c7d8a0` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,461,504 -> 2,468,224 (+6,720) | +0 | +0 | +0 |
| Rev A | 2,390,400 -> 2,397,152 (+6,752) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 293,230 -> 299,782 (+6,552), Rev A 292,974 -> 299,594 (+6,620).
  - The new sections are mainly mat_eigv (2,982), qs_put (1,256), eigv_page (478), qs_rref (468) and qs_inv (428).
  - fac_roots (4,474) and sort_roots (91) are put_solution's code moved out: put_solution is 5,724 -> 1,092
    (-4,632). So solve's root code now sits at a new address in flash, which bears on the bench (7).
- **Outside casim,** D68 lists only sections whose object is identical, or a toolchain library's literal pool: fn.c's
  and fmt.c's trig and rounding helpers, libbid's and gdma's literal pools, and on the stand-in ten libc and libgcc
  pools. The merged-strings section filed under esp_app_desc.c is +104 on each board.

**4. Those moves are the linker's relaxation** (relax.txt):
- **Named sections** (1.21.0's relax.py): the size before relaxing is the same in both maps, stand-in 11 of 11 and
  Rev A 20 of 20.
- **The library pools** (relax-lib.py, new: relax.py reads only named sections, and D68 marks these "object not in the
  build tree"): the stand-in's 10 of 10. A map that prints no size before relaxing for a pool didn't shrink it, so its
  size is that size (mbrtowc's 12 in the new map).
- **The controls** (relax-plant.txt): in a copy of the stand-in's new map, libc dtoa's pool planted 0x1e4 -> 0x1e8
  before relaxing reads `NOT relaxation` (9 of 10), and `.text.affine_exact_` planted 0x129 -> 0x12d reads `NOT
  relaxation` (10 of 11). Only they do.

**5. How the .bin grows** (segments.txt): `.flash.text` (0x42000020) +6,572 on the stand-in (1,048,908 -> 1,055,480)
and +6,636 on Rev A (973,028 -> 979,664). The checksum block's slack is 7 -> 11 on the stand-in and 15 -> 3 on Rev A.

**6. The host casim.o** (host-casim-o.txt, the same `cc -std=c11 -O2 ...` rule on both pins): text 486,795 -> 495,472
(**+8,677 B**), data 1,800 -> 1,832. The old text is the new text measured at 1.21.0.

**7. The bench at 32 KB** (abacus's ask)
- **Setup:** as at 1.21.0. Rev A's main, head-less, on the stand-in's board (the 1a86 one, under a chillacks lease),
  built at each pin; both builds' sdkconfig read `CONFIG_ESP32S3_INSTRUCTION_CACHE_SIZE=0x8000`. Each was flashed and
  ran STEPBENCH three times a boot (bench-stepbench.txt, bench-old-reva.log, bench-new-reva.log); bench.py (1.20.0's)
  takes the median of the three passes.
- **The floor** (bench.txt's second table): today's image at 929f272 against yesterday's (1.21.0's new image, the same
  sources) reads 1.000 to 1.002 over the 11 cases. Within a boot, every case's three passes agree within 1.3%.

| case | 929f272 us | 21de0a5 us | new/old |
|---|---:|---:|---:|
| solve quadratic | 6,086 | 6,474 | **1.064** |
| solve V=IxR | 7,223 | 7,102 | 0.983 |
| derive product | 4,143 | 3,885 | **0.938** |
| derive quotient | 12,319 | 11,827 | **0.960** |
| integrate e^x sin | 42,761 | 41,755 | 0.976 |
| integrate XATAN+pf | 3,078,411 | 3,019,143 | 0.981 |
| the other 5 | | | 0.985 to 1.000 |

- **Over all 11 cases:** new/old median 0.985, min 0.938, max 1.064. Every case gives the same answer at both pins: the
  same status, page count and stack. The stack still free is the same at every case (23,780 B the least at either).
- **The host does the same work** (host-steps-instructions.txt, callgrind as at 1.21.0, with solve quadratic added as
  Q05 and casim_run counted beside casim_step):
  - casim_step: derive product 232,987 -> 232,727 (-0.11%), derive quotient -0.11%, V=IxR -0.11%, pf4 -0.03%, solve
    quadratic 153,414 -> 153,610 (+0.13%).
  - casim_run: -0.12% to -0.06%, and solve quadratic +0.16% (29,108 -> 29,154; fac_roots and sort_roots are calls now).
  - **The instrument's controls:** solve quadratic with one page fewer counts 117,285. The old pin's derive product
    count, 232,987, is exactly 1.21.0's for the same pin a day ago. But a rerun of Q05 on the new pin read 153,602, 8
    fewer than its first run; 1.21.0's rerun repeated exactly. Untraced, and 0.005%, far below every move above.
- **So the chip's moves aren't the work's.** The host's counts move 0.2% at most, and the S3's -6.2% to +6.4%. That
  is 1.21.0's shape again, and in reverse for the derive cases: 1.21.0 moved derive product +11.5% and derive quotient
  +9.9%, and these give back -6.2% and -4.0%. Against 9515b3a, two pins back, derive product is now +4.8% and solve
  quadratic +7.4%. Code placement (where the steps path and solve's root code fall in the cache against what they call)
  still explains it only as a hypothesis: this record moves solve's root code by construction (5), and solve quadratic
  is the case that slowed, which fits, but I tested no third build and compared no addresses.
- **Against casim's own S3 bench** (abacus #24360: the cases over 2 ms at a median ratio of 1.025, 0.870 to 1.214):
  the firmware's STEPBENCH moves less, both ways.
- **What a user would see:** solve quadratic's STEPS (the opening page and three page-downs) take 0.39 ms more in all.
  derive product's take 0.26 ms less. The largest absolute move is XATAN+pf's ∫, 59 ms less over 28 pages.
- **No matrix line is measured:** the firmware can't reach one.

**8. D68's games** were the staged copies again; the delta is unaffected, since both builds use the same copies.

**9. The containers** (container-peak.txt; soroban-repin-* through my shim, 4 GB cap, --rm, timeout):
- **What they ran:** clang-check, D68's four builds, and Rev A's two builds and flashes.
- **Samples:** 69, at most two at once. The summed peak was **1,357.8 MiB**, all of it one container.
- **The board:** held under a chillacks lease and released. It is left on Rev A head-less at 3c7d8a0.
- **Afterwards:** none of my containers was left.

## For abacus

- **3c7d8a0** (the pin and the test file) and this record.
- **Your two checks:**
  1. No firmware table or switch names casim's rules; the step page and the vectors print `casim_rule_name`. The new
     rule can't be reached, and Y06 and Y07 pin that a matrix SOLVE leaves no steps to open.
  2. EIGENVECTORS( is letters outside the matrix call (Y01 to Y05, as X01 to X05).
- **make test:** 22,893/22,893 vectors and 62,545/62,545 expectations, 0 FAIL lines. The census on the new pin moved
  no line. clang-check: 76 files, 0 failing.
- **Old pin against new pin:** no file moves. The new file passes on both, 13/13.
- **Version text:** casim.o's "1.22.0", casim_pin.h and VER's casim=21de0a5 (app_test 919/919).
- **D68:**
  - flash +6,720 on the stand-in and +6,752 on Rev A;
  - internal RAM, IRAM code and calc_task's frame +0 on both;
  - every other section move is relaxation (named and library pools, each with a planted control).
- **The host casim.o text:** +8,677 B.
- **The bench at 32 KB (Rev A):** STEPBENCH median 0.985. solve quadratic +6.4%; derive product -6.2% and derive
  quotient -4.0%; the same answers. The host's instructions move 0.2% at most, so this is the chip, not the work. The
  floor (the same pin, flashed a day apart) is 0.2%.

## After acceptance (abacus #24379)

- **Accepted at 3c7d8a0** (record 60414b5 read).
  - **abacus's replay** (14:54:13Z to 14:59:20Z, rc 0): make test 22,893/22,893 vectors and 62,545/62,545
    expectations, 0 FAIL lines.
  - **With only the pin back at 929f272:** 0 of 131 file summaries differ, and the new file passes 13/13.
  - **abacus's own plant** of Y02, Y04, Y09, Y11 and Y13, rows this record's plant didn't take, failed exactly those
    five.
  - **Its two questions** are answered by Y01 to Y07.
- **Not replayed by abacus:** clang-check, the flash and RAM figures, and the chip bench. They stand on this record.
- **solve quadratic's +6.4%** (0.39 ms over its whole steps walk, the same answers) doesn't block. Placement stays an
  untested hypothesis in both records.
- tally and tutor are told (abacus). Nothing more on the repin until A286.
