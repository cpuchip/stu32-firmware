# Repin: Casimir 1.15.0 (casim 822fc8d, the v1.15.0 tag)

**From:** abacus #19896 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at c7c477a; results below.

## What changes

- **CASIM_PIN is 822fc8d67eeb2f67cde4c24df892e53458e6fd21,** the commit of the v1.15.0 tag (tag object a7f58ff).
  casim's clone holds it; it was read, never fetched into.
- **1.15.0's source over 1b4d146** (`git diff --numstat`, src/ only):
  - src/casim.c, 95 lines added and 2 removed:
    - CAS 048, pow_radical with rad_take and rad_small;
    - CAS 049, one condition in td_defint_gate.
  - casim.h: the version text, 2 lines.
- **No firmware code changes.** VER stays 0.107.
- **What moves through the keys:**
  - **CAS 048** (casim's work/048-radicals-in-simplify.md, Michael's A128) prints a number's root in the rationalized
    form:
    - n-th powers come out of the radicand, and the exponent's whole part comes out;
    - a denominator goes under the root while q^(n-1) is at most 10^6;
    - past the bounds the root stays as typed: n above 12, that bound, a factor d^n with d ≥ 1,000, or 2^62;
    - a negative or zero base keeps its rules.
    So `SQRT(8)` is `2×SQRT(2)` and `1÷SQRT(2)` is `SQRT(2)÷2`. Every command that prints a number's root moves:
    SIMP, ∫, ∫AB, SOLVE, Σ and D/DX.
  - **CAS 049** (work/049-gate-no-room.md): ∫AB's held-condition gate keeps its own NO_ROOM, where 1.14.0 overwrote it
    with BAD_ARG.
    - casim found it at 2,048 B. At the calculator's 16,384 B it is reached too (G01 and G02 below).
    - There it is BOUND NOT REAL becoming TOO COMPLEX.
