# Repin: Casimir 1.27.0 (casim c1dcdee, the v1.27.0 tag)

**From:** abacus #27015 (the release, 16:18:59Z 2026-12-21); basecamp's H405 for the host runs, the containers and board
0001. The same chain as 1.26.0's (work/repin-v1-26-0.md). **Status:** pinned at 4dba23c (pushed); board 0001 on
4dba23c with its own state; abacus's replay green (#27055).

## What changes

- **CASIM_PIN is c1dcdee930b62a5ea0040396867f0e255791fd04,** the commit of the v1.27.0 tag (tag object d5ad6465...,
  read back as `git rev-parse v1.27.0`). I ran `git fetch --tags origin` in casim's clone for it, which moved its
  remote refs only, as before. b3abd6b is an ancestor, and c1dcdee is on origin/main.
- **1.27.0's source over b3abd6b:** src/casim.c, 2 lines added and 3 removed, all in eq_kern, and src/casim.h, the
  version text.
- **CAS 063, without the complex bit:** a root kernel (t = SQRT(u), u^(p÷q), a negative power of u) or an ABS kernel
  (t = ABS(u)) is at least 0, so at any degree from 3 only P(t)'s roots at or above 0 can give an X; with none, the line
  is NO SOLUTION where 1.26.0 printed PARTIAL (1.26.0 counted every real root, and only at an even degree from 4). t = 0
  is solved apart. A typed product, a relation, and a line with a root at or above 0 print as at 1.26.0.
- **CAS 063, under the bit:** the line that kept an odd root's t real is gone, so its complex t is counted left
  (PARTIAL) where 1.26.0 printed NO SOLUTION or SOLVED.
- **No firmware code changes.** Every text these print is an existing report line.

## Prediction, then the census

**The prediction** (PREDICT.txt, written 16:20:44Z before any build or test at the new pin) named no move. The only
existing lines CAS 063 could reach are CASSOLVE lines with SQRT, ABS or ^( in their equation:
- Without the bit, the PARTIAL ones are 1.24.0's Y11-Y14. Y11 (SQRT(X)=X^2-1) and Y12 (SQRT(X+6)=3×X-X^2) are CAS
  059's squared lines, a quartic in X, and casim's 059-examples:35-36 still print PARTIAL, DEGREE 4 LEFT at c1dcdee.
  Y13 and Y14 are typed products, as at 1.26.0. Y08 is NO SOLUTION already.
  - Before writing PREDICT.txt I had counted Y12 as a move: in t = SQRT(X+6) it is t^4-15t^2+t+54 = 0, whose real roots (about -3.13 and
    -2.32) are both below 0. casim's unchanged 059 row said otherwise, and the line is solved by squaring, not as a
    kernel. The census agreed.
- Under the bit, every line is a SQRT (an even root: B06-B08, K08, Z13, Y02) or a pure power (C06), so none is an odd
  root kernel.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at b3abd6b;
files-diff.txt) **moved no line.** Both runs rc 0 with 0 FAIL lines. The lines that differ are the pin, the build
commands' VER_CASIM, the worktree's path, gen_games_test's GAMES_PINS_ID (a digest of pins that test makes up anew on
every run: it differed between 1.25.0's and 1.26.0's two runs too), and /usr/bin/time's figures. golden-v1.img's load
and save times were equal this time.

## The new file: tests/repin-v1-27-0-soroban.txt (in make test)

