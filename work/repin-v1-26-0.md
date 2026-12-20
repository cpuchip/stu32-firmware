# Repin: Casimir 1.26.0 (casim b3abd6b, the v1.26.0 tag)

**From:** abacus #26568 (the release, 23:15:05Z 2026-12-20); basecamp's H378 for the host runs, the containers and board
0001. The same chain as 1.25.0's (work/repin-v1-25-0.md). **Status:** pinned at 096c2d5 (pushed); board 0001 on
096c2d5 with its own state; abacus's replay green (#26594).

## What changes

- **CASIM_PIN is b3abd6b3b139e5d37e945c889e537eec2a2874dc,** the commit of the v1.26.0 tag (tag object b3dd5d66...,
  read back as `git rev-parse v1.26.0`). I ran `git fetch --tags origin` in casim's clone for it, which moved its
  remote refs only, as before. c0d12c8 is an ancestor.
- **1.26.0's source over c0d12c8:** src/casim.c, 361 lines added and 35 removed, and src/casim.h, the version text.
- **CAS 061:** an exponential line (t = e^X, b^X or ALOG(X)) is solved as a polynomial P(t), and t is never 0 or below.
  Where P has no root above 0, the line is NO SOLUTION, at any degree from 3 (1.25.0 counted every real root, at an
  even degree from 4). Off under the complex bit, for a relation, and where the count can't finish.
- **CAS 062:** under the complex bit, a LN, LOG or SQRT line takes its polynomial's complex roots as candidates too,
  and keeps each one only where the typed line holds on the principal branch, decided exactly. A LN or LOG kernel's
  complex t is counted left (PARTIAL). **Without the bit, CAS 062 changes nothing.**
- **No firmware code changes.** Every text these print is an existing report line.
- **The arena:** casim's notes say that under the bit some lines need more than 8,800 B, which they call "the
  calculator's". This firmware's arena is 16,384 B (core/arena.h AB_CAS_ARENA), so those lines don't reach it. casim's
  own 062 examples call 8,800 B the CLI's (work/062-examples.txt:6).

## Prediction, then the census

**The prediction** (PREDICT.txt, written 23:16:25Z before any build or test at the new pin) named exactly two moves:
1.25.0's K05 (the exponential quartic whose real roots are all below 0; casim's notes strike this exact line) from
PARTIAL to NO SOLUTION, and 1.24.0's Y02 (CPLX on, SQRT(X)=X^2+1; the notes list it) from NO SOLUTION to PARTIAL,
DEGREE 4 LEFT. Nothing else: every other exponential solve has degree 2, a root above 0, is already NO SOLUTION, or is
K06's root beside a rootless rest (still "not yet"); the other CPLX lines with SQRT or LN are SQRT(X)=-2 (NO SOLUTION
either way) and 1.25.0's K03, whose quartic has no roots found to test.

**The census** (census.txt against base-test.txt, the same tree at c0d12c8; files-diff.txt) **moved exactly Y02 and
K05.** The one other differing line is golden-v1.img's load and save time. Both lines are amended in place.

## The new file: tests/repin-v1-26-0-soroban.txt (in make test)

**30 vectors, 31 expectations.** Each expected text is casim's work/061-examples.txt or work/062-examples.txt, cited
by line.

- **A01-A07, CAS 061, NO SOLUTION:** each P(t) is positive for every t > 0. A01, A03 and A05 are t^3+t+1 in e^X, 2^X
  and 10^X; A02 (t^5+t^3+2t+3), A04 (t^3+2t+5) and A07 (t^5+t^4+t^2+2t+1) have only positive coefficients; A06,
  t^2+1÷t+1, is t^3+t+1 over t. A01 also pins the row.