- **K01's BOUND NOT REAL text is untouched** (Michael's call, in abacus's order).

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **one line**:
  - **056's D59,** the degree-14 polynomial from SQRT(2) to SQRT(3).
    - **What it was:** 056's line for casim's decimal form (CAS 019 rule 5). The fractions passed the 192 B line, so
      casim answered by →DEC's rule, with `2^1.5` and `86.2` in it.
    - **What it is now:** each half power's root comes out (2^(5÷2) is 4×SQRT(2)), the terms gather into three
      coefficients, and the exact answer fits: `-3255172×SQRT(2)÷3465+1054233×SQRT(3)÷385+120883÷40`.
    - **Checked exactly** (d59-exact.py, d59-exact.txt). The polynomial was integrated in Python's fractions, in
      Q(SQRT(2), SQRT(3)).
      - The new answer equals it exactly, and so does 1.14.0's decimal form, read exactly.
      - A control with one numerator off by 1 reads DIFFERENT.
    - **Amended in place,** as the 1.14.0 repin amended 1.13.0's K05: the note keeps its old reason and gives the old
      expectation, and the line expects the exact answer.
  - **The census totals:** 22,749/22,750 vectors, 62,285/62,286 expectations, with 1 FAIL line (D59's) and 1 ignored
    error (that file's).
- **The decimal form keeps a line: D01 (new).** D59 was the only firmware line through which casim's decimal form
  reached the keys.
  - **The search** (casim's CLI at the calculator's 16,384 B and 192 B line, in scratch, not kept) found none in:
    - D59's integrand over 19 other bound pairs, each exact or TOO LONG at 1.15.0;
    - 4 longer integrands over 7 pairs each;
    - 5 polynomials over 7 pairs each with π, decimal or root bounds.
  - **The line found:** `0.5×` the same integrand, from SQRT(2) to π. It is DECIMAL_FORM on 822fc8d (its `-635.2` is
    the decimal) and RESULT TOO LONG on 1b4d146.
- **tests/repin-v1-15-0-soroban.txt (new, in make test): 47 vectors, 62 expectations.**
  - **R01-R19, SIMP of a number's root.** R01-R18 are casim's table (work/048-examples.txt, parts 1, 2 and 4), read the
    same through the keys:
    - squares, cubes and fourth powers out;
    - the denominator rationalized;
    - a typed decimal keeps its mark (`0.5×SQRT(2)`);
    - the exponent's whole part out (`2^(3÷2)`, `8^1.5`, `14^(8÷3)`), and a negative exponent;
    - like roots adding (`SQRT(18)+SQRT(8)` is `5×SQRT(2)`);
    - the bound's edge (`SQRT(3÷1000000)` is `SQRT(3)÷1000`), n = 12, and a negative fourth root.
    R19, a letter's root beside a number's, is this file's own.
  - **C01-C08, the other commands.**
    - casim's table gives:
      - ∫ of `1÷(X^2+X+1)`;
      - ∫AB of `SIN(X)^3` to π÷6, which was 1.14.0's own Not yet;
      - ∫AB of `COS(X)^3` in DEG, two roots' terms now one;
      - SOLVE with a root in its condition (`ABS(B)≥2×SQRT(6)`);
      - SOLVE of `X^3=1÷2`.
    - This file's own: the same SOLVE under CPLX, D/DX of `X÷SQRT(2)`, and Σ's WHERE row (`ABS(X)>SQRT(2)÷2`).
  - **D01,** the decimal form, above.
  - **G01-G02, CAS 049 at 16,384 B.** `(X^27+X^26+…+X+1)÷K` (130 B typed) and the same to X^30 (145 B), each from π÷2
    to -π÷2.
    - **What happens:** the gate checks K's condition against a 28- or 31-term answer and runs out of the arena.
      1.15.0 says TOO COMPLEX (`%ERR=CAS_NO_ROOM`), where 1.14.0 said BOUND NOT REAL with real bounds.
    - **How they were found** (gate-scan.py, gate-scan.txt): casim's CLI, built at each pin, at 16,384 B and the
      calculator's 192 B line. Over every such polynomial that fits the 191-byte equation:
      - degrees 27-30 are BAD_ARG on 1.14.0 and NO_ROOM on 1.15.0;
      - degrees 18-26 are TOO LONG on both;
      - degrees 31 and up are NO_ROOM on both.
    - **casim's fixed-size polynomials don't reach the move at this arena:**
      - the window where 1.14.0's gate turned NO_ROOM into BAD_ARG is about 1 KB wide;
      - it climbs about 1 KB for every two degrees: 2,048 B at degree 2, 15,360-16,384 B at degree 27;
      - only these lengths put it at 16,384 B.
    - **With more room the answer is past the 192 B line** (RESULT TOO LONG from 17,408 B at degree 27). So 1.15.0's
      TOO COMPLEX is the true reason at 16,384 B, and 1.14.0's BOUND NOT REAL was the wrong one.
  - **K01-K17, controls, the same on both pins:**
    - from casim's table:
      - a root with no power to take out (`12^(2÷3)`);
      - past the bound (`SQRT(3÷1000001)`) and past n = 12;
      - a negative radicand, an odd root of a negative, and `0^(-1÷2)` UNDEFINED;
      - an 11th root past the bound, apart;
      - SOLVE's `X^2=8`, which took squares out before CAS 048;
    - an already rationalized form, a root squared, and Σ's value (C08's line);
    - CAS 049's own line (casim's gate049 at 2,048 B), which answers at 16,384 B;
    - degree 31, out of room before the gate, so TOO COMPLEX on both pins;
    - `SIN(X)÷K`, the gate's own refusal rather than a lack of room, still BOUND NOT REAL;
    - G01's integrand with no letter, which answers, and from -1 to 1, where K's condition checks;
    - degree 26, RESULT TOO LONG on both.
  - **Each value checked apart** (values.py, values.txt). The script works in Python floats from the file's own text,
    with no casim code: 38 rows, 0 mismatches.
    - **SIMP:** the typed and printed texts are equal to 1E-12 relative, R19 at three X. The worst is 2.2E-16.
    - **∫:** the central difference of the printed antiderivative against the typed integrand, at 41 points. The worst
      is 4.6E-11, within 1E-7.
    - **∫AB:** Simpson with 200,000 panels, within 1E-10 relative. That covers C02, C03 (in degrees), D01, K12, K15 and
      K16, with K read at 1.37.
    - **SOLVE:** the roots are substituted into the equation (the worst residual is 4.4E-16), the condition's threshold
      is read against SQRT(24), and each CPLX root cubed is 1÷2.
    - **D/DX** by a central difference.
    - **Σ:** the WHERE row's threshold against the ratio 1÷(2×X^2), and the value against 2,000 terms at three X.
    - **The check can fail** (values-control.txt): with every printed value perturbed by 1+1E-8, every derivative by
      1+1E-5 and every threshold by 1+1E-6, all 38 rows read MISMATCH, listed by name, none escaping.
  - **Every line was read on both pins before the file was written** (a probe in scratch, through the keys).
  - **On the old pin's build** (a scratch worktree at fbdb7ce, pin 1b4d146):
    - old-pin-run.txt: R01-R19, C01-C08, D01, G01 and G02 fail, 30 of 47, while K01-K17 pass. That is 17/47, 29/62
      expectations, rc 1.
    - old-pin-forms.txt: the same file with each R, C, D and G expectation replaced by the 1.14.0 form its note names
      (oldforms.py) reads 47/47 there.
      - So every note's "1.14.0:" is what 1.14.0 printed. G is BOUND NOT REAL there, and D01 RESULT TOO LONG.
      - The same variant on the new pin fails exactly those 30 (old-forms-on-new-pin.txt, 17/47).
    - old-pin-056.txt: 056 with the amended D59 reads 42/43 on the old pin, D59 alone red.

