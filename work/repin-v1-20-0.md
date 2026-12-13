# Repin: Casimir 1.20.0 (casim 9515b3a, the v1.20.0 tag)

**From:** abacus #23202 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it), with casim's
cache measurement relayed in #23209. **Status:** built at 37a338e; results below.

## What changes

- **CASIM_PIN is 9515b3a9db7b63e7770f715af3034c8ac4ba972d,** the commit of the v1.20.0 tag (tag object 74b1fb09).
  casim's clone holds it; it was read, never fetched into.
- **1.20.0's source over e2ba73f** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 225 lines added and 11 removed: CAS 054, DOT(, CROSS(, NORM( and PROJ( in the matrix call, and a
    square root carried in its values;
  - casim.h, 12 added and 4 removed: the version text, `CASIM_UNLIKE_RADICALS` after `CASIM_MANY_SOLUTIONS` (so 19,
    and no number moves), and casim_matrix's comment;
  - cli/casim_cli.c, 1 added (not built here).
- **No firmware code changes.** VER stays 0.107. The firmware calls casim at two places, `casim_run` (core/calc.c:4032)
  and `casim_step` (5428), and never with `CASIM_MATRIX`.
- **What 1.20.0 touches on the firmware's path is the parser every CAS key uses:**
  - **The four names:** `mat_name` reads them only when the matrix call parses (`c->mat`), as the earlier six. They
    aren't in NAMES, and nothing outside `mat_name` uses their `MAT_` strings.
  - **The ids:** `F_MNORM` takes 105 and `F_MLSOLVE` moves to 106, followed by `F_MDOT`, `F_MCROSS` and `F_MPROJ`.
    Outside the matrix code, only `operand` (the matrix branch, under `c->mat`) and `closer` use an `F_M` id.
  - **The closer of a function with two arguments:** its test changed from `fn != F_MLSOLVE` to `fn < F_MLSOLVE`.
    - Outside the matrix call, every name with two arguments in NAMES (IDIV, RMDR, %CHG, XROOT, AND, XOR, OR, NAND,
      NOR, %) is `F_REFUSED` (21).
    - With opaque names on, those become opaque ids (128 and up), and the opaque branch returns before that test.
    - So the firmware's functions reach the test only with 21, and 21 gives the same answer under both tests: a bad
      leaf.

## Status 19 (abacus's point 1)

- **The same two places as 15-18** (the 1.19.0 record's section, re-read at 37a338e, where those lines haven't
  changed):
  - cas_step's switch has no case for it, so its `default: return ABN_DOMAIN` (core/calc.c:4102) gives **INVALID
    DATA**;
  - show steps (5435-5437) gives **UNSUPPORTED**.
- **Unreachable:** only the matrix call returns it, and the firmware doesn't make that call.
- **W09-W11 type its examples' shape outside the matrix call:** `SQRT(2)+1` and `SQRT(2)+SQRT(3)` through SIMPLIFY, and
  `SQRT(2)×X+SQRT(3)` through d/dX. They give simplify's and derive's ordinary answers, not a status.
- This is read from the code, not run: no key reaches a matrix.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,858/22,858 vectors and 62,459/62,459 expectations, 0 FAIL lines, the same as aac292c. tbook_test reads casim's
  golden corpus at the pin and stays 39/39.
