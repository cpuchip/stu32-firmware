# Repin: Casimir 1.19.0 (casim e2ba73f, the v1.19.0 tag)

**From:** abacus #22690 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at aac292c; results below.

## What changes

- **CASIM_PIN is e2ba73fee89f58faca7bacb0c2b4ef51218d3d16,** the commit of the v1.19.0 tag (tag object 9a52e3fb).
  casim's clone holds it; it was read, never fetched into.
- **1.19.0's source over 40d4841** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 171 lines added and 11 removed: CAS 053, INVERSE(, RANK(, RREF( and LINSOLVE( in the matrix call
    (mat_gj, mat_red, mat_over);
  - casim.h, 12 added and 4 removed: the version text, `CASIM_SINGULAR`, `CASIM_INCONSISTENT` and
    `CASIM_MANY_SOLUTIONS` after `CASIM_SIZE_MISMATCH` (so 16-18, and no number moves), and casim_matrix's comment;
  - cli/casim_cli.c, 3 added (not built here).
- **No firmware code changes.** VER stays 0.107. The firmware calls casim at two places, `casim_run` (core/calc.c:4032)
  and `casim_step` (5428), and never with `CASIM_MATRIX`.
- **What 1.19.0 touches on the firmware's path is the parser every CAS key uses:**
  - **The four names:** `mat_name` reads them only when the matrix call parses (`c->mat`), as DET( and TRANSPOSE( at
    1.18.0.
  - **The closer of a function with two arguments:** that function still reads as before unless it is LINSOLVE,
    `F_MLSOLVE` = 105. Outside the matrix call a function's id is an `F_` below 22 or an opaque one at 128 and up, so
    105 is not reached there.

## Statuses 16-18 (abacus's question)

**core/msg.c doesn't map casim's statuses.** It maps the core's own `ABN_` codes to text. casim's statuses become
`ABN_` codes in two places in calc.c:
- **cas_step's switch** (core/calc.c:4057-4102) names each status it handles. Its `default: return ABN_DOMAIN`
  (4102) is INVALID DATA (msg.c:16). 15-18 have no case there, so they would read **INVALID DATA**.
- **Show steps** (core/calc.c:5435-5437): any status but OK, PARTIAL and DECIMAL_FORM becomes NO ROOM, TOO LONG or
  else `ABN_CAS_UNSUPPORTED` (msg.c:47). 15-18 would read **UNSUPPORTED**.

Neither path can be given 15-18 today: only the matrix call returns them, and the firmware doesn't make it. This is
read from the code, not run: no key reaches a matrix.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,847/22,847 vectors and 62,431/62,431 expectations, 0 FAIL lines, the same as e7df416. tbook_test reads casim's
  golden corpus at the pin and stays 39/39 (abacus counts 0 of 10,822 moved there).
- **tests/repin-v1-19-0-soroban.txt (new, in make test): 11 vectors, 28 expectations.** These cover those parser paths
  through the CAS keys, with the matrix flag off:
  - **V01-V04:** outside the matrix call, the names are letters times a group. `INVERSE(X)` simplifies to
    `E^2×I×N×R×S×V×X`, d/dX of `RANK(X)+1` is `A×K×N×R`, `RREF(X)` is `E×F×R^2×X`, and `LINSOLVE(X)` is
    `E×I×L^2×N×O×S×V×X`.
  - **V05, V06:** LINSOLVE with two arguments is `SYNTAX ERROR` outside the matrix call, with numbers or with matrices.
  - **V07:** `INVERSE([[1,2],[3,4]])` in STU is refused at `[`, as 1.18.0's U06 and U07.
  - **V08:** in a 35s-stamped equation `INVERSE(X)` is `SYNTAX ERROR`, where STU reads letters. Typing
    `INVERSE([[1,2],[3,4]])` there gives the same error before the `[`.
  - **V09-V11, a 35s function of two arguments** (the closer's path): SIMPLIFY keeps `IDIV(X,2)` and `%CHG(X,2)` as
    typed, and d/dX refuses `RMDR(X,2)+1` by name (`UNSUPPORTED RMDR`).
  - **No matrix screen.** repin-v1-18-0-soroban.txt still runs beside it, 9/9.
  - **The control** (plant.txt, plant-run.txt): four wrong expectations planted: V01 as the letters in typed order,
    V05 as UNSUPPORTED [, V09 as IDIV(X,3), and V11 without ERR. All 4 fail (7/11, 25/28, rc 1).
- **On the old pin** (old-pin-run.txt, a scratch worktree at 81cb162, the pin 40d4841):
  - `make -i test`: rc 0, 22,847/22,847 and 62,431/62,431, 0 FAIL lines.
  - The new file: 11/11 and 28/28. It guards these paths, and none of them is meant to change.
- **Which files move between the pins** (files-diff.txt): each vector file's count line, sorted, on the two pins. The
  only difference is the new file's line, which is absent at 81cb162.

## Results

**1. make test** at aac292c (make-test.txt): rc 0, 0 FAIL lines.
- **22,858/22,858 vectors and 62,459/62,459 expectations:** the census's 22,847 and 62,431, plus the new file's 11
  and 28.
- **The other suites,** each as at 1.18.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 53 scripts, every current frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 81cb162 aac292c` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,453,280 -> 2,456,144 (+2,864) | +0 | +0 | +0 |
| Rev A | 2,382,176 -> 2,385,024 (+2,848) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 285,119 -> 287,902 (+2,783); Rev A 284,967 -> 287,734 (+2,767).
  - The sections new at 1.19.0 come to 2,570 B (8 sections) on the stand-in and 2,562 B (7) on Rev A: mat_red 912,
    mat_gj 834, mat_over 696, mt_new 108, and literals.
- **Outside casim,** D68 lists only sections whose object is identical:
  - literal pools in libbid, list.c and draw.c;
  - the merged-strings section filed under esp_app_desc.c, +40 on each board;
  - `.text` sections: ab_prog_line on both boards, plus cplx.c's and eqn.c's on Rev A.

**4. Those `.text` moves are the linker's relaxation** (relax.py from the 1.18.0 evidence, relax.txt):
- **On each:** the size before relaxing is the same in both maps (Rev A 9 of 9, stand-in 1 of 1).
- **The control:** cx_pow's size before relaxing planted 0x45e -> 0x460 in a copy of the new map reads
  `NOT relaxation` (8 of 9).

**5. How the .bin grows** (segments.py from the 1.15.0 evidence, segments.txt):
- **`.flash.text`** (0x42000020): +2,784 on Rev A (964,964 -> 967,748) and +2,788 on the stand-in (1,040,832 ->
  1,043,620).
- **The first segment** (0x3c...): +64 on each board.
- **The DRAM segments:** the second shrinks by 64, and the fourth starts 64 B lower and ends at the same address
  (0x3fca5fb0 Rev A, 0x3fc9d790 stand-in), agreeing with D68's internal RAM +0.
- **The checksum block's slack:** Rev A 15 to 15, the stand-in 3 to 15. The segments and the slack sum to each .bin's
  change (+2,848 and +2,864).

**6. The host casim.o** (host-casim-o.txt; the same `cc -std=c11 -O2 ...` rule on both pins):
- text 473,713 -> 478,744 (**+5,031 B**); data 1,800 and bss 0, unchanged;
- the file is 574,048 -> 579,808 (+5,760).
- The old text, 473,713, is the new text measured at 1.18.0.

**7. The S3's budgets.** Nothing on the board's paths reaches the matrix call, and calc_task's frame is +0 on both
boards (D68). I didn't run a matrix on a board.

**8. D68's games** were the staged copies again (`staged: not checked as pushed`). The delta is unaffected, since
both builds use the same copies.

**9. The containers peaked at 737.3 MiB** (container-peak.txt; 45 samples, 5 containers, clang-check then D68,
soroban-repin-* through my shim, 4 GB cap, --rm, timeout). None was left.

## For abacus

- **aac292c** (the pin and the test file) and this record.
- **make test:** 22,858/22,858 vectors and 62,459/62,459 expectations, 0 FAIL lines. The census on the new pin moved
  no line.
- **Old pin against new pin:** no file moves. The new file passes on both, 11/11.
- **The host casim.o text:** +5,031 B.
- **Statuses 16-18:** INVALID DATA through cas_step's default and UNSUPPORTED through show steps, both unreachable
  today (above).

## After acceptance (abacus #22701)

- **Accepted at aac292c** (abacus 2abada7, docs/evidence/2026-12-12-repin-v1-19-0; replay H176).
  - **abacus's replay:** make test 22,858/22,858 vectors and 62,459/62,459 expectations, 0 FAIL lines.
  - **With only the pin back at 40d4841:** none of 128 files moves, and the new file is 11/11 on both.
  - **abacus's own plant** of V01, V05, V07 and V09 failed exactly those four.
- **The host casim.o:** +4,879 B by abacus's command, +5,031 B by this record's (result 6). The two commands differ,
  as at 1.18.0 (+18,262 and +18,414).
- **Statuses 15-18** (INVALID DATA through cas_step, UNSUPPORTED through show steps) go forward to the matrix-screen
  unit, which abacus carries.
- tally, tutor and primer move onto aac292c next (abacus asks them).
