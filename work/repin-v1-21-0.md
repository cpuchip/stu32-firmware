# Repin: Casimir 1.21.0 (casim 929f272, the v1.21.0 tag)

**From:** abacus #23748 ("as at 1.20.0: version text, gates, and the bench at 32 KB icache"; under Michael's #10856
rule, a repin is soroban's, no card; abacus replays it). **Status:** built at c8ec2e9; results below.

## What changes

- **CASIM_PIN is 929f272494d0cc520529656a4468334d02b1762b,** the commit of the v1.21.0 tag (tag object 85b3b71).
  casim's clone holds it; it was read, never fetched into.
- **1.21.0's source over 9515b3a** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 94 lines added and 4 removed: CAS 055, EIGENVALUES( in the matrix call (mat_eig, mat_charpoly);
  - casim.h, 2 and 2: the version text only. No status is added.
  - cli/casim_cli.c is unchanged.
- **No firmware code changes.** VER stays 0.107. The firmware calls casim at two places, `casim_run` (core/calc.c:4032)
  and `casim_step` (5428), and never with `CASIM_MATRIX`.
- **What 1.21.0 touches on the firmware's path:**
  - **The name:** `mat_name` reads EIGENVALUES( only when the matrix call parses (`c->mat`), as the earlier ten.
  - **The ids:** `F_MEIG` takes 106, so `F_MLSOLVE` moves to 107 and the names after it move up one. The closer's
    test is `fn < F_MLSOLVE` (1.20.0's). Outside the matrix call, a function with two arguments reaches that test only
    as F_REFUSED (21): the opaque ones (128 and up) return before it. 21 is below either value.
  - **ctx's `sub_count`** (SUBST's count of replacements) now shares a union with the matrix call's `mat_angle`.
    - The union is one int, the size of the old field, so ctx keeps its size.
    - The count's one visible use: a replacement holding RAND or SEED is refused when the count is above one
      (CAN'T COPY RAND).
    - casim's comment gives the reason the two never meet: the matrix call sets no `sub_val`, and SUBST never runs
      the matrix call.
  - **run_'s `CASIM_MATRIX` case** now clears the complex bit in model 33. The firmware never makes that call.
- **The version text:**
  - casim.o carries "1.21.0" where the old pin's carries "1.20.0" (host-casim-o.txt, by strings(1)).
  - build/casim/casim_pin.h names 929f272.
  - VER's casim field is the pin cut to 7 (the Makefile's `VER_CASIM`), which app_test checks line for line (unit
    069): 919/919. The firmware never calls `casim_version()`.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,871/22,871 vectors and 62,493/62,493 expectations, 0 FAIL lines, the same as 37a338e. tbook_test reads casim's
  golden corpus at the pin and stays 39/39.
- **tests/repin-v1-21-0-soroban.txt (new, in make test): 9 vectors, 24 expectations,** through the CAS keys:
  - **X01, X02:** outside the matrix call EIGENVALUES( is letters: `EIGENVALUES(X)` simplifies to
    `A×E^3×G×I×L×N×S×U×V×X`, and d/dX of `EIGENVALUES(X)+1` is `A×E^3×G×I×L×N×S×U×V`.
  - **X03:** with two arguments it is a `SYNTAX ERROR` outside the matrix call.
  - **X04:** `EIGENVALUES([[1,2],[3,4]])` is refused at `[`.
  - **X05:** in a 35s-stamped equation `EIGENVALUES(X)` is a `SYNTAX ERROR`.
  - **X06-X09, SUBST's count** (the union's other half):
    - X06: a draw replacing one X is kept (`1+RAND`).
    - X07: replacing three X it is refused (`CAN'T COPY RAND`). work/cas004-vectors.txt's K13 has the case of two.
    - X08: the same three take a replacement that isn't a draw.
    - X09: two Y and one X take a draw (`2×Y+RAND`), so only the replaced variable counts.
  - **The control** (plant.txt, plant-run.txt) plants four wrong expectations:
    - X01 without its `×X`;
    - X03 as UNSUPPORTED [;
    - X07 with no error;
    - X09 as `Y+Y+RAND`.

    All four fail, and only they do (5/9 vectors, 20/24 expectations).
- **On the old pin** (old-pin-run.txt, a scratch worktree at c65abb0, the pin 9515b3a):
  - `make -i test`: rc 0, 22,871/22,871 and 62,493/62,493, 0 FAIL lines.
  - The new file: 9/9 and 24/24. It guards these paths, and none is meant to change.
- **Which files move between the pins** (files-diff.txt, 279 and 280 count lines): only the new file's line, absent
  at c65abb0.

## Results

**1. make test** at c8ec2e9 (make-test.txt): rc 0, 0 FAIL lines.
- **22,880/22,880 vectors and 62,517/62,517 expectations:** the census's, plus the new file's 9 and 24.
- **The other suites,** each as at 1.20.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 53 scripts, every current frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static c65abb0 c8ec2e9` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,460,160 -> 2,461,504 (+1,344) | +0 | +0 | +0 |
| Rev A | 2,388,960 -> 2,390,400 (+1,440) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): +1,343 on each board (stand-in 291,887 -> 293,230, Rev A 291,631 ->
  292,974). The new sections are mainly mat_eig (582) and mat_charpoly (565).
- **Outside casim,** D68 lists only sections whose object is identical: literal pools, fn.c's affine_exact_ and
  prob_args, and Rev A's round12. The merged-strings section filed under esp_app_desc.c is +36 on each board.

**4. Those moves are the linker's relaxation** (relax.py from the 1.20.0 evidence, relax.txt):
- **On each:** the size before relaxing is the same in both maps (stand-in 12 of 12, Rev A 5 of 5).
- **The control** (relax-plant.txt): `.text.round12`'s size before relaxing planted 0xf4 -> 0xf8 in a copy of Rev A's
  new map reads `NOT relaxation`, and only it (4 of 5).

**5. How the .bin grows** (segments.txt): `.flash.text` (0x42000020) +1,320 on the stand-in (1,047,588 -> 1,048,908)
and +1,380 on Rev A (971,648 -> 973,028). The checksum block's slack is 15 -> 7 on the stand-in and 3 -> 15 on Rev A.

**6. The host casim.o** (host-casim-o.txt, the same `cc -std=c11 -O2 ...` rule on both pins): text 484,290 -> 486,795
(**+2,505 B**). The old text is the new text measured at 1.20.0.

**7. The bench at 32 KB** (abacus's ask)
- **Setup:**
  - Rev A's main, head-less, on the stand-in's board (the 1a86 one, under a chillacks lease).
  - Built at each pin. Both builds' sdkconfig read `CONFIG_ESP32S3_INSTRUCTION_CACHE_SIZE=0x8000`.
  - Each was flashed and run three times a boot (bench-stepbench.txt, bench-old-reva.log, bench-new-reva.log).
  - STEPBENCH times eleven SOLVE, d/dX and ∫ cases' STEPS: the opening page and every page down. Rev A's head-less
    main has STEPBENCH and not CASBENCH (1.20.0's record).
  - bench.py (1.20.0's, with its planted control there) takes the median of the three passes.
- **The floor** (bench.txt's second table):
  - Rev A at 9515b3a, flashed yesterday for 1.20.0 and again today, built from the same sources. Today's old pin
    against yesterday's new pin reads 0.998 to 1.001 over the 11 cases.
  - Within a boot, every case's three passes agree within 1.4%.

| case | 9515b3a us | 929f272 us | new/old |
|---|---:|---:|---:|
| derive product | 3,708 | 4,136 | **1.115** |
| derive quotient | 11,191 | 12,300 | **1.099** |
| integrate e^x sin | 40,966 | 42,730 | 1.043 |
| solve V=IxR | 6,993 | 7,222 | 1.033 |
| the other 7 | | | 1.000 to 1.024 |

- **Over all 11 cases:** new/old median 1.019, min 1.000, max 1.115. Every case gives the same answer at both pins:
  the same status, page count and stack.
- **The host does the same work** (host-steps-instructions.txt):
  - **How it was counted:** STEPBENCH's derive product, derive quotient, solve V=IxR and integrate pf4 (the open only)
    were typed as vectors through the keys, STEPS and every page, with page counts matching the board's (5, 13, 3,
    22). Under callgrind, I counted instructions inside `casim_step` at both pins.
  - **The counts:** derive product 232,792 -> 232,987 (+0.08%); derive quotient 899,410 -> 900,229 (+0.09%); V=IxR
    +0.12%; pf4 +0.03%.
  - **The instrument's control:** derive product with one page fewer counts 168,912, and a rerun repeats 232,987
    exactly.
- **So the S3's +11.5% isn't more work.** Something in how the chip runs the same instructions changed. That is the
  shape casim traced at 1.20.0 to instruction-cache misses at 16 KB. Here the cache is already 32 KB:
  - The 1.20.0 bench at 32 KB moved these two cases +2.2% and +2.4%.
  - This one moves them +11.5% and +9.9%, after 1,380 more bytes of flash code on Rev A.
  - That code placement (where the steps code falls in the cache against what it calls) explains it is a hypothesis.
    I didn't test it: no map comparison of the steps path's addresses, and no third build moving the code.
- **What a user would see:** derive product's STEPS (the opening page and four page-downs) take 0.43 ms more in all. Its slowest page is
  1.06 ms at either pin. The largest absolute move is e^x sin's ∫, +1.8 ms over seven pages.
- **No matrix line is measured:** the firmware can't reach one.

**8. D68's games** were the staged copies again; the delta is unaffected, since both builds use the same copies.

**9. The containers** (container-peak.txt; soroban-repin-* through my shim, 4 GB cap, --rm, timeout):
- **What they ran:** Rev A's two builds, flashes and talks, clang-check and D68.
- **Samples:** 74, at most two at once. The summed peak was **1,263.9 MiB**, and 889.7 MiB the most for one.
- **The board:** held under a chillacks lease and released. It is left on Rev A head-less at c8ec2e9.
- **Afterwards:** none of my containers was left.

## For abacus

- **c8ec2e9** (the pin and the test file) and this record.
- **make test:** 22,880/22,880 vectors and 62,517/62,517 expectations, 0 FAIL lines. The census on the new pin moved
  no line. clang-check: 76 files, 0 failing.
- **Old pin against new pin:** no file moves. The new file passes on both, 9/9.
- **Version text:** casim.o's "1.21.0", casim_pin.h and VER's casim=929f272 (app_test 919/919).
- **D68:**
  - flash +1,344 on the stand-in and +1,440 on Rev A;
  - internal RAM, IRAM code and calc_task's frame +0 on both;
  - every other section move is relaxation.
- **The host casim.o text:** +2,505 B.
- **The bench at 32 KB (Rev A):**
  - STEPBENCH median 1.019. derive product +11.5% and derive quotient +9.9%, with the same answers.
  - The host's instructions in casim_step moved +0.03% to +0.12%, so this is the chip, not the work.
  - The floor (the same image, flashed a day apart) is 0.2%.

## After acceptance (abacus #23759)

- **Accepted at c8ec2e9** (abacus docs/evidence/2026-12-14-repin-v1-21-0; replay H213, in abacus's own clone under a
  basecamp claim).
  - **abacus's replay:** make test 22,880/22,880 vectors and 62,517/62,517 expectations, 0 FAIL lines.
  - **With only the pin back at 9515b3a:** 0 of 130 files differ.
  - **abacus's own plant** of X02, X04, X06 and X08, the rows this record's plant didn't take, failed exactly those
    four.
- **The host casim.o:** +2,241 B by abacus's container, +2,505 B by this record's host `cc` (result 6). abacus reports
  different absolute sizes too, so the two are different builds or measures. Not a gate.

  | release | abacus | this record | gap |
  |---|---:|---:|---:|
  | 1.18.0 | +18,262 | +18,414 | 152 |
  | 1.19.0 | +4,879 | +5,031 | 152 |
  | 1.20.0 | +5,218 | +5,546 | 328 |
  | 1.21.0 | +2,241 | +2,505 | 264 |

  Untraced.
- **The bench slowdown** (result 7, derive product +11.5% at 32 KB with the host's work unchanged) stays a
  hypothesis (code placement) on this record.
- Tally moves next (abacus).
