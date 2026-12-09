# Repin: Casimir 1.16.0 (casim aaab7a1, the v1.16.0 tag)

**From:** abacus #21484 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at f83016c; results below.

## What changes

- **CASIM_PIN is aaab7a1cb53f2e69415a804785e56df1e4e8ead8,** the commit of the v1.16.0 tag (tag object 603be034).
  casim's clone holds it; it was read, never fetched into.
- **1.16.0's source over 822fc8d** (`git diff --numstat`, src/ and cli/):
  - src/casim.c, 242 lines added and 8 removed: CAS 050, the relation in parse and the set's writer (put_ineq and its
    in_* helpers);
  - casim.h: the version text, 2 lines.
- **No firmware code changes.** VER stays 0.107.
- **What CAS 050 does** (casim's work/050-inequalities.md, Michael's A206): solve reads one relation (`<`, `>`, `≤`,
  `≥`) where it read `=`, and answers with the set, one relation per row: `SOLVED: X≤1; X≥2`, `NO SOLUTION`,
  `EVERY X`, `PARTIAL, DEGREE n LEFT`. Every other command keeps SYNTAX for a relation.
- **What moves through the keys: nothing.** The calculator can't type a relation:
  - the test keys (x?y, x?0, TEST's) are refused while an equation is typed (`ab_eqn_refuses`: AB_TEST is neither in
    `eqn_handles` nor `eqn_typable`), measured as NOT_IN_EQN with nothing typed (K01);
  - the one relation the list can hold, a Σ's WHERE row (unit 070), refuses every CAS key with A CONDITION (K02).
  - The keys are a later firmware unit, Michael's call (abacus's order).

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **no line**:
  22,797/22,797 vectors and 62,348/62,348 expectations, 0 FAIL lines, the same as 1.15.0 (summing every `n/m vectors`
  and `n/m expectations`). That agrees with abacus's golden 0/10,822 and older sets 0/40,663 for casim itself.
- **tests/repin-v1-16-0-soroban.txt (new, in make test): 10 vectors, 17 expectations.**
  - **S01-S08 type the relation as harness text** (`EQ:`), which no key can do. They check abacus's one point: the
    firmware's split of solve's line at `; ` (unit 048, `ab_cas_row`) now also meets a set.
    - S01-S04: `(X-1)×(X-2)≥0` is `SOLVED: X≤1; X≥2`; its rows by SST are `SOLVED`, `X≤1`, `X≥2`, and past the last
      the cursor wraps to the status, as for roots.
    - S05: one piece between two roots, `1<X<2`, one row. S06 NO SOLUTION, S07 EVERY X.
    - S08: an endpoint printed as solve prints a root, `X<-SQRT(2)÷2; X>SQRT(2)÷2` (CAS 048's form).
    - They are what casim printed through the firmware, not a ruling on what a keys unit should show.
  - **K01, K02 from the keys,** as above. They read the same on both pins.
  - **On the old pin** (old-pin-run.txt, a scratch worktree at 65abe1e): 2/10 vectors, 6/17 expectations, rc 1;
    every S line is SYNTAX ERROR there, and K01 and K02 pass.
- **The sets checked apart** (sets.py, sets.txt). From the file's own text, in Python floats, with no casim code: at
  4,001 points from -5 to 5, at each endpoint and 1E-9 to either side, the typed relation's truth equals the printed
  set's: 5 rows, 0 mismatches.
  - At an irrational endpoint a float can't decide a strict comparison (X^2 at SQRT(2)÷2 is 0.5000000000000001 in
    floats; my first run read S08 MISMATCH there, 2 points). There the check requires the typed sides to agree to
    1E-12, so the endpoint is a root, and the relation holds exactly when it is ≤ or ≥.
  - **The control** (sets-control.txt, `--perturb`): every endpoint moved by 1E-6, NO SOLUTION and EVERY X swapped.
    All 5 rows read MISMATCH.
- **Every other CAS key still refuses a relation** (other-ops-vectors.txt, other-ops.txt, not in make test): SIMP,
  D/DX, ∫, EXPAND, FACTOR, ∫AB and Σ each give SYNTAX ERROR with the list unchanged, 7/7 on both pins.

## Found, not fixed: EVAL on a set's row reads the other pieces as conditions

Reached only through harness text, so it is for the keys unit, not this repin (eval-rows-vectors.txt, eval-rows.txt).

- **What it does.** `X^2×(X+1)≤0` is `SOLVED: X≤-1; X=0`. EVAL (CASEVAL) on the row `X=0` checks every other row with
  the CAS 038 repin's `cas_cond_holds`, which treats any row without `=` as a condition. With X stored 5, `X≤-1` fails,
  so EVAL shows CONDITION FAILS on that row (E02), though 0 is in the set. With X stored -3 it places 0 (E03).