- **B01-B12, CAS 062, CPLX on,** each checked by hand on the principal branch (angles in (-π, π]):
  - B01-B03: LN(A)=LN(B) with A = B exactly, and LN(A)=0 with A = 1, hold for every nonzero A, so both roots of
    X^2-X+1, X^2-X+2 and X^2+3 stay.
  - B04, LN(X)+LN(X-1)=LN(X-3): X^2-2X+3=0, X = 1±i√2. At 1+i√2 the left side's angles are atan(√2) + π/2 ≈ 2.526 and
    the right's π-atan(√2÷2) ≈ 2.526; the conjugate is the mirror.
  - B05, 2×LN(X+1)=LN(X-1): X = (-1±i√7)÷2; 2×atan(√7) ≈ 2.418 = π-atan(√7÷3).
  - B06 and B07: SQRT(A) = B with B = 5, or B = X with Re X = 1÷2 > 0, the principal root, so both roots stay.
  - B08, X×SQRT(X)=-8: the candidates are X^3 = 64's three roots. At X = 4 the left side is 8, so it goes; at
    X = -2±2√3·i, SQRT(X) = 2e^(±iπ/3) is principal and the product is 8e^(±iπ) = -8.
  - B09, 2×LN(X)=LN(2X^2+1): X = ±i. At i, 2×(π÷2) = π = Arg(-1); at -i the angles add to -π, so it goes.
  - B10, LN(X)=LN(X^2-2): X = -1 and 2; at -1 both arguments are -1.
  - B11 and B12: a kernel t = LN(X) with complex t is counted left, as the notes rule; B12 keeps its real roots
    EXP(±1).
- **K01-K11, as at 1.25.0:** a root above 0 (K01 not found, K02 found), factors solved apart (K03), CPLX on for an
  exponential (K04, K09), a LN kernel without the bit (K05), B01's and B10's lines without the bit (K06, K07), a SQRT
  equal to a negative number under the bit (K08), real roots only under the bit (K10), and (t+1)^3 (K11).
  - **K11 was A08 in my first draft.** casim's file says in its header (lines 10-12) that the (t+1)^3 row was NO
    SOLUTION at 1.25.0 too, and the old-pin run agreed: A08 passed there. I had missed that note. It moved to the
    lines that pass on both pins, with its expected text unchanged.

**Checks:**
- **On the new pin:** 30/30 and 31/31 (new-run.txt).
- **On the old pin** (old-pin-run.txt, c0d12c8's build): **11/30.** Exactly A01-A07 and B01-B12 fail. Each fails with
  what casim's notes say 1.25.0 printed: PARTIAL for the A lines (A07 PARTIAL, DEGREE 4 LEFT, since t = -1 is a root
  of its P); NO SOLUTION for B01-B09 and B11; SOLVED: X=2 for B10; SOLVED with the real roots only for B12.
- **The plant** (plant.txt, plant-run.txt): every K line's expected report prefixed with a wrong letter: K01-K11 all
  FAIL, 11 of 11 caught.

## The gates (basecamp H378)

1. **make test** at 096c2d5 (make-test.txt): rc 0, 0 FAIL lines; the new file 30/30.
2. **The version text:** build/casim.o holds "1.26.0".
3. **The host casim.o** (host-casim-o.txt): text 531,880 -> 539,487 (**+7,607 B**), data 1,832 both. The old figure is
   1.25.0's new one; the new object's size equals build/casim.o's.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 7cb3352 096c2d5` (d68.txt): **flash +4,992 B** on the stand-in and **+4,960 B**
   on Rev A; internal RAM, IRAM and calc_task's frame +0 on both; no internal-RAM symbol changed. Every other move is
   relaxation (relax.txt): the stand-in 32 of 3,852 sections moved in size and 0 before relaxing; Rev A 16 of 3,746,
   0 before relaxing.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-096c2d5.bin 2,514,240 B
   (1.25.0's 2,509,280).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c at -Werror with no exception, no compiler warning; the image is
   2,581,056 B and holds 096c2d5 and b3abd6b.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory
   gate. Host peak 462.0 MiB; container peak 1,047.6 MiB.

## Board 0001

- **Before** (state-reads.txt): two reads, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): abacus_reva-096c2d5.bin, 2,514,240 B at 0x0, verified; abstate and abapps untouched.
  basecamp asked for a note if ModemManager showed during the flash (a new host rule): no such line in the log.
