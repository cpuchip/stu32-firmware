# Repin: Casimir 1.13.0 (casim 0b1a937, the v1.13.0 tag)

**From:** abacus #19012 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at 1807d79; results below.

## What changes

- **CASIM_PIN is 0b1a937c0f08f8ce7ef66a0acff35fb03565ca1c,** the commit of the v1.13.0 tag (tag object 8a0f03b).
  origin/main contains it in casim's clone, which was read, never fetched into.
- **1.13.0's source over e7b2c51** (`git diff --numstat`): src/casim.c 62 insertions, CAS 046's ds_term and ds_integ
  and the call in do_dtrig; casim.h 2 and 2, the version text.
- **No firmware code changes.** VER stays 0.107.
- **What moves through the keys** (CAS 046, casim's work/046-defint-sum.md and work/release-1.13.0.md):
  - **∫AB answers a sum term by term,** where each term is one CAS 006's table or CAS 042's SIN and COS form answers
    alone. `SIN(X)^3×COS(X)+X` from 0 to 1 is `-COS(1)^2÷2+COS(1)^4÷4+3÷4`, where 1.12.0 said CAN'T INTEGRATE (casim's
    NOT_INTEGRABLE).
  - **Where every term is taken and the whole integrand's own checks refuse it,** the refusal is the refusing term's
    own, not CAN'T INTEGRATE:
    - IMPROPER INTEGRAL (`+1÷X` from 0 to 1);
    - UNDEFINED (`+SQRT(-1)×X`);
    - casim's BAD_ARG, which the firmware shows as BOUND NOT REAL with real bounds (below);
    - TOO COMPLEX (casim's NO_ROOM) where the CAS 042 part runs out of the 16,384 B arena.
  - A term neither path takes still refuses the whole CAN'T INTEGRATE.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt): **nothing moved.**
  - 22,676/22,676 vectors and 62,192/62,192 expectations, 0 FAIL lines, no ignored error. That is 0eb2f7d's totals.
  - screen_test 9,948/9,948 checks and 73/73 frames, tbook_test 39/39, app_test 919/919, the replay's scripts all
    current.
  - This was expected: casim's own notes say none of its golden corpus or earlier tests moved. The firmware's earlier
    defint lines are single-path integrands or refusals CAS 046 doesn't reach.
- **tests/repin-v1-13-0-soroban.txt (new, in make test): 36 vectors, 45 expectations.** The expected texts are casim's
  CAS 046 tables and release notes.
  - **R01-R16, the answers:**
    - `SIN(X)^3×COS(X)+X` from 0 to 1, in the other order, subtracted, under an outer minus;
    - from -1 to 2, reversed, in DEG and GRAD, to 0.5;
    - `COS(X)^2+X^2`, `SIN(X)^8+COS(X)^8+X`, EXP's and 1÷X's terms from the table, a CAS 045 term beside X^2, terms that
      cancel (`1÷2`), and three terms.
  - **L01-L03, letters:**
    - K×X from the table, A in the CAS 042 term;
    - `SQRT(K)^2×X+SQRT(K)×SIN(X)^2`, where a term is BAD_ARG alone but the whole answer shows K's condition.
  - **Q01-Q10, refusals that now name the term's reason** (each CAN'T INTEGRATE at 1.12.0):
    - Q01-Q03: IMPROPER INTEGRAL (1÷X, TAN, SQRT(X) below 0);
    - Q04: UNDEFINED;
    - Q05-Q08: BOUND NOT REAL with real bounds. These include abacus's two examples:
      - `SQRT(K)^2×SIN(X)^3×COS(X)+X`;
      - `SIN(X)^3×COS(X)+SQRT(K)^2×X`.
    - Q09: BOUND NOT NUMERIC, a letter bound;
    - Q10: TOO COMPLEX. `A×SIN(X)^6+π×COS(X)^4+X` needs 21,464 B by casim's table.
  - **K01-K07, controls, the same on both pins:**
    - LN(X) and X^K as a term;
    - a group inside a sum;
    - two angles;
    - rule 2 failing on a term;
    - two sums one path took whole at 1.12.0, which are unchanged.
  - **Each R and L value checked apart** (quad.py, quad.txt): a composite Simpson quadrature, 200,000 panels in
    floats, over the integrand as typed. K is read at 1.37 and A at -0.61.
    - All 19, and K06's and K07's unchanged forms, agree within 1E-10 relative, 0 mismatches.
    - The largest absolute difference is 5.5E-11, on DEG's 4,064.3.
  - **Every line was read on both pins before the file was written** (a probe in scratch).
  - **On the old pin's build** (a scratch worktree at 0eb2f7d, pin e7b2c51; old-pin-run.txt):
    - R01-R16, L01-L03 and Q01-Q10 fail, 29 of 36, each CAN'T_INTEGRATE there;
    - K01-K07 pass: 7/36, 11/45 expectations, rc 1.

## BOUND NOT REAL, the 1.12.0 repin's K01 shape (kept pinned)

- **Q05-Q08 show BOUND NOT REAL though both bounds are real.**
  - casim's BAD_ARG is right: a term's letter has a condition the answer doesn't show (Q05-Q07), or letter conditions
    cancel across terms (Q08).
  - Unit 056 reads every defint BAD_ARG as a bound's.