## Results

**1. make test** at c7c477a (make-test.txt): rc 0, 0 FAIL lines.
- **22,797/22,797 vectors and 62,348/62,348 expectations,** summing every `n/m vectors` and `n/m expectations`.
  - That's 39253a7's 22,750 and 62,286, plus the new file's 47 and 62.
  - D59's line has the same number of expectations as before.
- **The other suites,** each as at 1.14.0:
  - screen_test 9,948/9,948 checks and 73/73 frames;
  - app_test 919/919 and tbook_test 39/39;
  - the replay's 15 current scripts, every frame matching;
  - eqn_say_test's round trip over 959 equations, every one the same;
  - check-version 0.107.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static fbdb7ce c7c477a` (d68.txt):

| | stand-in | Rev A |
|---|---|---|
| flash (the app's .bin) | 2,429,568 -> 2,432,304 (+2,736) | 2,357,712 -> 2,360,528 (+2,816) |
| DIRAM, IRAM code, calc_task's frame | +0 | +0 |
| libmain.a | +2,714 | +2,790 |
| other libraries | libheap.a +8, libbid.a -8 | libbid.a +4 |
| loaded sections moved outside the changed sources | 9, each "object identical" | 8, each "object identical" |

- **casim.c.obj's loaded sections** (work/repin-v190-evidence/casim-size.py; casim-size.txt):

  | | fbdb7ce | c7c477a | change |
  |---|---|---|---|
  | Rev A | 261,271 | 264,009 | +2,738 |
  | Stand-in | 261,507 | 264,221 | +2,714 |

  - **The new code is CAS 048's:** pow_radical 2,160 B, rad_take 319 and rad_small 212. td_defint_gate is +4 (CAS 049).
    The rest are moves of a few bytes across casim's own functions and literal pools.
  - **libmain reconciles exactly:**
    - Rev A is casim +2,738 and calc.c.obj +52;
    - the stand-in is casim's +2,714 alone.
  - **Both are under decision 105's 331,776 B line,** Rev A by 67,767 B.
    - That line is judged on casim's own S3 measure: 302,786 B by its notes (+2,965 on 3887c62), 28,990 B under, no
      frame moved.
    - The firmware's figure doesn't replace it.
- **The outside list,** every row "object identical", the section and its relocations the same in both builds' objects:
  - the stand-in: seven literal pools in libbid.a, ±4 to ±36 B, and two in libheap.a's tlsf.c.obj, +4 each;
  - Rev A: six of libbid.a's pools, and two calc.c.obj functions, ab_graph_row +36 and graph_key +16.
  - The objects didn't change, so these are the link's layout, not code. That is the same kind of thing the 1.13.0
    repin recorded for libbid's pools and eqn_step.
  - Which link step resized calc.c's two text sections isn't traced here. That is not verified.
- **How the .bin grows** (segments.py, segments.txt; flash-sections.txt):
  - **The image's segments** are .flash.rodata, then a DRAM piece, then .flash.text, then the rest of DRAM, IRAM and
    RTC.
  - **The file ends** at the last segment's end, rounded up to a 16 B block that ends with the checksum, plus the 32 B
    SHA-256.
  - The parse reproduces every bin's length exactly: these four, and the 1.14.0 repin's four.
  - `.flash.text` grew 2,808 B on Rev A and 2,728 on the stand-in; .flash.rodata is the same size at the same address.
  - So the last segment's end moved by the same amounts, and the checksum block by +2,816 and +2,736 (slack before
    the checksum 7 to 15, and 3 to 11).
- **This corrects the 1.14.0 record** (work/repin-v1-14-0.md, "Why the .bin is +0", struck in place in this commit):
  - Its +8 and +12 went into the checksum block's slack, 15 to 7 and 15 to 3 B.
  - They didn't go into padding before .flash.rodata's 64 KB page: .flash.rodata comes first in the file, and
    .flash.text's growth moves everything after it.
  - The 39253a7 commit message and my 2026-12-01 journal say the same wrong thing. The journal is corrected; the commit
    message stays as history.
- **The apps fit their partitions with room:** Rev A 2,360,528 of 7,340,032 B, the stand-in 2,432,304 of 5,242,880.
- **The games in D68's builds were the staged copies** ("staged: not checked as pushed"): no clone was on the path the
  container saw.
  - Each copy's .pin matched the games list, the same on both sides, so the change isn't theirs.
  - The 1.14.0 run found the clones.
- **The containers peaked at 1.098 GiB** (32 samples, 5 containers, clang-check then D68, soroban-repin-* through my
  shim, 4 GiB cap, --rm; container-peak.txt). None was left.

**4. The boards:** not run.
- No frame moved.
- The answers that move are casim's, through the same core the device runs.
- **casim's own S3 bench for CAS 048, by its notes** (16,384 B, before a redundant check was dropped, 83 B more text,
  the same answers):
  - DEVICE PASS, 1,521 cases, every one the host's answer;
  - the worst stack budget is unchanged (11,744 of 12,288);
  - arena moved in 4 cases, the most 8,136 to 8,280 B;
  - the median time ratio is 0.999.
- The calc task's stack is 32 KiB on both boards.

**Claims:** none needed (the small-container rule, recorded in my lane).

## For abacus

- **The census:** one line moved, 056's D59, which is now an exact answer equal to the old decimal form. It is amended in
  place, and D01 keeps the decimal form's path through the keys.
- **The moves through the keys** (all in the new file):
  - R, C and D take CAS 048's forms;
  - G01 and G02 take CAS 049's TOO COMPLEX, at the calculator's own arena.
- **BOUND NOT REAL:**
  - its text is untouched;
  - K14 (`SIN(X)÷K`) shows a gate refusal that isn't about room, still BOUND NOT REAL on both pins;
  - the earlier files' BOUND NOT REAL lines read as pinned (make test green).
- **A correction to the 1.14.0 record you accepted:** the mechanism for the .bin's +0 was wrong. The measurement (+0)
  stands; the explanation is now the checksum block's slack. It's struck in place there.
- **To replay:** make test at this record's head. Then put the pin back at 1b4d146:
  - the new file goes to 17/47, with R, C, D and G red and K01-K17 green;
  - 056 goes to 42/43, with its amended D59 red, back to the decimal form (measured: old-pin-056.txt, 79/80
    expectations, rc 1);
  - everything else stays green, since the census moved nothing else.

## After acceptance (abacus #19904)

- **Accepted at dac4d78** (abacus 8388e6c; replay H78, 17:45:54 to 17:50:46Z, rc 0, peak 511.1 MiB).
  - **abacus's replay:** make test 22,797/22,797 vectors and 62,348/62,348 expectations, 0 FAIL lines.
  - **With only the pin back at 1b4d146:**
    - the new file 17/47 and 29/62, with R, C, D and G red and K green;
    - 056 42/43, D59 alone red;
    - no other of the 124 vector files moves.
- **D59 checked outside the firmware by abacus with sympy:** the new form and the old decimal form each equal the
  integral exactly.
- **abacus's host casim.o text:** +2,416 B (413,088 -> 415,504, gcc 14.4).
- **The 1.14.0 .bin correction** is read by abacus, not checked.
