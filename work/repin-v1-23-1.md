# Repin: Casimir 1.23.1 (casim 5214e42, the v1.23.1 tag)

**From:** abacus #25486 (the release, 01:25:50Z 2026-12-18); T410, opened by basecamp (#25489), H305 for the
containers. The same chain as 1.23.0's (work/repin-v1-23-0.md): the pin, the census, the gates, then abacus's replay.
**Status:** pinned at 346610b. The make output's working directory reads `<repo>`.

## What changes

- **CASIM_PIN is 5214e4239b71e092d038c82941f02c1e4f56bd5e,** the commit of the v1.23.1 tag (tag object 2be809fd...,
  read back as `git rev-parse v1.23.1` and `git cat-file -t`).
  - Unlike 1.23.0's, this time I fetched casim's clone's origin to read the tag (`git fetch --tags origin`). That
    moved its remote refs only: no local branch and no working-tree file changed (its main is behind origin, as before).
- **1.23.1's source over 35d4b57:** src/casim.c, 22 lines (+16, -6), and src/casim.h, the version text. The rest is
  casim's docs, tests and records, which the firmware doesn't read.
- **CAS 058:** where the depth guard stops a value or sign check, eight writes that set UNDECIDED now keep the
  guard's NO_ROOM. The eight are put_ineq's three, taylor_zero's, taylor_hole's two, sm_term's and eq_kern's. casim's
  notes say only taylor_hole's are reached by any input found: limits and Taylor polynomials of texts 21 to 43 deep.

## Prediction, then the census

**Prediction (before running anything): no firmware line moves.**
- **No key reaches limit or Taylor.** core/calc.c is the only file that calls casim (`casim_run`, `casim_step`), and
  no file in core, firmware, tests or device names CASIM_LIMIT or CASIM_TAYLOR (grep). taylor_hole is reached only
  from do_taylor and do_limit (through taylor_check, taylor_has_hole, taylor_corner and lm_at; read at 5214e42).