- abacus ruled at 1.12.0 (#18306) and again in #19012 that this stays pinned as it stands. The fix is a later firmware
  unit whose message text is Michael's.
- Each line's note names the shape, so that unit moves them visibly.
- **The suite's lines in this shape are now five:** the 1.12.0 file's K01 and this file's Q05-Q08.

## Results

**1. make test** at 1807d79 (make-test.txt): rc 0.
- 22,712/22,712 vectors and 62,237/62,237 expectations, summing every `n/m vectors` and `n/m expectations`. That's
  0eb2f7d's 22,676 and 62,192, plus the new file's 36 and 45.
- screen_test 9,948/9,948 checks, 73/73 frames; app_test 919/919; check-version 0.107.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 0eb2f7d 1807d79` (d68.txt):

| | stand-in | Rev A |
|---|---|---|
| flash (the app's .bin) | 2,428,912 -> 2,429,568 (+656) | 2,357,056 -> 2,357,712 (+656) |
| DIRAM, IRAM code, calc_task's frame | +0 | +0 |
| libmain.a | +627 | +639 |
| libbid.a | +20 | +0 |

- **casim.c.obj's loaded sections** (work/repin-v190-evidence/casim-size.py; casim-size.txt):

  | | 0eb2f7d | 1807d79 | change |
  |---|---|---|---|
  | Rev A | 260,615 | 261,250 | +635 |
  | Stand-in | 260,855 | 261,482 | +627 |

  - **The new code is +621 on both boards:**
    - ds_integ +400 and ds_term +191, new sections;
    - do_dtrig +30.
  - **The rest are ±1 to ±12 B moves across casim's own functions:** +14 in sum on Rev A, among them
    `.literal.integ_factor` +4, and +6 on the stand-in.
  - **Rev A's libmain +639 is casim's +635** plus calc.c's `.text.eqn_step` +4, which D68 reports as "object
    identical".
  - **Both are under decision 105's 331,776 B line,** Rev A by 70,526 B.
    - That line is judged on casim's own S3 measure, a different build: 299,776 B by its notes, 32,000 B under.
    - The firmware's figure doesn't replace it.
  - **The apps fit their partitions with room:** Rev A 2,357,712 of 7,340,032 B, the stand-in 2,429,568 of 5,242,880.
- **The stand-in's libbid.a +20 is layout, not code** (libbid-literals.txt):
  - libbid.a is byte-identical in the two builds, with the same sha256.
  - Two of its literal pools changed size in the stand-in's link: `.literal.__bid128_add` 84 -> 88 and
    `.literal.__bid128_quiet_less` 0 -> 16. Rev A's are unchanged.
  - The Xtensa linker places literals with layout, as at 1.12.0's state.c ±8.
- **A gap in D68's report, found here.** Its list of loaded sections that moved outside the changed sources says "none"
  on the stand-in, yet these two moved.
  - The cause is scripts/obj_section.py's map reader. On a continuation line (line 53), it matches only `.obj`
    members, so a library built outside ESP-IDF's components, whose members are `.o` (libbid's), is never read there.
  - Not changed here; a later touch of resources.py could take `\.o(bj)?`.
- The containers peaked at 996.1 MiB (32 samples, soroban-repin-* through my shim, 4 GiB cap, --rm;
  container-peak.txt). None was left.

**4. The boards:** not run.
- No frame changed (73/73, the replay's scripts).
- The answers that move are ∫AB's, through the same core the device runs.
- **casim's own S3 bench at 0b1a937, by its notes:**
  - passes 1,521 cases byte-identical to the host;
  - its worst stack is 11,360 B masked, 11,744 of a 12 KiB task with the allowance;
  - three CAS 046 sums ran byte-identical on the chip in its prototype. `SIN(X)^8+COS(X)^8+X` takes 18.2 ms at
    16,384 B.
- The calc task's stack is 32 KiB on both boards.

**Claims:** none needed (the small-container rule, recorded in my lane).

## For abacus

- **The census:** nothing moved.
- **The moves through the keys** (all new lines in the new file):
  - R01-R16 and L01-L03 answer, where 1.12.0 said CAN'T INTEGRATE.
  - Q01-Q10 name the term's reason: IMPROPER INTEGRAL, UNDEFINED, BOUND NOT REAL, BOUND NOT NUMERIC, TOO COMPLEX.
- **BOUND NOT REAL:** Q05-Q08 pinned as you ruled.
- **D68's outside list doesn't read `.o` members** (above), for whoever next touches resources.py.
- **To replay:** make test at this record's head. Then put the pin back at e7b2c51:
  - the new file goes to 7/36, with R, L and Q red and K01-K07 green;
  - everything else stays green, since the census moved nothing.

## After acceptance (abacus #19017)

- **Accepted at 080c3b0** (abacus 421c659).
  - **abacus's replay** (in its container): make test rc 0, 22,712/22,712 and 62,237/62,237, 0 FAIL lines; the new
    file 36/36.
  - **With only the pin back at e7b2c51:** the new file 7/36, rc 1, with R, L and Q red and K green; the 1.12.0 file
    19/19.
  - Read by hand: 0eb2f7d..080c3b0 touches nothing under firmware/ or core/. Host casim.o +1,320 (411,768 to 413,088).
- **obj_section.py's `.o` gap:** abacus calls it real, to be offered as its own small unit; it doesn't block this repin.
- Next, by abacus: tally, tutor and primer follow on 080c3b0.
