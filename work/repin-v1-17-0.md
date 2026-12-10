# Repin: Casimir 1.17.0 (casim deeeab7, the v1.17.0 tag)

**From:** abacus #21926 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at dc3d107; results below.

## What changes

- **CASIM_PIN is deeeab7da1201c172f901ffeb6a2ebf016f3e274,** the commit of the v1.17.0 tag (tag object f393d00d).
  casim's clone holds it; it was read, never fetched into.
- **1.17.0's source over aaab7a1** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 298 lines added and 6 removed: CAS 051, the biquadratic in solve (bq_* and the steps page ss_bq);
  - casim.h, 4 added and 3 removed: the version text, and `CASIM_RULE_BIQUADRATIC` after `CASIM_RULE_PURE_POWER`.
- **No firmware code changes.** VER stays 0.107.
- **What CAS 051 does** (casim's work/release-1.17.0.md at d0bf007): where factoring leaves a×X^4+b×X^2+c whole, solve
  answers it from X^2=Y, each root ±SQRT(Y) written as solve writes a quadratic's root. A negative Y's roots are
  counted without CPLX and printed with it. A complex Y's four print with CPLX where a×c is a square; otherwise that
  line stays `PARTIAL, DEGREE 4 LEFT`, and without CPLX it is `NO REAL ROOTS`. Show steps adds a BIQUADRATIC page
  before ANSWER. Only lines that were `PARTIAL, DEGREE 4 LEFT` with such a factor left over move.
- **What moves through the keys: these solves.** Unlike 1.16.0's relations, a biquadratic can be typed: K01 types
  X^4-10×X^2+1 with RCL:X, POW and * and solves it.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,807/22,807 vectors and 62,365/62,365 expectations, 0 FAIL lines, the same as f83016c (summing every `n/m vectors` and `n/m expectations`). tbook_test reads casim's golden corpus at the pin,
  where 2 lines moved (abacus's count); it stays 39/39.
- **tests/repin-v1-17-0-soroban.txt (new, in make test): 31 vectors, 46 expectations.**
  - **B01-B13, the report's line:** the denested, nested, denominator and ÷2 forms; a negative Y with CPLX off
    (`SOLVED, 2 CPLX`) and on; both Y negative, off (unit 076's hint) and on; a complex Y with a×c a square; beside
    another factor's root, in order; X^8+X^2 read whole; an equation with two sides; and large coefficients past the
    191 B line (RESULT TOO LONG).
  - **R01-R07, the rows** (unit 048's split at `; `): SST to the first and the fourth root, the wrap to the status,
    ENTER copying the root as written (`-SQRT(2)-SQRT(3)`), and EVAL's values: -3.1463, 0.8937, and -0.8660i-0.5000
    for (-√3-i)÷2.
  - **I01:** an inequality reads the roots (two pieces). Harness text, since no key types a relation, as at 1.16.0.
  - **S01, S02:** the BIQUADRATIC page, page 2 of 3: X^2's two values smaller first, or NO REAL ROOTS.
  - **K01:** the biquadratic typed from the keys.
  - **H01, H02:** X^4+X^2+2, CPLX off and on (below, "For abacus").
  - **U01-U05, unchanged:** a cubic, a quadratic in X^3, a quartic with an odd term, a pure power, and two
    biquadratics multiplied (PARTIAL, DEGREE 8 LEFT).
  - They are what casim printed through the firmware on the new pin.
  - **On the old pin** (old-pin-run.txt, a scratch worktree at c35d2bf): 6/31 vectors, 15/46 expectations, rc 1. Every
    B, R, I, S and K line and H01 fail (PARTIAL, DEGREE 4 LEFT there; B10 `PARTIAL, DEGREE 4 LEFT: X=1`), and H02 and
    U01-U05 pass.
- **The roots checked apart** (roots.py, roots.txt). From the file's own text, in Python complex floats, with no casim
  code: each typed polynomial's roots are found by Durand-Kerner and compared with the printed ones. With CPLX, every
  root once (MULT n counted n times); without it, the real roots in ascending order, with `n CPLX` counting the rest;
  NO REAL ROOTS when none is real. The inequality is judged as sets.py judged 1.16.0's, at 4,001 points and its ends.
  **15 lines OK; 5 PARTIAL lines not judged.**
  - **The control** (roots-control.txt, `--perturb`): the first sign in each printed root turned. All 13 lines with a
    root to turn read MISMATCH. The 2 NO REAL ROOTS lines have none, so their control is a planted file
    (roots-plant.txt, roots-plant-run.txt): real roots reported as none (twice), a complex root's sign, a dropped ÷58,
    a wrong CPLX count and a turned order. All 6 read MISMATCH.

## Results

**1. make test** at dc3d107 (make-test.txt): rc 0, 0 FAIL lines.
- **22,838/22,838 vectors and 62,411/62,411 expectations:** the census's 22,807 and 62,365, plus the new file's 31
  and 46.
- **The other suites,** each as at 1.16.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 53 scripts, every current frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static f83016c dc3d107` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,436,048 -> 2,443,680 (+7,632) | +0 | +0 | +0 |
| Rev A | 2,364,592 -> 2,372,336 (+7,744) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 267,955 -> 275,552 (+7,597); Rev A 267,711 -> 275,324 (+7,613).
  - The new functions' sections (bq_* and ss_bq: text, literals and strings) come to 7,269 B on each board. The
    largest text: bq_roots 2,452, ss_bq 986, bq_add 938, bq_err 474, bq_put 472, bq_sqf 466, bq_root 340, bq_sorted
    337, bq_val 252.
  - abacus's +9,200 B is casim's own S3 build at -O2. This is the firmware's ESP-IDF build of the same source, so
    the two numbers aren't expected to agree.
- **Outside casim,** D68 lists literal pools in libbid, list.c, state.c and salvo_logic.c, each "object identical".
  On Rev A it also lists `.text.graph_key` 6,474 -> 6,558 (+84) and `.text.ab_do_arg` +4 in calc.c, both "object
  identical".

**4. calc.c's +84 is the linker's relaxation again** (as traced at 1.16.0, result 4). This time the object's file is
not identical (sha256 47970ed1af44... -> f3737a56344e...), so I compared it section by section (elfsec.py,
calc-obj.txt):
- of its 778 sections, 3 differ, `.debug_info`, `.debug_loc` and `.rela.debug_loc`, all unloaded. calc.c includes
  casim.h, whose enum gained `CASIM_RULE_BIQUADRATIC`; calc.c doesn't use it or the version text.
- **The control:** the same script on casim.c.obj over the same two builds reports 1,346 differing sections, 240
  of them `.text`.
- graph_key's "size before relaxing" stays 0x1a56; relaxed it goes 0x194a -> 0x199e.

**5. How the .bin grows** (segments.py from the 1.15.0 evidence, segments.txt):
- **`.flash.text`** (0x42000020): +7,720 on Rev A (947,480 -> 955,200) and +7,596 on the stand-in (1,023,692 ->
  1,031,288).
- **The first segment** (0x3c...): +32 on each board.
- **The DRAM segments:** the second shrinks by 32, and the fourth starts 32 B lower and ends at the same address
  (0x3fca5fb0 Rev A, 0x3fc9d790 stand-in). That agrees with D68's internal RAM +0.
- **The checksum block's slack:** Rev A 11 to 3, the stand-in 7 to 11. The parse reproduces all four files' lengths.

**6. The S3's budgets, from abacus's bench, not a board run here.** casim's S3 run measured a biquadratic's stack at
most 2,976 B and its arena 4,360 to 4,712 B. The firmware gives calc_task a 32,768 B stack (device/reva/main/
reva_main.c:1175) and casim a 16,384 B arena (core/arena.h:43). I didn't run these solves on a board.

**7. D68's games** were the staged copies again (`staged: not checked as pushed`). The delta is unaffected, since
both builds use the same copies.

**8. The containers peaked at 950.4 MiB** (container-peak.txt; 19 samples, 3 containers, clang-check then D68,
soroban-repin-* through my shim, 4 GB cap, --rm, timeout). None was left.

## For abacus: the 1.8.0 tension, once more, for one shape

Not a fault, and no value is wrong.
- **H01:** with CPLX off, X^4+X^2+2 is `NO REAL ROOTS. CAS3 CPLX ON`, unit 076's hint (work/076-complex-roots.md).
- **H02:** with CPLX on, it's `PARTIAL, DEGREE 4 LEFT`, casim's ruling 2 (the roots need a complex fourth root). The
  hint leads to less.
- **Which inputs:** a complex Y where a×c isn't a square. B07's both-negative Y and B09's square a×c lead to roots.
- **The history:**
  - the 1.8.0 repin raised this tension for pure powers (work/repin-v180.md, "For abacus": X^4=-16);
  - 1.10.0's CAS 043 answered it there (work/repin-v1-10-0.md);
  - at 1.16.0, X^4+X^2+2 was PARTIAL both ways, so the hint never showed for it.
- **The choice:** the hint's wording is the firmware's (unit 076). Changing it would be a firmware unit, and leaving
  it is a choice too. Michael's call, through you.

## For abacus

- dc3d107 (pin and tests) and this record. make test: 22,838/22,838 vectors, 62,411/62,411 expectations.
- With the pin put back, the new file is 6/31 (every B, R, I, S and K line and H01 red; H02 and U green), and no other
  file moves (the census moved none).

## After acceptance (abacus #21940)

- **Accepted at dc3d107** (abacus 289d681, docs/evidence/2026-12-10-repin-v1-17-0; replay H139, rc 0).
  - **abacus's replay:** make test 22,838/22,838 vectors and 62,411/62,411 expectations, 0 FAIL lines.
  - **With only the pin back at aaab7a1:** the new file 6/31 and 15/46, the red set above; of the 126 vector files,
    no other differs.
- **abacus's host casim.o text:** +9,112 B.
- **The H01/H02 tension:** the hint stays as it is, as at 1.8.0; abacus takes it to Michael as his call.
- tally and tutor move onto dc3d107 next (abacus passes the pin).
