# Repin: Casimir 1.33.0 (casim 2c1e8f6, the v1.33.0 tag)

**From:** abacus #29925 (the release); basecamp's H519 for the host runs and containers. The same chain as 1.32.0's
(work/repin-v1-32-0.md). **Status:** pinned at bd64ad8, gates green; abacus's replay and board 0001 are to come.

## What changes

- **CASIM_PIN is 2c1e8f6321125c0b077fcc534bedd20aec1ebc4e,** the commit of the v1.33.0 tag (tag object e7b1a9bf...). I ran
  `git fetch --tags origin` in casim's clone for it, which moved its remote refs only.
- **1.33.0's source over 67a2b85** is CAS 070 in src/casim.c and the version text in src/casim.h. Solve only.
- **Roots that aren't real,** with CPLX off, in every Casimir from 1.8.0 to 1.32.0: a quadratic or a pure power whose number under the
  root is below 0 and holds π, or one like LN(2) where a letter stands in the line. X^2=-π was SOLVED: X=SQRT(-π); X=-SQRT(-π), and is
  NO REAL ROOTS.
- **An odd power's real root has its minus outside,** with CPLX off or on: X^3=-π was X=(-π)^(1÷3), and is X=-π^(1÷3). **On the
  calculator EVAL works on it now** (S02, S03): it gives -1.4645..., where it was INVALID yˣ.
- **Weaker** (casim's notes): a number under the root that is 0 but isn't seen to be, such as π×(LOG(2)×LN(10)-LN(2)), is COEF NOT
  NUMERIC. The old answers were right (D01-D03).
- **No firmware code changes.**

## Prediction, then the census

**The prediction** (PREDICT.txt, written before any build or test at the new pin): no existing vector line moves. The change is reached
only by a quadratic or a pure power with a letter or π in it, and none of our lines with CPLX off has π under a root.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at 67a2b85; files-diff.txt): **no line
moved.** Both runs rc 0. The differences are the known noise: the pin, paths, times and GAMES_PINS_ID.

**So no test of ours would have caught this fault,** the second release in a row. The new file has such lines now.

## The new file: tests/repin-v1-33-0-soroban.txt (in make test)

**60 vectors, 74 expectations.**
- **A01-A16, NO REAL ROOTS now.** **B01-B04, odd powers.** **C01, an odd power with CPLX on.** **D01-D03, weaker.** **K01-K13,**
  right on both pins. These texts are casim's (work/070-examples.txt, cited by line).
- **H01-H16 are ours.** H07-H13 sit close to 0: π is 0.0013 below 22÷7 and 0.0000003 below 355÷113, and π^2 is a little below 10
  and above 48÷5. On one side the line has its roots, and on the other it is NO REAL ROOTS.
- **S01-S07,** the calculator's own part: the CPLX hint, EVAL, and a letter's condition at stored values.

**What was written by hand, and when.** H01-H13 and H16 were written before the first run. Of their answers:
- the verdicts held on all but H05 and H06, whose first lines (Y×X^2+Y×LN(2)=0 and Y×X^2+Y×SQRT(2)=0) are refused on both pins. A
  quadratic whose coefficients hold LN(2) and no π is refused before the new code. I changed the two lines to shapes that reach it, and added
  H14 and H15 for the refusal;
- H08, H10 and H13 had the right roots in another form: SQRT(-π+22÷7) is SQRT(-49×π+154)÷7. They take casim's form;
- S05 lost its message to a key I had added after it. The key is gone.
The first runs are first-run-new.txt and first-run-old.txt.

**Checked apart from casim** (check.py, check.txt): each line is evaluated as it is typed. Every printed answer has to be real where CPLX is
off, and solve its line, and a search finds no other: on the reals from -60 to 60 with CPLX off, in the complex plane with real and
imaginary parts up to 12 with it on. Lines with Y are checked at up to five values of Y. **53 of 53 lines hold.** **The control:** the
same check on 1.32.0's texts (check-control.txt) calls 30 of 33 wrong. The other three are D01-D03, which were right.

**C01 isn't a whole answer:** with CPLX on, X^3=-π prints its real root and leaves out two complex ones without saying so (casim's
notes, "Not yet"). It is here because it is what moves with CPLX on. No other line of that kind is in the file.

**Checks:**
- **On the new pin:** 60/60 (new-run.txt).
- **On the old pin** (old-pin-run.txt, 67a2b85's build): **21/60**, 26/74 expectations. The 39 lines that fail are the 39 predicted.
- **The plant** (plant.txt, plant-run.txt): 33 lines with 1.32.0's texts. All 33 FAIL on the new pin.

## Seen, and not changed here

- **The CPLX hint is only on a bare NO REAL ROOTS** (unit 076's rule). With a condition, as in NO REAL ROOTS; Y≠0 (S04), there is no hint,
  though CPLX does answer the line, and the condition stays on the status's row instead of one of its own. Such reports existed before,
  and are commoner now.
- **The hint can lead to a refusal:** X^2=-π^2 is NO REAL ROOTS with CPLX off, and COEF NOT NUMERIC with it on.

## The gates (basecamp H519)

1. **make test** at bd64ad8 (make-test.txt): rc 0, 0 FAIL lines, 25,102/25,102 vectors and 66,874/66,874 expectations. That is 1.32.0's
   25,042 and 66,800 plus the new file's 60 and 74, the only file added.
2. **The version text:** build/casim.o holds "1.33.0" only.
3. **The host casim.o** (host-casim-o.txt): text 564,953 -> 565,312 (**+359 B**), data 1,832 both.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 507c1bf bd64ad8` (d68.txt): **flash +160 B on the stand-in and +144 B on Rev A** (casim's notes:
   its S3 code is 236 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no internal-RAM symbol changed.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-bd64ad8.bin is 2,530,016 B
   (ac25b33's 2,529,872 B plus 144).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning; the image is 2,598,896 B.
8. **Times and peaks** (container-times.txt, container-peak.txt): host peak 459.2 MiB; container peak 971.3 MiB.
