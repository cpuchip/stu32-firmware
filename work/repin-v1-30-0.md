# Repin: Casimir 1.30.0 (casim 9c73e0f, the v1.30.0 tag)

**From:** abacus #28089 (the release, 02:38:46Z 2026-12-23); basecamp's H461 for the host runs and containers. The same chain
as 1.29.0's (work/repin-v1-29-0.md). **Status:** pinned at a2f79f6, gates green; abacus's replay green (#28146), accepted for the app, lessons and sites. **The S3
image of a2f79f6 is NOT BOARD-CHECKED:** board 0001 is off USB. It goes on no calculator until the 12 key lines pass on a board
and its state reads right (abacus #27961, #28089). The app, lessons and sites don't use that image and don't wait for it.

**Since then:** Casimir 1.31.0 is pinned at 7986c23 (work/repin-v1-31-0.md). The board lines ran once, on that image, from
device/reva/repin131-cas066.txt, and all 22 passed on 2026-12-23; a2f79f6's image itself never ran on a board. 11 of the 19 marked lines below moved.

## What changes

- **CASIM_PIN is 9c73e0fcf656c5e671d28d6aba25a4eb09161689,** the commit of the v1.30.0 tag (tag object 61c2d5d6...). I ran
  `git fetch --tags origin` in casim's clone for it, which moved its remote refs only. 1d4ebc0 is an ancestor.
- **1.30.0's source over 1d4ebc0** is CAS 067 in src/casim.c (394 lines in the diffstat) and the version text in
  src/casim.h.
- **CAS 067, with CPLX on only,** fixes 1.29.0's five known wrong families:
  - a. a real root stays over a divisor whose LN, LOG or SQRT is of a number below 0;
  - b. EVERY X is printed only where casim can show it for every complex X its rows allow, and refused (CAS_NOT_POLY)
    otherwise;
  - c. ABS(u)=0 has u's complex roots;
  - d. a real root of a sum holding a SQRT and an ABS stays;
  - e. EVERY X has a row for the complex X where the line has no value.
- **Some lines get weaker, never wrong** (casim's notes): some true EVERY X lines are refused, and a few NO SOLUTION lines are
  PARTIAL. W01-W03 below.
- **Without CPLX nothing moves.** No firmware code changes; no form or status is new.

## Prediction, then the census

**The prediction** (PREDICT.txt, written before any build or test at the new pin): one existing vector line moves, 1.29.0's K05,
(X^2+2)÷(SQRT(ABS(X)-SQRT(2)-2)+X)=0, from PARTIAL, DEGREE 2 LEFT to SOLVED: X=SQRT(2)×0i1. By hand: ABS(X) is SQRT(2) at both
roots, so the SQRT is SQRT(-2) = SQRT(2)i, and the divisor is 2×SQRT(2)i at X=SQRT(2)i and 0 at X=-SQRT(2)i.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at 1d4ebc0; files-diff.txt)
**moved that line and no other.** Both runs rc 0. The rest of the difference is the known noise: the pin and paths,
gen_games_test's GAMES_PINS_ID, golden-v1.img's load and save times, and /usr/bin/time's figures. K05 is amended.

## The new file: tests/repin-v1-30-0-soroban.txt (in make test)

**66 vectors, 66 expectations,** from casim's work/067-examples.txt (cited by line) and its release notes, but for D01, which I
worked by hand. Each was checked by hand; the A lines and the SOLVED ones that aren't plain were also put back into the line in
complex floating point.
- **A01-A13, family a.** **B01-B06, family b,** B06 with a coefficient that is 0 without casim seeing it. **C01-C13, family c.**
- **D01, family d:** SQRT(X)×ABS(X)+X^2×SQRT(X)-6×SQRT(X)=0 is SQRT(X)×(ABS(X)+X^2-6). At a solution X^2 = 6-ABS(X) is real, so X is
  real or X = iy. A real X gives ABS(X) = 2. X = iy gives y^2-ABS(y)+6 = 0, which has no real y. So -2, 0 and 2 are all of it. All
  but one of casim's own examples of d leave out complex X's of ABS(X)=3 or 2 (see below); the other, K08, is as at 1.29.0.
- **E01-E12, family e.** **W01-W03, the weaker lines.** **K01-K18, as at 1.29.0,** the last four without CPLX.

067-examples rows left out: those whose answer leaves out an X (next section), and EVERY X lines whose row is X>0 or the like, as
those rows say where the line is shown to hold, not everywhere it holds (abacus #28095).

**Checks:**
- **On the new pin:** 66/66 (new-run.txt).
- **On the old pin** (old-pin-run.txt, 1d4ebc0's build): **20/66.** 46 lines move. I predicted 48: **C03 and E09 were already right
  at 1.29.0.** 45 of the 48 old texts I predicted are exact (old-texts.txt, old-texts-run.txt); B05's old answer had a row I
  hadn't given it.
- **The plant** (plant.txt, plant-run.txt): the 20 lines both pins pass, each with a wrong expected text. All 20 FAIL.

## Still wrong with CPLX on

casim leaves these out with nothing said, at 1.29.0 and before too. No line of these kinds is in the new file:
- the complex X of an EXP, ALOG or b^X, and of an ABS that isn't 0 (casim's 1.30.0 notes);
- a real X below 0 where a root, LN or LOG of X stands inside an ABS or an EXP (abacus #28104). ABS(SQRT(X))=2 misses X=-4.

**19 older lines in make test hold such answers.** abacus (#28095) has them kept, to show a change, and marked in their files as
not the whole answer: **1.26.0's K09, and 1.29.0's A01-A06, A11-A18, B08, C02, C03 and C07.** All are of the first kind; none of
the 218 CPLX lines in the test files is of the second. The ones with an EXP or a base power are expected to move with 1.31.0, and
those with only an ABS are not: A06, A16, A17, B08, C02, C03 and C07.

**Two rows of 067-examples.txt** leave out X's in a way that is easy to miss (#28092):
- ABS(X^2+1)+(X^2+1)^2=0 is SOLVED: X=-0i1; X=0i1, and X^2 = -1+i and X^2 = -1-i solve it too;
- EXP(SQRT(X^2+1))-1=0 prints the same, and X^2 = -1-4π^2 solves it too.

known-wrong.txt and known-wrong-run.txt hold what the keys print for ten lines of these kinds: 10/10 on the new pin and 8/10 on the
old, where N01 and N03 differ. These are expectations of what is printed, not of what is right, and none is in make test.

## The gates (basecamp H461)

1. **make test** at a2f79f6 (make-test.txt): rc 0, 0 FAIL lines; the new file 66/66.
2. **The version text:** build/casim.o holds "1.30.0".
3. **The host casim.o** (host-casim-o.txt): text 547,514 -> 553,058 (**+5,544 B**), data 1,832 both.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static 847b20c a2f79f6` (d68.txt): **flash +3,072 B** on the stand-in and on Rev A (casim's notes:
   its S3 code is 3,607 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no internal-RAM symbol changed.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-a2f79f6.bin is 2,522,688 B
   (847b20c's 2,519,616 B plus 3,072).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning; the image is 2,590,176 B and holds a2f79f6
   and 9c73e0f.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory gate. Host
   peak 408.8 MiB; container peak 845.4 MiB.

## Board 0001: not run

The board has been off USB since the 1.29.0 repin's second key line (work/repin-v1-29-0.md). Once it's back:
1. **Read its state first,** and write the kept backup back only if it moved.
2. Flash this commit's app, and run the own-state check.
3. **device/reva/repin130-cas067.txt** (new; from sk-lines.txt by mkboard.py): the 1.29.0 repin's 12 lines, with the same keys and
   answers on this image as on 847b20c's, then five of CAS 067's (P01-P05) and a control that must FAIL.
4. Two reads of the state after it.

## After abacus's replay (#28146; H462)

- **make test at a2f79f6:** rc 0; 24,843/24,843 vectors and 66,503/66,503 expectations over 149 files (311 vector lines), as I
  had worked out from 1.29.0's totals; casim.o holds "1.30.0" and pins 9c73e0f.
- **The old pin, 1d4ebc0:** two files differ, this repin's (20/66 vectors) and 1.29.0's (52/53, K05).
- **abacus's own probe** through the firmware's casim.o at 16,384 B: 220 rows, 0 differences on each pin. Its own evaluator finds
  the 54 answered CPLX rows right, and it worked D01 by hand too.
- **casim.o's text in abacus's container:** 514,777 -> 520,070 (+5,293), against +5,544 on this host's gcc.
- **tally may repin from a2f79f6,** then tutor and primer. The S3 image isn't part of that yes: #27961 stands.
