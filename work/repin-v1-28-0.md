# Repin: Casimir 1.28.0 (casim 4c615f1, the v1.28.0 tag)

**From:** abacus #27676 (the release, 17:35:53Z 2026-12-22); basecamp's H435 for the host runs, the containers and board
0001. The same chain as 1.27.0's (work/repin-v1-27-0.md). **Status:** pinned at eb8d191 (pushed); board 0001 on
eb8d191 with its own state; abacus's replay green (#27732).

## What changes

- **CASIM_PIN is 4c615f1af94a4c9622bc87c6317d75ef374ce1db,** the commit of the v1.28.0 tag (tag object 5fb355c1...,
  read back as `git rev-parse v1.28.0`). I ran `git fetch --tags origin` in casim's clone for it, which moved its
  remote refs only, as before. c1dcdee is an ancestor, and 4c615f1 is on origin/main.
- **1.28.0's source over c1dcdee** is CAS 064 in src/casim.c (173 lines in the diffstat) and the version text in
  src/casim.h.
- **CAS 064, without the complex bit:** where a line holds a root of u other than X, or ABS(u), beside u's own whole
  powers, the line is read as one polynomial in t = SQRT(u), u^(p÷q) or ABS(u). CAS 061 and 063's count then applies as
  it did for u = X, so many lines go from PARTIAL to NO SOLUTION, or to a lower degree left. ABS(u) takes only u's even
  powers.
- **CAS 064, under the bit:** 1.27.0's known wrong family is fixed. In a root line that comes down to s^p = c, the
  complex s on the principal branch are counted left (PARTIAL), where 1.27.0 printed NO SOLUTION or a SOLVED that missed
  them. An s on the end of the branch, where u is a negative real, gives its X.
