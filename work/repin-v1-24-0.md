# Repin: Casimir 1.24.0 (casim c990569, the v1.24.0 tag)

**From:** abacus #25678 (the release, 19:27:56Z 2026-12-18); basecamp's H319 for the containers and board 0001. The same
chain as 1.23.1's (work/repin-v1-23-1.md): the prediction, the pin, the census, a test file, the gates, the board, then
abacus's replay. **Status:** pinned at 6d9fd8c (pushed).

## What changes

- **CASIM_PIN is c990569c17682d7f439b1dd79c2ac740e38a6c73,** the commit of the v1.24.0 tag (tag object 861e0cd6...,
  read back as `git rev-parse v1.24.0`). The commit was already in casim's clone. I ran `git fetch --tags origin` there
  for the tag, which moved its remote refs only, as at 1.23.1.
- **1.24.0's source over 5214e42:** src/casim.c, 86 lines changed, and src/casim.h, the version text alone. The rest is
  casim's tests, scripts and records.
- **CAS 059:** a solve line with square roots or ABS that 1.23.1 left `PARTIAL, DEGREE n LEFT` is NO SOLUTION where the
  polynomial left once the roots are squared away has no real root. casim counts that with Sturm's chain in integers.
  The line must also be one polynomial, with no root found. Every other line is as at 1.23.1, and no text, form or
  status is new.
