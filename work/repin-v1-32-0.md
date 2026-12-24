# Repin: Casimir 1.32.0 (casim 67a2b85, the v1.32.0 tag)

**From:** abacus #29635 (the release); basecamp's H506 for the host runs and containers. The same chain as 1.31.0's
(work/repin-v1-31-0.md), on top of unit 115 (work/115-eval-integer-row.md). **Status:** pinned at ac25b33, gates green; abacus's
replay green (#29704), accepted. **The S3 image of ac25b33 passed on board 0001** (26 of 26 key lines, its state unchanged). It
stays on that board only (abacus #29715).

## What changes

- **CASIM_PIN is 67a2b85335365bf52c23ca3e215bb1c4f5c5aecf,** the commit of the v1.32.0 tag (tag object d4be56a2...). I ran
  `git fetch --tags origin` in casim's clone for it, which moved its remote refs only.
- **1.32.0's source over ce054e3** is CAS 069 in src/casim.c and the version text in src/casim.h. Solve only.
- **Answers that were lost,** with CPLX off or on, in every Casimir from 1.23.0 to 1.31.0: where a divisor holds a root or ABS plus
  something, the X at which the root or ABS equals that something. X÷(ABS(X)+1)=1÷2 was NO SOLUTION, and is SOLVED: X=1.
- **False X's that were printed,** with CPLX on, beside an ABS in a divisor or where a typed divisor is 0:
  4÷(2÷(ABS(X-1)+1)+2)=1 was SOLVED: X=0; X=1; X=2, and is SOLVED: X=1.
- **Weaker lines** (casim's notes). With CPLX on, some lines that were solved are PARTIAL (D04), and a few run out of room. Where a radicand is
  0 in a way casim can't see, the line is CAN'T DECIDE: most such lines were wrong before (D01, D03), and some were right (D02).
- **No firmware code changes.** The keys on a report are the same; a found answer is one more row (S01-S04).

## Prediction, then the census

**The prediction** (PREDICT.txt, written before any build or test at the new pin): no existing vector line moves. 228 of our solve lines
with a root, ABS, LN, LOG or fractional power are rows of casim's example files as well, and only one such row changed its text, at
8,800 B and not at the calculator's 16,384. I read the other 31.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at ce054e3; files-diff.txt): **no line
moved.** Both runs rc 0. The differences are the known noise: the pin, paths, times and GAMES_PINS_ID.

**So no test of ours would have caught this fault.** None of our lines had a divisor of that shape with an answer where the
conjugate is 0. The new file has them now.

## The new file: tests/repin-v1-32-0-soroban.txt (in make test)

**58 vectors, 65 expectations.** The texts are casim's (work/069-examples.txt, cited by line; its release notes; abacus #29635).
- **A01-A21, lost answers found.** **B01-B04, false X's gone.** **C01-C08, a typed divisor that is 0 beside the same line where it
  isn't.** **D01-D04, CAN'T DECIDE and weaker.** **E01-E02, lines that ran out of room.**
- **S01-S05,** the found answer under the report's keys. **K01-K14,** right on both pins.

**Checked apart from casim** (check.py, check.txt): each line is evaluated as it is typed, each divisor by itself. Every printed X solves
its line, and a search finds no other: on the reals from -60 to 60 without CPLX, and in the complex plane with real and imaginary
parts up to 12 with it. 53 of 53 lines hold. For the CAN'T DECIDE lines the search names the X's that casim doesn't: 1 and
LN(3)÷LN(2) for D01 and D02, and 0 for D03. **The control:** the same check on 1.31.0's texts (check-control.txt) calls 27 of 28
wrong. The other is D04, which was right.

CPLX lines with a whole circle of answers (|u| = a number that isn't 0) are left out: casim lists only their real ones and doesn't
say so (its 1.31.0 notes, "Real answers only").

**Checks:**
- **On the new pin:** 58/58 (new-run.txt).
- **On the old pin** (old-pin-run.txt, ce054e3's build): **21/58.** I had predicted 18: the lines that are now C03, K13 and K14 were
  right there already. I had taken each for a lost answer, by its shape alone. Of the 34 old texts I predicted
  (oldpin-pred-first.txt), the other 31 are exact (old-texts.txt, old-texts-run.txt).
- **The plant** (plant.txt, plant-run.txt): the 21 lines, each with a wrong expected text. All 21 FAIL.

## The gates (basecamp H506)

1. **make test** at ac25b33 (make-test.txt): rc 0, 0 FAIL lines, 25,042/25,042 vectors and 66,800/66,800 expectations. That is unit 115's
   24,984 and 66,735 plus the new file's 58 and 65, the only file added. The new file 58/58; unit 115's 27/27 and 69/69, in the
   plain build and the sanitizers'.
2. **The version text:** build/casim.o holds "1.32.0".
3. **The host casim.o** (host-casim-o.txt): text 562,213 -> 564,953 (**+2,740 B**), data 1,832 both.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 8163110 ac25b33` (d68.txt): **flash +1,744 B on the stand-in and +1,776 B on Rev A** (casim's
   notes: its S3 code is 2,001 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no internal-RAM symbol changed.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-ac25b33.bin is 2,529,872 B
   (4cbb0b7's 2,528,096 B plus 1,776).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning; the image is 2,598,720 B and holds ac25b33
   and 67a2b85.
8. **Times and peaks** (container-times.txt, container-peak.txt): host peak 480.2 MiB; container peak 1,142.8 MiB, in
   resources.py's build. check.py ran on the host beside the census and wasn't sampled.

## Board 0001 (H512, 2026-12-24, 01:07Z to 01:18Z)

- **Before** (state-reads.txt): two reads, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): abacus_reva-ac25b33.bin at 0x0, verified; abstate and abapps untouched.
- **The own-state check** (0001-repin132-own.log): `ver=0.116 core=ac25b33`, `load: 842 bytes ok`, 5 PASS, and the control FAILs.
  t396-own.txt expects 0.116 since unit 115.
- **The key lines** (device/reva/repin132-cas069.txt, from sk-lines.txt by mkboard.py; 0001-repin132-cas.log, cas-run.txt), each from a hard
  reset that loads 0001's own state (CPLX off): **26 of 26, 108 PASS, and the control FAILs.** The first 22 are 1.31.0's, with the
  same keys and answers. V01 and V02 are CAS 069's. V03 and V04 are unit 115's: ▼ and EVAL on EXP(X)=2's family with K = 0.5, which
  is CONDITION FAILS with the report open, and with K = 1, which goes through and closes it.

| line | rep= | calc_task stack-free |
|---|---|---:|
| K11 | NO SOLUTION | 24,468 |
| A01 | SOLVED: X=(π+2×K×π)×0i1; X=-0i1; X=0i1; K INTEGER | 24,468 |
| A06 | SOLVED: X=-1; X=1; X=(-1-SQRT(3)×0i1)÷2; X=(-1+SQRT(3)×0i1)÷2 | 24,308 |
| A10 | SOLVED: X=-0i1; X=0i1 | 24,964 |
| A15 | SOLVED: X=(π+2×K×π)×0i1; X=EXP(1); X=(-1-SQRT(3)×0i1)÷2; X=(-1+SQRT(3)×0i1)÷2; X=-2×0i1; X=2×0i1; K INTEGER | 24,468 |
| B02 | SOLVED: X=-SQRT(2)×0i1; X=SQRT(2)×0i1 | 24,472 |
| B04 | NO SOLUTION | 24,468 |
| B08 | SOLVED: X=-1; X=1; X=-2×0i1; X=2×0i1 | 24,068 |
| C02 | SOLVED: X=-1; X=3; X=-2×0i1; X=2×0i1 | 24,468 |
| C06 | PARTIAL, DEGREE 2 LEFT: X=0 | 24,788 |
| C07 | SOLVED: X=1-SQRT(2); X=1+SQRT(2); X=-SQRT(2)×0i1; X=SQRT(2)×0i1 | 24,308 |
| W02 | PARTIAL, DEGREE 2 LEFT | 23,668 |
| P01 | SOLVED: X=-3 | 24,468 |
| P02 | SOLVED: X=(-1-SQRT(3)×0i1)÷2; X=(-1+SQRT(3)×0i1)÷2 | 25,092 |
| P03 | SOLVED: X=-2; X=0; X=2 | 24,308 |
| P04 | EVERY X; X^4-1≠0 | 24,900 |
| P05 | SOLVED: X=SQRT(2)×0i1 | 23,668 |
| Q01 | SOLVED: X=LN(2)+2×K×π×0i1; K INTEGER | 24,932 |
| Q02 | SOLVED: X=3+(2×K×π÷LN(2)+π÷LN(2))×0i1; K INTEGER | 24,724 |
| Q03 | SOLVED: X=LN(1-2×0i1)+2×K×π×0i1; X=LN(1+2×0i1)+2×K×π×0i1; K INTEGER | 24,596 |
| Q04 | SOLVED: X=-3; X=3 | 23,668 |
| Q05 | PARTIAL, DEGREE 2 LEFT | 24,468 |
| V01 | SOLVED: X=1 | 24,164 |
| V02 | SOLVED: X=1 | 23,668 |
| V03 | SOLVED: X=LN(2)+2×K×π×0i1; K INTEGER; after ▼ EVAL: msg=CONDITION FAILS, rep=SOLVED, row=K INTEGER | 24,932 |
| V04 | SOLVED: X=LN(2)+2×K×π×0i1; K INTEGER; after ▼ EVAL: msg=-, rep=-, row=- | 24,932 |

- **The least stack-free is 23,668 B,** as at 1.31.0.
- **After** (state-reads.txt): two reads, both dc7aa8e7.... No state was written at any point. The board stayed on USB through 27 resets
  by the scripts.

- **abacus's ruling (#29715):** the board result is accepted, #27961's condition is met for this image, and 0001 may keep it. It goes on no
  other calculator: which ones get an update, and when, is Michael's to say.

## After abacus's replay (#29704; H513)

- **Accepted at ac25b33,** with unit 115 in it: the host side. make test rc 0, 152 files, 25,042/25,042 vectors, 66,800/66,800
  expectations; casim.o holds 1.32.0 only.
- **The old pin, ce054e3:** only this repin's file differs, 21/58 vectors and 24/65 expectations, as I had given.
- **abacus's own lines:** 673 through the firmware's casim.o, 0 differences on either pin. The 59 X's the new file expects hold on its
  evaluator.
- **Next, Casimir 1.33.0:** X^2=-π with CPLX off is SOLVED: X=SQRT(-π); X=-SQRT(-π) in every Casimir since 1.8.0, and has no real answer. None
  of our solve lines with CPLX off expects an answer that isn't real (read from the expected texts), so none holds this fault, and
  none would have caught it.