**26 vectors, 27 expectations,** all 25 rows of casim's work/063-examples.txt and 061-examples.txt's moved row (38),
each cited by line and checked by hand:
- **A01-A14, NO SOLUTION without the bit.** Each P(t) has no root at or above 0:
  - A01, A05, A07-A12 and A14 are t^3+t+1; A03 is t^3+3t^2+2t+1; A04 and A06 are t^4+t^3+2t+1. All their
    coefficients are positive.
  - A02, t^3-t+1, is least for t ≥ 0 at t = 1÷√3, where it is about 0.62.
  - A08 is a cube root, which casim reads only at or above 0 (its 1.26.0 notes: it doesn't read a real cube root).
  - A10's t = X^(-1÷2) is above 0, and A13 is t(t^3+t+1) in t = (X^2+1)^(1÷5): t = 0 needs X^2+1 = 0, so no X.
  - A10, A12 and A13 are the rows casim runs at 16,384 B, the calculator's arena.
- **C01-C03, CPLX on, an odd root's complex t counted left:** t^2-t+1 (2 left), t^4+t+1 (4 left), and t(t^2+1), whose
  t = 0 gives X=0 beside the pair.
- **K01-K09, as at 1.26.0:**
  - K01, t^3-3t+1: two roots above 0 (about 0.35 and 1.53), not found exactly.
  - K02: t = 0, so X=0.
  - K03: P(0) = 0 with an X there (as at 1.26.0, though t^3+t^2+1 has no root at or above 0).
  - K04: (t-1)(t^3+t+1), with X=1 found.
  - K05: a typed product.
  - K06 and K07: SQRT (even) and ABS under the bit.
  - K08 and K09: CAS 062's LN and LOG pure powers.

**Checks:**
- **On the new pin:** 26/26 and 27/27 (new-run.txt).
- **On the old pin** (old-pin-run.txt, b3abd6b's build): **9/26.** Exactly A01-A14 and C01-C03 fail, each with what
  PREDICT.txt's second part said b3abd6b prints, written before that run:
  - A04 and A06: PARTIAL, DEGREE 4 LEFT (t^4+t^3+2t+1 has a real root in (-1, 0), so 1.26.0's count of real roots
    found one).
  - The other A lines: PARTIAL, DEGREE 3 LEFT.
  - C01 and C02: NO SOLUTION. C03: SOLVED: X=0.
- **The plant** (plant.txt, plant-run.txt): every K line's expected report prefixed with a wrong letter. K01-K09 all
  FAIL, 9 of 9 caught.

## The gates (basecamp H405)

1. **make test** at 4dba23c (make-test.txt): rc 0, 0 FAIL lines; the new file 26/26.
2. **The version text:** build/casim.o holds "1.27.0".
3. **The host casim.o** (host-casim-o.txt): text 539,487 -> 539,414 (**-73 B**), data 1,832 both. The old figure is
   1.26.0's new one.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 9d2d56f 4dba23c` (d68.txt): **flash -48 B** on the stand-in and **-64 B** on
   Rev A (casim's notes: its S3 text is 54 B smaller). Internal RAM, IRAM and calc_task's frame +0 on both, and no
   internal-RAM symbol changed. The stand-in's five other moved sections are 4-byte literal pools in objects that are
   identical in both builds (relaxation); Rev A has none.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-4dba23c.bin is 2,514,256
   B (T415's 9d2d56f, 2,514,320 B, less 64).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning (the two warning lines are
   ESP-IDF's activation: no user name for uid 1001); the image is 2,580,960 B and holds 4dba23c and c1dcdee.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory
   gate. Host peak 458.6 MiB (the census) and 399.5 MiB (the gates); container peak 941.4 MiB.

## Board 0001

- **Before** (state-reads.txt): two reads, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): abacus_reva-4dba23c.bin, 2,514,256 B at 0x0, verified; abstate and abapps untouched.
  No ModemManager line in the log.
- **The own-state check** (0001-repin127-own.log): `ver=0.115 core=4dba23c`, `load: 842 bytes ok`, 5 PASS, and the
  control FAILs.
- **CAS 063's lines through the keys** (device/reva/repin127-cas063.txt, new; 0001-repin127-cas.log), each from a hard
  reset that loads 0001's own state (CPLX off), with no WIPE. The keys are stackkeys' `cas s TEXT`; for the CPLX lines
  the scratch copy from the 1.26.0 repin (stackkeys-cplx-scratch.c, unchanged) presses CAS, ▸, ▸, CAS3's CPLX, then ▸
  five times round to CAS2 and SOLVE. The host trace showed the menus 53, 54, 57 (CPLX sets cas_cplx 1), 67, 68, 69,
  53, 54, as at 1.26.0 (sk-cplx-lines.txt). Each line's report on the host is the expected one below; without the
  CPLX keys the host gives C01's line NO SOLUTION.

| line | rep= | calc_task stack-free |
|---|---|---:|
| A04, X^2+X×SQRT(X)+2×SQRT(X)+1=0, degree 4 (1.26.0: PARTIAL, DEGREE 4 LEFT) | NO SOLUTION | 25,092 B |
| A01, X×SQRT(X)+SQRT(X)+1=0 (1.26.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,092 B |
| A08, X+X^(1÷3)+1=0, a cube root (1.26.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,092 B |
| A10, X^(-3÷2)+X^(-1÷2)+1=0, at 16,384 B (1.26.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,092 B |
| A13, (X^2+1)^(4÷5)+(X^2+1)^(2÷5)+(X^2+1)^(1÷5)=0, at 16,384 B (1.26.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,092 B |
| C01, CPLX on, X^(2÷3)-X^(1÷3)+1=0 (1.26.0: NO SOLUTION) | PARTIAL, DEGREE 2 LEFT | 25,092 B |
| C03, CPLX on, X+X^(1÷3)=0 (1.26.0: SOLVED: X=0) | PARTIAL, DEGREE 2 LEFT: X=0 | 25,012 B |

  - **Every answer is right, and the control FAILs.** The lowest, 25,012 B for C03, is above 1.26.0's lowest
    (24,732 B, B01) and far above the 8,188 B floor.
- **After** (state-reads.txt): **dc7aa8e7, unchanged,** in a read 0 s after the run and again 16 s after that read
  ended. The restore step was named in the claim and ready, but not needed. The first read began inside the app's
  30 s again; the second read, after the first had reset the board, confirms the saved state is still 0001's own.
- **0001 is left on 4dba23c with its own state.**

## After abacus's replay (#27055; H407)

- **make test at bc48dba:** rc 0; 24,668/24,668 vectors and 66,327/66,327 expectations over 146 files (308 vector
  lines); casim.o holds "1.27.0" and pins c1dcdee.
- **The old pin, b3abd6b:** only this repin's file differs, at 9/26 vectors and 9/27 expectations (my figures).
- **abacus's own probe** through the firmware's casim.o at 16,384 B: 28 CAS 063 rows, 0 wrong on each pin.
- **casim.o's text in abacus's gcc:14 container:** 507,214 -> 507,161 (-53), against -73 on this host's gcc.
- abacus: every prediction held; tally, tutor and primer may repin from bc48dba.

## A known wrong family under CPLX (casim's notes after the tag)

casim's release notes for 1.27.0 were corrected twice after the tag (casim cf50765 and 2eb1c90; the code at the tag
is unchanged). They now name a family under the complex bit, there since at least 1.24.0, with its fix in CAS 064: a
root line that comes down to s^p = c, with s a principal root and p > 1, loses that equation's complex roots, so it
prints NO SOLUTION, or a SOLVED that misses complex answers, where a principal complex X exists. Without the bit each
such line is NO SOLUTION, which is right. The firmware's keys print the notes' examples as the notes say
(known-family.txt, known-family-run.txt, at c1dcdee's build, 6/6): with CPLX, X^(5÷2)=32 is SOLVED: X=4 (missing
X = 4e^(±4πi÷5)), and X^(3÷2)+9=0, SQRT(X)^3+9=0, X^(4÷3)+16=0 and (X-1)^(3÷2)+9=0 are NO SOLUTION; without it,
X^(3÷2)+9=0 is NO SOLUTION. These are expectations of what it prints, not of what is right: none is in make test, and
CAS 064's repin will move them.