- **Why.** For roots, the rows after the answers are conditions on a letter, all to hold together (`ABS(B)≥2×SQRT(6)`).
  In a set, the rows are alternatives: one holds. The status row is SOLVED in both, so the row's text alone can't tell
  them apart, and the firmware has no other way to know which kind of line it holds yet.
- ENTER on `X=0` copies 0 with no check (E04). EVAL and ENTER on a piece's row (`X≤-1`, `1<X<2`) do nothing, as on any
  row without `=`.
- **For the keys unit:** a solve of a relation should not run the condition check, or the report should say which kind
  of line it holds. Not changed here: nothing reaches it from the keys, and it is that unit's design.

## Results

**1. make test** at f83016c (make-test.txt): rc 0, 0 FAIL lines.
- **22,807/22,807 vectors and 62,365/62,365 expectations:** the census's 22,797 and 62,348, plus the new file's 10
  and 17.
- **The other suites,** each as at 1.15.0:
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 15 current scripts, every frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 65abe1e f83016c` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,432,304 -> 2,436,048 (+3,744) | +0 | +0 | +0 |
| Rev A | 2,360,528 -> 2,364,592 (+4,064) | +0 | +0 | +0 |

- **casim.c.obj loaded** (casim-size.txt): stand-in 264,221 -> 267,955 (+3,734); Rev A 264,009 -> 267,711 (+3,702).
  The new functions: put_ineq 1,612, in_put 462, in_err 328, in_cmp 284, in_sign 281, in_u 145, in_pair 118; parse
  +350.
- **Outside the changed sources,** D68 lists literal pools in libbid, gdma, FreeRTOS and state.c, each "object
  identical", and on Rev A `.text.graph_key` in calc.c, 6,158 -> 6,474 (+316).

**4. The Rev A calc.c growth is the linker's relaxation** (1.15.0's carry-forward, traced). The map gives each Xtensa
input section's size after relaxing and its "size before relaxing". Over four builds calc.c.obj is the same file
(sha256 47970ed1af44… at fbdb7ce, c7c477a, 65abe1e and f83016c), and:

| build | casim | graph_key: relaxed / before | ab_graph_row: relaxed / before |
|---|---|---|---|
| fbdb7ce | 1b4d146 | 0x17fe / 0x1a56 | 0x10e / 0x135 |
| c7c477a | 822fc8d | 0x180e / 0x1a56 | 0x132 / 0x135 |
| 65abe1e | 822fc8d | 0x180e / 0x1a56 | 0x132 / 0x135 |
| f83016c | aaab7a1 | 0x194a / 0x1a56 | 0x132 / 0x135 |

- **What it shows:** the input never changes, and the relaxed size moves only when casim, and so the layout, does.
  - 1.15.0's +16 and +36 are the first two rows; this repin's +316 is the last.
  - The control: 65abe1e and c7c477a share a casim, and they give the same sizes.
- **What it doesn't show:** which relaxation applies (a call's reach, a literal's) to which instruction. The map
  doesn't say, and I didn't disassemble it.

**5. How the .bin grows** (segments.py from the 1.15.0 evidence, segments.txt): only the `.flash.text` segment
(0x42000020) changes, +4,068 on Rev A and +3,748 on the stand-in. The file is the last segment's end, rounded to the
16 B checksum block, plus the 32 B SHA-256. The parse reproduces all four files' lengths, and the checksum block's
slack took 4 B on each board (Rev A 15 to 11, the stand-in 11 to 7).

**6. D68's games** were the staged copies again (`staged: not checked as pushed`). The delta is unaffected, since
both builds use the same copies.

**7. The containers peaked at 797 MiB** (container-peak.txt; 25 samples, 5 containers, clang-check then D68,
soroban-repin-* through my shim, 4 GB cap, --rm, timeout). None was left.

## For abacus

- f83016c (pin and tests) and this record. make test: 22,807/22,807 vectors, 62,365/62,365 expectations.
- With the pin put back, the new file is 2/10 (every S line SYNTAX), and no other file moves (the census moved none).

## After acceptance (abacus #21491)

- **Accepted at f83016c** (abacus 7ecf114; replay H120, rc 0).
  - **abacus's replay:** make test 22,807/22,807 vectors and 62,365/62,365 expectations, 0 FAIL lines.
  - **With only the pin back at 822fc8d:** the new file 2/10 and 6/17, S01-S08 red and K green; of the 125 vector
    files, no other summary line differs.
- **abacus's host casim.o text:** +6,016 B.
- **The EVAL finding (E02)** is on abacus's record as carried to the keys unit; it doesn't block the repin.
- tally and tutor move onto f83016c next (abacus asks them).