- **One known line gets weaker** (casim's notes): (X^2+1)×SQRT(X^2+1)+2×(X^2+1)+3×SQRT(X^2+1)-2=0 was NO SOLUTION and is
  PARTIAL, DEGREE 3 LEFT. Its polynomial has a root near 0.48, and solve doesn't use that SQRT(X^2+1) is at least 1.
  PARTIAL is still true of it. It is W01 below.
- **No firmware code changes.** Every text these print is an existing report line.

## Prediction, then the census

**The prediction** (PREDICT.txt, written 17:38:12Z, before any build or test at the new pin) named one move among the
firmware's existing lines: 1.24.0's Y12, SQRT(X+6)=3×X-X^2, from PARTIAL, DEGREE 4 LEFT to NO SOLUTION. With X = t^2-6
it is t^4-15t^2+t+54 = 0, which for t ≥ 0 is least near t = 2.72, at about 0.48, so it has no root there. casim moved its
own 059 row the same way. The other PARTIAL root lines have u = X or are typed products.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at c1dcdee;
files-diff.txt) **moved Y12 and nothing else:** `expected %CASREP=PARTIAL,_DEGREE_4_LEFT, got NO_SOLUTION`. Both runs rc
0 (the new one with make -i's one ignored error). The other lines that differ are the known noise: the pin and paths,
gen_games_test's GAMES_PINS_ID, golden-v1.img's load and save times, and /usr/bin/time's figures.

**Y12 is amended** in tests/repin-v1-24-0-soroban.txt, with the reason on its line.

## The new file: tests/repin-v1-28-0-soroban.txt (in make test)

**56 vectors, 57 expectations,** from casim's work/064-examples.txt (cited by line) and three lines from its release
notes (W01, W02, C03), each checked by hand:
- **A01-A11, NO SOLUTION without the bit.** Each P(t) has no root at or above 0:
  - A01 and A04-A07 are t^3+t^2+1; A02 and A03 are t^3+t^2+2; A09 and A10 are t^3+t^2+1 in t = u^(-1÷2) and
    1÷ABS(u); A11 is t^3+4t^2+7. All their coefficients are positive.
  - A08, t^3-t^2+1, is least for t ≥ 0 at t = 2÷3, where it is about 0.85.
- **A12-A14, other answers:** ABS(2×X+1)^3 = 7 is solved, both signs; A13's t^3-t^2-2 has a root near 1.70 and A14's
  t^3+t-1 one near 0.68, neither found exactly, so PARTIAL, DEGREE 3 LEFT.
- **W01 and W02:** the weaker line, without the bit and with it.
- **C01-C03, CPLX on, u beside its root:** C01 is as at 1.27.0; C02 and C03 have less left.
- **D01-D12, the known wrong family:** the angles of the complex s are checked against the branch, ±90° for SQRT and
  ±60° for a cube root. For example D07, X^(5÷2)=32: s^5 = 32 has s = 2 (X=4) and two s at ±72° inside ±90°.
- **E01-E07, the end of the branch:** for example E01 is X^(-1÷3)×(3×X+4), so X=-4÷3, where s is at 60° exactly.
- **K01-K18, as at 1.27.0:** an odd power of u beside ABS(u), ABS under the bit, a typed product, A(X)×P(t), complex s
  outside the branch (K11-K14), and D01's, D07's, E01's and E03's lines without the bit (K15-K18).

064-examples rows left out: those at arenas the calculator doesn't have (9,856, 10,240, 10,368 and 11,264 B), those
whose answer there rests on running out of room at 8,800 B, and near-repeats of a line here.

**Checks:**
- **On the new pin:** 56/56 and 57/57 (new-run.txt).
- **On the old pin** (old-pin-run.txt, c1dcdee's build): **19/56.** Exactly A01-A14, W01, W02, C02, C03, D01-D12 and
  E01-E07 fail, 37 lines, each with what PREDICT.txt said c1dcdee prints. A12 was a guess between two texts there (it is
  PARTIAL, DEGREE 6 LEFT). A08 and A14 are refused as NOT A POLYNOMIAL, checked by a second run of those two.
- **The plant** (plant.txt, plant-run.txt): every K line's expected text made wrong. K01-K18 all FAIL, 18 of 18 caught.
- **1.27.0's known-family file** (work/repin-v1-27-0-evidence/known-family.txt): its five CPLX lines are D07, D01, D02,
  D06 and D10 here, now right and in make test; its line without the bit is K15, unmoved.

## The gates (basecamp H435)

1. **make test** at eb8d191 (make-test.txt): rc 0, 0 FAIL lines; the new file 56/56, 1.24.0's file 15/15.
2. **The version text:** build/casim.o holds "1.28.0".
3. **The host casim.o** (host-casim-o.txt): text 539,414 -> 543,238 (**+3,824 B**), data 1,832 both. The old figure is
   1.27.0's new one.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 4dba23c eb8d191` (d68.txt): **flash +2,656 B** on the stand-in and **+2,800 B**
   on Rev A (casim's notes: its S3 code is 2,967 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no
   internal-RAM symbol changed. The other moved sections are in objects identical in both builds (relaxation), but for
   one of libc's, svfscanf's 8-byte literal move on the stand-in, which isn't in the build tree to compare.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-eb8d191.bin is 2,517,056
   B (4dba23c's 2,514,256 B plus 2,800).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning (the two warning lines are
   ESP-IDF's activation: no user name for uid 1001); the image is 2,583,760 B and holds eb8d191 and 4c615f1.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory
   gate. Host peak 719.8 MiB (one sample, as the census's second build started; 459.8 otherwise); container peak
   1,691.6 MiB (the P4 build).

## Board 0001

- **Before** (state-reads.txt): two reads, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): abacus_reva-eb8d191.bin, 2,517,056 B at 0x0, verified; abstate and abapps untouched.
- **The own-state check** (0001-repin128-own.log): `ver=0.115 core=eb8d191`, `load: 842 bytes ok`, 5 PASS, and the
  control FAILs.
- **CAS 064's lines through the keys** (device/reva/repin128-cas064.txt, new; 0001-repin128-cas.log), each from a hard
  reset that loads 0001's own state (CPLX off), with no WIPE. The key lists are stackkeys' own (sk-lines.txt), written
  out by mkboard.py, which reproduces 1.27.0's key file from its lists. The CPLX lines use the same scratch copy as at
  1.27.0 (work/repin-v1-27-0-evidence/stackkeys-cplx-scratch.c).

| line | rep= | calc_task stack-free |
|---|---|---:|
| A01, SQRT(X-1)^3+SQRT(X-1)^2+1=0 (1.27.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,092 B |
| A04, SQRT(X^2+1)^3+X^2+2=0 (PARTIAL, DEGREE 6 LEFT) | NO SOLUTION | 25,092 B |
| A09, SQRT(X-1)^(-3)+(X-1)^(-1)+1=0 (PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,012 B |
| A11, ABS(X-1)^3+4×(X^2-2×X+1)+7=0, needs 16,384 B (PARTIAL, DEGREE 6 LEFT) | NO SOLUTION | 25,092 B |
| A12, (4×X^2+4×X+1)×ABS(2×X+1)-7=0 (PARTIAL, DEGREE 6 LEFT) | SOLVED: X=-7^(1÷3)÷2-1÷2; X=7^(1÷3)÷2-1÷2 | 23,908 B |
| W01, the weaker line (NO SOLUTION) | PARTIAL, DEGREE 3 LEFT | 24,948 B |
| Y12, SQRT(X+6)=3×X-X^2 (PARTIAL, DEGREE 4 LEFT) | NO SOLUTION | 25,268 B |
| D01, CPLX on, X^(3÷2)+9=0 (NO SOLUTION, wrong) | PARTIAL, DEGREE 2 LEFT | 25,092 B |
| D07, CPLX on, X^(5÷2)=32 (SOLVED: X=4, incomplete) | PARTIAL, DEGREE 2 LEFT: X=4 | 24,548 B |
| E01, CPLX on, 3×X^(2÷3)+4×X^(-1÷3)=0 (NO SOLUTION, wrong) | SOLVED: X=-4÷3 | 24,724 B |
| E06, CPLX on, X^(5÷4)+X^(-7÷4)=0 (NO SOLUTION, wrong) | PARTIAL, DEGREE 2 LEFT: X=-1 | 24,740 B |

  - **Every answer is right, and the control FAILs.** The lowest, 23,908 B for A12, is far above the 8,188 B floor
    (1.27.0's lowest was 25,012 B, over other lines).
- **After** (state-reads.txt): **dc7aa8e7, unchanged,** in a read right after the run and in a second one, after the
  first had reset the board. The restore step was ready and not needed.
- **0001 is left on eb8d191 with its own state.**

## After abacus's replay (#27732; H439)

- **make test at eb8d191:** rc 0; 24,724/24,724 vectors and 66,384/66,384 expectations over 147 files (309 vector
  lines), as I had worked out from 1.27.0's totals; casim.o holds "1.28.0" and pins 4c615f1.
- **The old pin, c1dcdee:** two files differ, this repin's (19/56 vectors) and 1.24.0's (14/15: Y12, whose expected
  text is the new one).
- **abacus's own probe** through the firmware's casim.o at 16,384 B: 36 rows, 0 differences on each pin.
- **casim.o's text in abacus's gcc:14 container:** 507,161 -> 510,798 (+3,637), against +3,824 on this host's gcc.
- abacus: every prediction held; tally may repin from eb8d191, then tutor and primer.

## Another known wrong family under CPLX (casim's notes corrected after the tag)

casim's 1.28.0 notes said no wrong answer was known. They were corrected after the release (casim 914bd85; the tag
hasn't moved): with CPLX on, a polynomial factor's complex roots are lost beside an EXP, 2^X, ALOG or ABS factor, or over
a divisor holding a constant such as π. The notes date it to 1.23.0, and 1.27.0 has the same lines wrong, so this repin
makes none worse; the fix is to come in 1.29.0.

The firmware's keys print the notes' four examples as the notes say, at 4c615f1 and at c1dcdee alike
(known-family.txt, known-family-run.txt, 6/6 on each): with CPLX on, (EXP(X)+1)×(X^2+1)=0, X^2×EXP(X)+EXP(X)=0 and
(X^2+1)÷(X-π)=0 are NO SOLUTION, and (EXP(X)-2)×(X^2+1)=0 is SOLVED: X=LN(2), though X=-i and X=i solve all four.
Without CPLX the two I ran are right. These are expectations of what it prints, not of what is right: none is in make
test, and no line of that family was there before (every CASSOLVE line with CPLX on was searched for EXP, a base power,
ALOG, ABS and a divisor). 1.26.0's K09, EXP(2×X)+EXP(X)+1=0 with CPLX on, is a different documented gap: it prints NO
SOLUTION because casim keeps EXP real, though complex X solve it.