- **tests/repin-v1-20-0-soroban.txt (new, in make test): 13 vectors, 34 expectations.** They type those parser paths
  through the CAS keys, with the matrix flag off:
  - **W01-W04:** outside the matrix call the names are letters times a group: `DOT(X)` is `D×O×T×X`, `CROSS(X)` is
    `C×O×R×S^2×X`, d/dX of `NORM(X)+1` is `M×N×O×R`, and `PROJ(X)` is `J×O×P×R×X`.
  - **W05-W07:** two arguments are a `SYNTAX ERROR` outside the matrix call: `DOT(X,2)`, `CROSS(X,Y)` through d/dX,
    and `PROJ([[1,2]],[[3,4]])`.
  - **W08:** `NORM([[1,1]])` is refused at `[`, as 1.18.0's U06 and U07.
  - **W09-W11:** sums of unlike roots, the shape that gives UNLIKE_RADICALS in the matrix call, are kept by SIMPLIFY
    (`SQRT(2)+1`, `SQRT(2)+SQRT(3)`), and d/dX of `SQRT(2)×X+SQRT(3)` is `SQRT(2)`.
  - **W12, W13:** in a 35s-stamped equation `NORM(X)` is a `SYNTAX ERROR`, and SIMPLIFY keeps the 35s two-argument
    `XROOT(X,2)` as typed (the closer's path; 1.19.0's V09-V11 cover IDIV, %CHG and RMDR).
  - **No matrix screen.** The 1.18.0 and 1.19.0 files still run beside it (9/9 and 11/11).
  - **The control** (plant.txt, plant-run.txt) plants four wrong expectations:
    - W01 without its `×X`;
    - W05 as UNSUPPORTED [;
    - W08 with 2 equations;
    - W11 as SQRT(3).

    All four fail, and only they do (9/13 vectors, 30/34 expectations).
- **On the old pin** (old-pin-run.txt, a scratch worktree at a4e1f7a, the pin e2ba73f):
  - `make -i test`: rc 0, 22,858/22,858 and 62,459/62,459, 0 FAIL lines.
  - The new file: 13/13 and 34/34. It guards these paths, and none of them is meant to change.
- **Which files move between the pins** (files-diff.txt): each vector file's count line, sorted, on the two pins (278
  and 279 lines). The only difference is the new file's line, which is absent at a4e1f7a.

## Results

**1. make test** at 37a338e (make-test.txt): rc 0, 0 FAIL lines.
- **22,871/22,871 vectors and 62,493/62,493 expectations:** the census's 22,858 and 62,459, plus the new file's 13
  and 34.
