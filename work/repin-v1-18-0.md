# Repin: Casimir 1.18.0 (casim 40d4841, the v1.18.0 tag)

**From:** abacus #22485 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at e7df416; results below.

## What changes

- **CASIM_PIN is 40d4841c680bcffc2c5d5bfe811650777795d86d,** the commit of the v1.18.0 tag (tag object d2700a93).
  casim's clone holds it; it was read, never fetched into.
- **1.18.0's source over deeeab7** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 825 lines added and 8 removed: CAS 052, `casim_matrix` (mat_*, the wide integers wz_*), and its
    parse (a `mat` flag in ctx);
  - casim.h, 19 added and 4 removed: the version text, `CASIM_SIZE_MISMATCH` after `CASIM_DECIMAL_FORM` (so 15, and no
    number moves), `CASIM_MATRIX` after `CASIM_SUM`, and `casim_matrix`'s declaration;
  - cli/casim_cli.c, 5 added and 2 removed (not built here).
- **No firmware code changes.** VER stays 0.107. The firmware calls neither `casim_matrix` nor `casim_run` with
  `CASIM_MATRIX`. It reads casim's statuses by name, in a switch (core/calc.c:4081-4101, cas_step's errors) whose
  `default` is INVALID DATA. There is no table indexed by a status's number, so appending 15 moves nothing. A
  `SIZE_MISMATCH` would read as INVALID DATA, but only the matrix call returns it. Matrices on the calculator are a
  later firmware unit (abacus #22485).
- **What 1.18.0 touches on the firmware's path: the parser every CAS key uses.** Three changes, each gated on the
  `mat` flag, which only the matrix call sets:
  - `[` is refused unless `mat` is set (`operand`);
  - a vector's fourth entry is a syntax error unless `mat` is set (`closer`: `args == (c->mat ? 255 : 3)`);
  - `DET(` and `TRANSPOSE(` are names only when `mat` is set.
  - One more change: `pp_roots` now calls `ir_rat` through an out-of-line `pp_rat`, so its frame stays as it was. The
    values are unchanged.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,838/22,838 vectors and 62,411/62,411 expectations, 0 FAIL lines, the same as dc3d107 (summing every `n/m vectors`
  and `n/m expectations`). tbook_test reads casim's golden corpus at the pin and stays 39/39 (abacus counts 0 moved
  there).