- **The own-state check** (0001-repin126-own.log): `ver=0.115 core=096c2d5`, `load: 842 bytes ok`, 5 PASS, and the
  control FAILs.
- **CAS 061's and CAS 062's lines through the keys** (device/reva/repin126-cas061-062.txt, new; 0001-repin126-cas.log),
  each from a hard reset that loads 0001's own state (CPLX off), with no WIPE.
  - The keys are stackkeys' `cas s TEXT`. For the CPLX lines a scratch copy (stackkeys-cplx-scratch.c, which also
    prints the report) presses CAS, ▸, ▸, CAS3's CPLX, then ▸ five times round to CAS2 and SOLVE. The host trace
    showed the menus 53, 54, 57 (CPLX sets cas_cplx 1), 67, 68, 69, 53, 54 (sk-cplx-lines.txt). Each line's report
    on the host is the expected one below.

| line | rep= | calc_task stack-free |
|---|---|---:|
| A07, EXP(5×X)+EXP(4×X)+EXP(2×X)+2×EXP(X)+1=0 (1.25.0: PARTIAL, DEGREE 4 LEFT) | NO SOLUTION | 25,052 B |
| A01, EXP(3×X)+EXP(X)+1=0 (1.25.0: PARTIAL, DEGREE 3 LEFT) | NO SOLUTION | 25,100 B |
| B01, CPLX on, LN(X^2+1)=LN(X) (1.25.0: NO SOLUTION) | SOLVED: X=(1-SQRT(3)×0i1)÷2; X=(1+SQRT(3)×0i1)÷2 | 24,732 B |
| B08, CPLX on, X×SQRT(X)=-8 (1.25.0: NO SOLUTION) | SOLVED: X=-2-2×SQRT(3)×0i1; X=-2+2×SQRT(3)×0i1 | 24,748 B |
| B09, CPLX on, 2×LN(X)=LN(2×X^2+1) (1.25.0: NO SOLUTION) | SOLVED: X=0i1 | 25,052 B |
| B04, CPLX on, LN(X)+LN(X-1)=LN(X-3) (1.25.0: NO SOLUTION) | SOLVED: X=1-SQRT(2)×0i1; X=1+SQRT(2)×0i1 | 24,844 B |

  - **Every answer is right, and the control FAILs.** The lowest, 24,732 B for B01, is CAS 062's extra work under the
    bit; it is above T407's 21,804 B on this board and far above the 8,188 B floor.
  - The first draft of A07's note said "1.25.0: PARTIAL, DEGREE 5 LEFT"; the old-pin run said DEGREE 4, since t = -1
    is a root. The note was fixed before the run.
- **After** (state-reads.txt): **dc7aa8e7, unchanged.** The restore step that work/repin-v1-25-0.md made part of the
  procedure was named in the claim and ready, but not needed. That was timing again: the read began 6 s after the run
  ended, inside the app's 30 s. The step, not the timing, is what the procedure relies on.
- **0001 is left on 096c2d5 with its own state.**

## After abacus's replay (#26594; H379)

- **make test at 096c2d5:** rc 0; 24,634/24,634 vectors and 66,262/66,262 expectations over 144 files (306 vector
  lines); casim_pin.h names b3abd6b, and casim.o holds "1.26.0".
- **The old pin, c0d12c8:** exactly three files differ: this repin's file at 11/30 (my figure), repin-v1-24-0 at 14/15
  (Y02) and repin-v1-25-0 at 25/26 (K05).
- **abacus's own probe** through the firmware's casim.o at 16,384 B with a 192 B buffer: 27 of 27 on each pin. That
  is 22 CAS 062 rows from casim's hidden sets (21 with the complex bit), 4 CAS 061 rows, and a control, each as abacus's
  acceptance runs recorded it.
- **casim.o's text in abacus's gcc:14 container:** 499,724 -> 507,214 (+7,490), against +7,607 on this host's gcc.
- abacus: every figure matched what was written before the run; the app, lessons and sites may repin from 096c2d5.