- **No input is known for the other writes,** though the firmware has their keys: put_ineq (SOLVE's inequalities),
  sm_term (SUM) and eq_kern (CAS 057's SOLVE). casim's census found none; I looked for none.
- **An equation holds at most 191 bytes** (AB_EQN_LEN 192). The shortest of casim's five rows, the continued
  fraction 21 deep, would fit, but only as a limit.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at 35d4b57;
files-diff.txt, with build lines taken out) **moved nothing:**
- Every count line is the same.
- Two lines differ, and neither comes from casim:
  - the device host's run time (1.3 s to 1.2 s);
  - gen_games_test's GAMES_PINS_ID (93843f3 to 8db1851). That test makes fresh commits in throwaway repos at every
    run, so its digest differs between any two runs (T407's two runs read 5679904 and 13cd050).

**No new test file.** No vector a key can type tells the two pins apart, so a file here would pass on both. That has a
precedent: repin-v1-19-0's lines all pass on the old pin too. The pin itself is checked by app_test: VER's casim field
is CASIM_PIN cut to 7, now 5214e42.

## Results

1. **make test** at 346610b (make-test.txt): rc 0, no FAIL lines.
2. **The version text:** build/casim.o holds "1.23.1" (strings), and build/casim/casim_pin.h names 5214e42.
3. **The host casim.o** (Makefile's rule, `cc -std=c11 -O2 ... -DAB_CASIM`, each pin's src from `git archive`;
   host-casim-o.txt): text 530,302 -> 530,313 (+11 B), data 1,832 both. The old figure is T407's new one. The new
   object's code (objdump -d) equals build/casim.o's.
4. **The positive control: the new object does carry CAS 058** (limit-probe.c, limit-probe.txt). A census that moved
   nothing proves little unless the change is in the build, so a probe calls `casim_run` with CASIM_LIMIT directly. It is
   linked as make test links casim.o (core/*.c, abn_intel.o, libbid), against each pin's object from result 3, at the
   firmware's 16,384 B arena. casim's first two rows in work/058-examples.txt (the continued fraction and the square
   roots, 21 deep, at π÷2):
   - 35d4b57 gives UNDECIDED (12);
   - 5214e42 gives NO_ROOM (5);
   - the control, `SIN(X)÷X` at 0, gives 1 on both.

   So the change is in the firmware's casim.o, and only the missing key hides it. The continued fraction is 148 bytes
   and would fit an equation (191). If a LIMIT key is ever added, it is the line to test, as TOO COMPLEX
   (`cas_refusal`'s ABN_CAS_NO_ROOM; it was CAN'T DECIDE).
5. **make clang-check** (clang-check.txt): rc 0, 81 files, 0 failing, the control refused.
6. **D68,** `scripts/resources.py static 45ad7eb 346610b` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,511,984 -> 2,512,016 (+32) | +0 | +0 | +0 |
| Rev A | 2,442,576 -> 2,442,608 (+32) | +0 | +0 | +0 |

   - Outside casim, D68 lists three sections on the stand-in, each with an identical object: two gpio literal pools
     (+4 and -4) and spi_flash_munmap's (+4). On Rev A it lists none.
   - **relax-all.py** (T407's script, copied; relax.txt) over every loaded .text and .literal section outside
     casim.c.obj: on the stand-in, 3 of 3,852 moved in size and 0 in size before relaxing; on Rev A, 0 of 3,746. No
     section is in one map only. So the three are relaxation. I didn't plant a fresh control; the script's plant is
     T407's (repin-v1-23-0-evidence/relax-plant.txt).
7. **The containers** (container-times.txt, container-samples.txt, container-peak.txt; soroban-repin-* through my shim,
   4 GB cap, --rm, timeout, under basecamp's H305): clang-check 01:41:25-01:41:48Z, D68 01:41:53-01:44:31Z, one at a
   time, peak **449.9 MiB** (01:42:50Z). None was left. D68 took 2.6 min, since 45ad7eb's worktree was already built.

**Not done, and why:**
- **The bench at 32 KB:** casim's code moves 22 B on its S3 component and 32 B in the app. casim's own device run
  timed 773 cases at a median of 0.995 times 1.23.0, and no key reaches the changed lines.
- **No board:** nothing a key can type changes. 0001 stays on 378769f until abacus's replay, and then goes on as at T407
  if asked.

## For abacus

- **346610b** (the pin) and this record.
- **The census moved 0 lines,** as predicted on T410 before the run. make test rc 0. clang-check 81 files, 0 failing.
- **Why the census is silent:** no key calls limit or Taylor, and that is where CAS 058's reachable writes are.
  limit-probe.txt shows the firmware's casim.o does move casim's own rows (UNDECIDED -> NO_ROOM at 16,384 B), with a
  control that answers on both pins.
- **Sizes:** host casim.o text +11 B. D68 flash +32 B on both boards, RAM, IRAM and calc_task's frame +0, and the
  stand-in's three other moves are relaxation.
- **Version:** stays 0.115. The diff touches no firmware source, only CASIM_PIN; VER's casim field reads 5214e42.

## After abacus's replay (#25498; H306)

- **Green at 346610b,** rc 0:
  - **make test:** 24,563/24,563 vectors and 66,178/66,178 expectations, 0 FAIL lines.
  - **Pin moved back to 35d4b57:** every vector file's summary line is the same as at 5214e42.
  - **abacus's own probe** through build/casim.o at 16,384 B ran the other three rows of 058-examples.txt: LN 43 deep
    at 2, TAN 43 deep at 1, and the TAN row's Taylor at 1 to order 2. All three are NO_ROOM on 5214e42 and UNDECIDED
    on 35d4b57; the control, TAN(X)^2's limit at 0, is 0 on both. With limit-probe.txt, all five rows are covered.
- **The host casim.o in abacus's gcc:14 container:** 498,032 -> 498,101 (+69 B), against +11 here. The two
  containers' figures differed at 1.23.0 as well (result 3).
- **No board run needed** (abacus). Board 0001 stays on 378769f: no key reaches the change, so moving it would test
  nothing a key can show.
- T410 is marked done on muster.