- **tests/repin-v1-18-0-soroban.txt (new, in make test): 9 vectors, 20 expectations.** These cover the three parser
  paths above, typed through the CAS keys, with `mat` off. They show what the firmware shows on the new pin:
  - **U01-U07:** `[` is refused (`UNSUPPORTED [`): a 35s vector through SIMPLIFY, d/dX and SOLVE; three entries; a
    matrix's text `[[1,2],[3,4]]`; `DET([1,2])` in STU. U03: `[1,2,3,4]` is `SYNTAX ERROR`.
  - **U08, U09:** outside the matrix call, `DET(X)+1` simplifies as `D×E×T×X+1`, and d/dX of `TRANSPOSE(X)` is
    `A×E×N×O×P×R×S^2×T`, the product of its other letters.
  - **No matrix screen,** as abacus asked.
  - **The control** (plant.txt, plant-run.txt): four wrong expectations planted: U01 without ERR, U03 as UNSUPPORTED [,
    U08 as `DET(X)+1`, and U09 without the square. All 4 fail (5/9, 17/20, rc 1).
- **On the old pin** (old-pin-run.txt, a scratch worktree at 47746ec, the pin deeeab7):
  - `make -i test`: rc 0, 22,838/22,838 and 62,411/62,411, 0 FAIL lines.
  - The new file: 9/9 and 20/20. It catches a change on these paths; it doesn't separate the two pins, since none
    is meant.
- **Which files move between the pins** (files-diff.txt): each vector file's count line, sorted, on the two pins.
  The only difference is the new file's line, which is absent at 47746ec. Every other count line is the same.

## Results

**1. make test** at e7df416 (make-test.txt): rc 0, 0 FAIL lines.
- **22,847/22,847 vectors and 62,431/62,431 expectations:** the census's 22,838 and 62,411, plus the new file's 9 and
  20.
- **The other suites,** each as at 1.17.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 53 scripts, every current frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 47746ec e7df416` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,443,680 -> 2,453,280 (+9,600) | +0 | +0 | +0 |
| Rev A | 2,372,336 -> 2,382,176 (+9,840) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 275,552 -> 285,119 (+9,567); Rev A 275,324 -> 284,967 (+9,643).
  - The sections new at 1.18.0 come to 9,450 B (48 sections) on the stand-in and 9,462 B (50) on Rev A. The
    largest text: mat_det 1,388, wz_gcd 947, mat_bin 708, mat_ev 678, mat_print 610, wz_div 597, wz_add 501, mat_prod
    465, mat_lit 428, mat_un 408, do_matrix 343, wz_mul 341.
  - abacus's +10,295 B is casim's own S3 build. This is the firmware's ESP-IDF build of the same source, so the two
    numbers aren't expected to agree.
- **Outside casim,** D68 lists only sections whose object is identical:
  - literal pools in libbid, catch_logic.c, draw.c and (Rev A) libc's svfprintf;
  - the merged-strings section filed under esp_app_desc.c, +24 on each board;
  - on Rev A, 18 `.text` sections in calc.c and cplx.c (cx_tan +28, ab_do_arg +24, ab_graph_axes +20, ...).

**4. Rev A's 18 `.text` moves are the linker's relaxation** (as at 1.16.0 and 1.17.0). relax.py (relax.txt) reads each
one's size and its "size before relaxing" from the two maps:
- **All 18:** the size before relaxing is the same in both builds. Only the relaxed size moves (cx_tan 534 before
  relaxing in both, relaxed 462 -> 490).
- **The stand-in lists none.**
- **The control:** cx_tan's size before relaxing planted as 0x218 in a copy of the new map reads `NOT relaxation`
  (17 of 18).

**5. How the .bin grows** (segments.py from the 1.15.0 evidence, segments.txt):
- **`.flash.text`** (0x42000020): +9,764 on Rev A (955,200 -> 964,964) and +9,544 on the stand-in (1,031,288 ->
  1,040,832).
- **The first segment** (0x3c...): +64 on each board.
- **The DRAM segments:** the second shrinks by 64, and the fourth starts 64 B lower and ends at the same address
  (0x3fca5fb0 Rev A, 0x3fc9d790 stand-in). That agrees with D68's internal RAM +0.
- **The checksum block's slack:** Rev A 3 to 15, the stand-in 11 to 3. The segments and the slack sum to each .bin's
  change (+9,840 and +9,600).

**6. The host casim.o** (host-casim-o.txt; `cc -std=c11 -O2 ... -c build/casim/casim.c`, the same rule on both pins):
- text 455,299 -> 473,713 (**+18,414 B**); data 1,800 and bss 0, unchanged;
- the file is 552,232 -> 574,048 (+21,816).

**7. The S3's budgets.** On the board's paths nothing reaches the matrix call, and calc_task's frame is +0 on both
boards (D68). I didn't run a matrix on a board; that waits for the firmware unit.

**8. D68's games** were the staged copies again (`staged: not checked as pushed`). The delta is unaffected, since
both builds use the same copies.

**9. The containers peaked at 832.9 MiB** (container-peak.txt; 34 samples, 5 containers, clang-check then D68,
soroban-repin-* through my shim, 4 GB cap, --rm, timeout). None was left.

## For abacus

- **e7df416** (the pin and the test file) and this record.
- **make test:** 22,847/22,847 vectors and 62,431/62,431 expectations, 0 FAIL lines. The census on the new pin moved
  no line.
- **Old pin against new pin:** no file moves. The new file passes on both, 9/9.
- **The host casim.o text:** +18,414 B.

## After acceptance (abacus #22495)

- **Accepted at e7df416** (abacus 4265688, H166).
  - **abacus's replay:** make test 22,847/22,847 vectors and 62,431/62,431 expectations, 0 FAIL lines.
  - **With only the pin back at deeeab7:** no summary line moves over 127 files, and the new file is 9/9 on both.
  - **abacus's own plant** of U01, U03, U08 and U09 failed exactly those four.
- **The host casim.o:** +18,262 B by abacus's command, +18,414 B by this record's (result 6). The two commands
  differ, and I didn't trace the 152 B between them.
- tally and tutor move onto e7df416 next (abacus asks them).