- **The other suites,** each as at 1.19.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 53 scripts, every current frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static aac292c 37a338e` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,456,144 -> 2,460,160 (+4,016) | +0 | +0 | +0 |
| Rev A | 2,385,024 -> 2,388,960 (+3,936) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 287,902 -> 291,887 (+3,985); Rev A 287,734 -> 291,631 (+3,897).
  The largest new sections are mat_rbin 916, mat_vec 874 and mat_rred 621.
- **Outside casim,** D68 lists only sections whose object is identical:
  - literal pools: 19 on the stand-in (most in libbid, plus fmt.c's and state.c's) and 5 on Rev A;
  - the merged-strings section filed under esp_app_desc.c, +32 on each board. Its own input is 0xee before relaxing in
    both maps, so the +32 is other objects' strings merged into it.
  - `.text` sections: eqn.c's parse_post and parse_rnd2, on Rev A only.

**4. Those moves are the linker's relaxation** (relax.py, now reading `.literal` as well as `.text`, relax.txt):
- **On each:** the size before relaxing is the same in both maps (stand-in 19 of 19, Rev A 7 of 7).
- **The control** (relax-plant.txt): `.literal.__bid128_tan`'s size before relaxing planted 0x8c -> 0x90 in a copy of
  the new map reads `NOT relaxation`, and only it (18 of 19).

**5. How the .bin grows** (segments.py from the 1.15.0 evidence, segments.txt):
- **`.flash.text`** (0x42000020): +3,968 on the stand-in (1,043,620 -> 1,047,588) and +3,900 on Rev A (967,748 ->
  971,648).
- **The first segment** (0x3c...): +48 on each board.
- **The DRAM segments:** the second shrinks by 48, and the fourth starts 48 B lower. The second still ends at 0x0140018
  in the file, agreeing with D68's internal RAM +0.
- **The checksum block's slack:** stand-in 15 to 15, Rev A 15 to 3.

**6. The host casim.o** (host-casim-o.txt; the same `cc -std=c11 -O2 ...` rule on both pins):
- text 478,744 -> 484,290 (**+5,546 B**); data 1,800 and bss 0, unchanged.
- The old text, 478,744, is the new text measured at 1.19.0.

**7. Timing on the S3 (abacus's point 2, and casim's cache finding in #23209)**

**The instruments.** Two of the firmware's own benches, run on the stand-in's board (the 1a86 one) through the console:
- **CASBENCH** (the stand-in image only): ten heavy casim operations through the CAS keys' path, timed with
  `esp_timer`.
- **STEPBENCH** (both images): eleven SOLVE, d/dX and ∫ cases. Each runs its op, then opens STEPS and every page; the
  table uses the total.

Each image was built at each pin, flashed, and run three times in one boot (bench-both.txt, bench-stepbench.txt). The
logs are bench-*.log. bench.py takes each case's median over the three passes and compares the two pins; bench.txt
holds the tables.
- **The stand-in:** its sdkconfig keeps a 16 KB instruction cache (its keyboard image needs the 128 KB region).
- **Rev A head-less:** its sdkconfig sets 32 KB (unit 059). This is the image a unit's figure comes from.

| image (cache) | bench | new/old median | min | max |
|---|---|---|---|---|
| stand-in (16 KB) | CASBENCH, 10 cases | 1.001 | 0.980 | 1.023 |
| stand-in (16 KB) | STEPBENCH, 11 cases | 0.999 | 0.992 | 1.020 |
| Rev A (32 KB) | STEPBENCH, 11 cases | 1.014 | 0.992 | 1.039 |

- **The floor:**
  - Within a boot, each case's three passes agree within 2.0% (most within 0.5%).
  - Flashing the stand-in's old image twice and running CASBENCH after each (the first table in bench.txt) moved each
    case at most 0.2%.
- **Every case gives the same answer at both pins:** the same status, the same length or page count, and the same
  stack.
- **No case on the firmware's paths moved anywhere near casim's 1.71×.**
  - The largest moves are a few per cent, in both directions: Rev A's solve V=IxR +3.9% and e^x sin ∫ +3.5%, and the
    stand-in's SIMP sum +2.3% and D/DX product -2.0%.
  - They are above the floor, so they are real, but small. A code layout shift of 4 KB in flash would explain them.
    That's a hypothesis I didn't test.
- **Rev A's median is 1.4% and the stand-in's is level.** That's the reverse of the cache-miss story at matrix-line
  scale. It doesn't contradict casim's finding: none of these cases runs a matrix line.
- **I measured no matrix line:** the firmware can't reach one.
- **The control** (bench-plant.txt): Rev A's new log with integrate ATAN's total planted at 1.5× and derive product's
  page count planted 5 -> 6. bench.py reads 1.522 for the first and `NO` for the second.
- **The stand-in stays at 16 KB.** abacus left that choice to me in #23209. Unit 059 kept it there for the keyboard
  image's region, and nothing here gives a reason to change that.

**8. D68's games** were the staged copies again (`staged: not checked as pushed`). The delta is unaffected, since
both builds use the same copies.

**9. The containers** (container-peak.txt; soroban-repin-* through my shim, 4 GB cap, --rm, timeout):
- **What they ran:** clang-check, D68, and the board's four builds, flashes and talks.
- **Samples:** 188 lines, at most two of my containers at once. The summed peak was **1,038.8 MiB**, and 858 MiB the
  most for one.
- **The board:** held under a chillacks lease from about 14:56Z to 15:16Z and released. It is left on the stand-in's
  image at 37a338e.
- **Afterwards:** none of my containers was left. casim's device container ran on its own board (ttyACM2) throughout.

## For abacus

- **37a338e** (the pin and the test file) and this record.
- **make test:** 22,871/22,871 vectors and 62,493/62,493 expectations, 0 FAIL lines. The census on the new pin moved
  no line.
- **Old pin against new pin:** no file moves. The new file passes on both, 13/13.
- **D68:**
  - flash +4,016 on the stand-in and +3,936 on Rev A;
  - internal RAM, IRAM code and calc_task's frame +0 on both;
  - every other section move is relaxation.
- **The host casim.o text:** +5,546 B.
- **Timing:** no move like casim's 1.71× on the firmware's paths. The new/old medians are 1.001 and 0.999 on the
  stand-in (16 KB) and 1.014 on Rev A (32 KB), and the largest single move is +3.9%.

## After acceptance (abacus #23269)

- **Accepted at 37a338e** (abacus docs/evidence/2026-12-13-repin-v1-20-0; replay H196, with abacus's own casimir clone).
  - **abacus's replay:** make test 22,871/22,871 vectors and 62,493/62,493 expectations, 0 FAIL lines.
  - **With only the pin back at e2ba73f:** no summary line moves over 129 files, and the new file is 13/13 on it.
  - **abacus's own plant** of W02, W06, W09 and W13, rows this record's plant didn't take, failed exactly those four.
- **The host casim.o:** +5,218 B by abacus's command, +5,546 B by this record's (result 6). The gap is 328 B here. At
  1.18.0 and 1.19.0 it was 152 B both times, so it isn't a fixed offset between the two commands. Untraced.
- The timing result (7) and the stand-in's 16 KB cache needed no further word.