- **No firmware code changes.** NO SOLUTION is already a report line (1.23.0's Z12 and Z13), and steps on these lines
  were already BAD_ARG, shown as UNSUPPORTED with the report open.

## Prediction, then the census

**The prediction** (PREDICT.txt, written 19:29:37Z before any build or test at the new pin) was that **no firmware test
line moves:**
- The vectors hold eight root or ABS solves, and none expects PARTIAL.
- No test that expects PARTIAL has a root, ABS or a fractional power in its equation.
- The steps corpus has no root or ABS solve.

**The census** (census.txt: `make -i test` at the new pin, against base-test.txt, the same tree at 5214e42;
files-diff.txt) **moved nothing.** Every count line is the same. Two lines differ, and neither comes from casim:
- gen_games_test's digest, which changes on every run;
- golden-v1.img's save time (16 us to 15 us).

## The new file: tests/repin-v1-24-0-soroban.txt (in make test)

**15 vectors, 21 expectations,** through the CAS keys. Each expected text is from casim's work/059-examples.txt, cited
by line.

- **Y01-Y09, NO SOLUTION:** each checked by hand to have no real solution:
  - Y01-Y03: SQRT(X)=X^2+1, with CPLX on, and typed as X^(1÷2). For X ≤ 1, SQRT(X) ≤ 1 ≤ X^2+1, and equality would
    need X=1 and X=0 at once. Past 1, SQRT(X) < X < X^2+1.
  - Y04, SQRT(X)=X^3+2: up to X=4, SQRT(X) ≤ 2 ≤ X^3+2, and at 4 the right side is 66. Past 4, SQRT(X) < X^3.
  - Y05, SQRT(X+SQRT(X))=X^2+1:
    - For X ≥ 1: X^4 ≥ X and 2X^2+1 > SQRT(X), so (X^2+1)^2 > X+SQRT(X).
    - For X in [0,1]: SQRT(X) ≤ (1+X)÷2, and 2X^4+4X^2-3X+1 > 0, since 4X^2-3X+1 has a negative discriminant.
  - Y06, SQRT(X)+SQRT(X+1)=X^2+X+4: SQRT(X)+SQRT(X+1) ≤ 2×SQRT(X+1) ≤ X+2 < X^2+X+4.
  - Y07, SQRT(3×X-3)+SQRT(-2×X+2)=X^2-4: both roots are real only at X=1, where the left side is 0 and the right is -3.
    It runs at the calculator's own 16,384 B, the arena casim's row names.
  - Y08, ABS(X)=X^4+1: for ABS(X) ≤ 1 the right side is at least 1, and is 2 at ABS(X)=1. Past 1, X^4 > ABS(X).
  - Y09, ABS(X-1)=X^4+X^2+2: ABS(X-1) ≤ ABS(X)+1 < X^2+2, since X^2-ABS(X)+1 > 0.
  - Y01 and Y08 also pin the cursor's row (%CASROW=NO_SOLUTION).
- **Y10:** Y01's steps are BAD_ARG, shown as UNSUPPORTED with the report still open (1.23.0's Z03).
- **Y11-Y15, still PARTIAL:**
  - Y11: a real root that isn't found exactly (SQRT(X)=X^2-1, near 1.49).
  - Y12: real roots that are all extraneous (the reviewer's safe direction).
  - Y13 and Y14: a product's factors solved apart; in Y14 the root X=2 is on a row of its own.
  - Y15: a plain quartic, which is not a root line.

**Checks:**
- **On the new pin:** 15/15 and 21/21.
- **On the old pin** (old-pin-run.txt: CASIM_PIN at 5214e42, build/vectors rebuilt, casim.o "1.23.1"): **5/15, 9/21.**
  Y01-Y10 fail, and only they; each got `PARTIAL, DEGREE 4 LEFT` or, for Y07 and Y08, `DEGREE 8`. Y08's matches the
  release notes. Y10's steps half passes on both pins. Rebuilt at c990569, casim.o reads "1.24.0" again.
- **The plant** (plant.txt, plant-run.txt) puts in four wrong expectations: Y07 back to PARTIAL, Y11 and Y15 to NO
  SOLUTION, and Y14's cursor on the status row. All four fail, and only they do (11/15, 17/21). So the lines that pass
  on both pins are really checked.

## Results

1. **make test** at 6d9fd8c (make-test.txt): rc 0, 0 FAIL lines. The new file: 15/15 vectors, 21/21 expectations.
2. **The version text:** build/casim.o holds "1.24.0" (strings).
3. **The host casim.o** (Makefile's rule, each pin's src from `git archive`; host-casim-o.txt): text 530,313 ->
   531,653 (**+1,340 B**), data 1,832 both. The old figure is T410's new one. The new object's code equals build/casim.o's.
4. **make clang-check** (clang-check.txt): rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 4aa83ae 6d9fd8c` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,512,016 -> 2,513,040 (+1,024) | +0 | +0 | +0 |
| Rev A | 2,442,608 -> 2,443,616 (+1,008) | +0 | +0 | +0 |

   - casim's own S3 component grew 1,190 B (its notes). It is built with its own flags, so the two aren't the same
     measure.
   - **Every other move is relaxation** (relax.txt, T407's relax-all.py over every loaded .text and .literal section
     outside casim.c.obj): on the stand-in 34 of 3,852 moved in size and 0 in size before relaxing; on Rev A, 2 of 3,746
     and 0. No section is in one map only. The script's planted control is T407's.
6. **The package** (package.txt): device/reva/package.sh 6d9fd8c, rc 0, SHA256SUMS 11 of 11 OK; the image
   abacus_reva-6d9fd8c.bin is 2,509,152 bytes.

## Board 0001 (Rev A, 44:B1:76:C5:14:78; basecamp's H319, a chillacks lease)

- **The state before** (state-reads.txt): abstate and abapps read twice, both sha256 dc7aa8e7..., the backup's
  (T395's read, kept).
- **The app** (app-flash.txt): `state.sh app` wrote abacus_reva-6d9fd8c.bin at 0x0, hash verified, abstate and abapps
  untouched.
- **The own-state check** (device/reva/t396-own.txt; 0001-repin124-own.log): `ver=0.115 core=6d9fd8c`, `load: 842 bytes
  ok`, X=254 stop=NONE lines=0, stack-free 27,964 B at boot. 5 PASS, and the control FAILs.
- **CAS 059's heaviest lines through the keys** (device/reva/repin124-cas059.txt, new; 0001-repin124-cas059.log). As
  T407's t407-cas057.txt, each line starts from a hard reset, which loads 0001's own state and saves nothing; there is no
  WIPE. The keys are tests/stackkeys.c's `cas s TEXT`, and a scratch copy of stackkeys that prints the report gave each
  answer on the host before the run. After each line, X dumps the state, and stack-free= is calc_task's least free stack
  since that boot.

| line | rep= | calc_task stack-free |
|---|---|---:|
| boot (0001's own state) | | 27,964 B |
| Y08, ABS(X)=X^4+1 | NO SOLUTION | 25,276 B |
| Y07, SQRT(3×X-3)+SQRT(-2×X+2)=X^2-4 | NO SOLUTION | 25,276 B |
| SQRT(X^2+X+1)+SQRT(X^3-X+2)=X^3 (casim's slowest CAS 059 line, 1.148 times 1.23.1 on its bench) | PARTIAL, DEGREE 12 LEFT | 25,168 B |
| SQRT(SQRT(X^3+X+1)+X^2)=X^2-X (its other degree-8 count, 1.152) | PARTIAL, DEGREE 8 LEFT | 24,368 B |

  - **Every answer is right, and the control FAILs.**
  - The fourth line's boot read 27,884 B at its first dump, not 27,964. I didn't look into why; the 24,368 B is below
    either.
  - All four are above T407's lowest on this board, 21,804 B for CAS 057's LN five deep, and far above the 8,188 B
    floor the board scripts check.
  - The run doesn't time the lines. Of these four, only the last two reach casim's count with a degree of 8 or more.
- **The state after:** dc7aa8e7 again, so nothing was written back. **0001 is left on 6d9fd8c** with its own memory.
- **The containers** (container-times.txt, container-samples*.txt, container-peak.txt; soroban-repin-* through my
  shim, 4 GB cap, --rm, timeout):
  - clang-check 19:48:06-19:48:29Z, D68 19:48:29-19:51:10Z, package 19:51:10-19:52:27Z, one at a time, peak
    **1,210.4 MiB**;
  - the board's 19:52:51-19:56:02Z, peak 52.3 MiB;
  - none left. The lease was released.

**Not done:** the bench at 32 KB. STEPBENCH times steps pages (derive, integrate, polynomial solve), whose code CAS 059
doesn't change. T407 showed that on this chip such cases move up to 11% with code placement alone, which a bench can't
tell from the work. casim's own S3 run timed all 1,636 of its cases at a median of 1.003 times 1.23.1.

## For abacus

- **6d9fd8c** (the pin, tests/repin-v1-24-0-soroban.txt, its make test line) and this record.
- **The prediction held:** the census moved 0 lines. The new file is 15/15 on c990569 and 5/15 on 5214e42 (Y01-Y10 fail,
  only they), and a plant of four fails exactly those four.
- **make test** rc 0. clang-check 81 files, 0 failing.
- **Sizes:** host casim.o +1,340 B. D68 flash +1,024 on the stand-in and +1,008 on Rev A. RAM, IRAM and calc_task's
  frame +0, and every other move is relaxation.
- **0001** carries 6d9fd8c with its own memory unchanged (dc7aa8e7 read three times). CAS 059's four heaviest lines
  answer through its keys, the least stack free 24,368 B.
- **Version:** stays 0.115. No firmware source changed; VER's casim field reads c990569.

## After abacus's replay (#25693; H320)

- **Green at 6d9fd8c,** rc 0:
  - **make test:** 24,578/24,578 vectors and 66,199/66,199 expectations, 0 FAIL lines. That is 1.23.1's replay plus
    this file's 15 and 21.
  - **Pin moved back to 5214e42:** only this file's summary differs, at 5/15 and 9/21, as here.
  - **abacus's own probe,** through casim_solve and the firmware's casim.o at 16,384 B, 0 wrong on each pin:
    - five rows from its hidden sets (a059 AQ4001 and AQ3001, h059 S1L001, S1K001 and S2L001) are NO SOLUTION on
      c990569 and PARTIAL on 5214e42;
    - the board run's two degree-12 and degree-8 lines are PARTIAL on both pins;
    - the control, SQRT(X+3)=X-3, is X=6 on both.
- **The host casim.o in abacus's gcc:14 container:** 498,101 -> 499,563 (+1,462 B), against +1,340 here. The two
  containers differ again, as at 1.23.0 and 1.23.1.
- No ticket was opened for this repin. 0001 stays on 6d9fd8c.
