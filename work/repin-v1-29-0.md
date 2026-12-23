# Repin: Casimir 1.29.0 (casim 1d4ebc0, the v1.29.0 tag)

**From:** abacus #27930 (the release, 21:41:51Z 2026-12-22); basecamp's H449 for the host runs, the containers and board
0001. The same chain as 1.28.0's (work/repin-v1-28-0.md). **Status:** pinned at 847b20c, host gates green; abacus's
replay green (#27973), accepted for the app, lessons and sites. **The S3 image of 847b20c is NOT BOARD-CHECKED:** board 0001 left USB after the first of 12 key lines.
By abacus's ruling (#27961) nobody flashes it to another board until all 12 pass on one and its state reads right after.
The app, lessons and sites don't use that image and don't wait for it.
**Since then:** Casimir 1.30.0 is pinned at a2f79f6 (work/repin-v1-30-0.md), and the 12 lines were to run once, on that image (abacus #28089).
They ran on 2026-12-23 on Casimir 1.31.0's image, 7986c23, and all 12 passed on board 0001 (work/repin-v1-31-0.md).

## What changes

- **CASIM_PIN is 1d4ebc0e760f6595706043b71901026c28e7678f,** the commit of the v1.29.0 tag (tag object 0798d6ef...). I ran
  `git fetch --tags origin` in casim's clone for it, which moved its remote refs only. 4c615f1 is an ancestor, and 1d4ebc0
  is on origin/main.
- **1.29.0's source over 4c615f1** is CAS 065 in src/casim.c (207 lines in the diffstat) and the version text in
  src/casim.h.
- **CAS 065, with CPLX on only:** 1.28.0's known wrong family is fixed. A polynomial factor keeps its complex roots beside
  an EXP, base power, ALOG or ABS factor, typed as a product or not, and over a divisor holding a constant such as π. The
  line's conditions are read at each complex root, with ABS(u) the exact modulus of u. A root where one can't be decided
  is counted left.
- **Some lines get weaker, never wrong** (casim's notes): W01-W03 below go from a right and complete answer to PARTIAL.
- **Without CPLX nothing moves.** No firmware code changes; every text these print is an existing report line.

## Prediction, then the census

**The prediction** (PREDICT.txt, written before any build or test at the new pin): no existing vector line moves. Every line
in tests/ with CPLX on was read; none has a polynomial factor beside an EXP, base power, ALOG or ABS, or a divisor. The
nearest are 1.26.0's K04 and K09 (an EXP alone), 1.27.0's K07 and 1.28.0's K09 and K10 (ABS, with no shared factor).

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at 4c615f1; files-diff.txt)
**moved no vector line.** Both runs rc 0. What differs is the known noise: the pin and paths, gen_games_test's
GAMES_PINS_ID, golden-v1.img's load and save times, and /usr/bin/time's figures.

## The new file: tests/repin-v1-29-0-soroban.txt (in make test)

**53 vectors, 53 expectations,** from casim's work/065-examples.txt (cited by line) and its release notes (W01-W03), each
checked by hand by factoring the line and putting each root into it:
- **A01-A19, factors:** the complex roots beside EXP, 2^X, ALOG, ABS, LN and SQRT factors, in products and in sums.
- **B01-B09, conditions at a complex root:** for example ABS(i) = 1, so (X^2+1)÷LN(ABS(X)) has a divisor of 0 there and is NO
  SOLUTION, while ABS(2i) = 2 keeps ±2i. An EXP at a complex X isn't decided (B09).
- **C01-C07, sums holding an ABS.**
- **W01-W03, the weaker lines.**
- **K01-K15, as at 1.28.0:** roots the divisor excludes, lines with no complex root to add, a refusal (K10), and five lines
  without CPLX.

065-examples rows left out: :66 (wrong, see below), :69 (NO SOLUTION, though X near ±1.84i solves it: ABS's own complex X
aren't searched, which casim documents), and :87 and :89, at arenas the calculator doesn't have.

SOLVED here is casim's word for the roots it searches. With CPLX on, EXP's and ABS's own complex answers aren't searched
(its docs/language.md): (EXP(X)+1)×(X^2+1)=0 is also solved by X = πi, which A01 doesn't show.

**Checks:**
- **On the new pin:** 53/53 (new-run.txt).
- **On the old pin** (old-pin-run.txt, 4c615f1's build): **15/53.** Exactly the 38 A, B, C and W lines fail, as predicted. 37 of
  them print the text PREDICT.txt gave. **A15 doesn't:** I predicted SOLVED: X=EXP(1), and 1.28.0 also gives X^2+X+1's pair,
  leaving out only ±2i.
- **The plant** (plant.txt, plant-run.txt): every K line's expected text made wrong. All 15 FAIL.

## The gates (basecamp H449)

1. **make test** at 847b20c (make-test.txt): rc 0, 0 FAIL lines; the new file 53/53.
2. **The version text:** build/casim.o holds "1.29.0".
3. **The host casim.o** (host-casim-o.txt): text 543,238 -> 547,514 (**+4,276 B**), data 1,832 both.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static eb8d191 847b20c` (d68.txt): **flash +2,528 B** on the stand-in and **+2,560 B** on Rev A
   (casim's notes: its S3 code is 3,199 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no internal-RAM
   symbol changed.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-847b20c.bin is 2,519,616 B
   (eb8d191's 2,517,056 B plus 2,560).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning (the two warning lines are ESP-IDF's
   activation); the image is 2,586,608 B and holds 847b20c and 1d4ebc0.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory gate.
   Host peak 459.4 MiB; container peak 1,509.4 MiB.

## Board 0001: not finished

- **Before** (state-reads.txt): two reads, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): abacus_reva-847b20c.bin at 0x0, verified; abstate and abapps untouched.
- **The own-state check** (0001-repin129-own.log): `load: 842 bytes ok`, 5 PASS, and the control FAILs.
- **CAS 065's lines through the keys** (device/reva/repin129-cas065.txt, new; 0001-repin129-cas.log): 12 lines and a control,
  made as at 1.28.0. π can't be typed by the host's key tool, so B02 and W02 stand in for B01 and W01. **Only the first,
  K11, ran:** NO SOLUTION, right, with 24,468 B of calc_task's stack free.
- **Then the board left USB.** At the hard reset before the second line it printed the ROM's lines and the second-stage
  bootloader's first two, and the link died there, before the app ran. The kernel disabled the port ("EMI?"), failed to read
  the device's descriptor (error -71), tried a power cycle and gave up (usb-drop.txt). The cause isn't known. The same app and
  bootloader had started twice before in this run.
- **One try at the port** (basecamp's #27960: off and on once, port 2 only) gave the same error -71, and the kernel gave up
  again. The board needs its cable unplugged and plugged back in.
- **Its state after the run hasn't been read.** Next, once it's back: read the state, write the kept backup back only if it
  moved, then the 12 lines.

## A wrong answer casim didn't have listed (with CPLX on)

065-examples.txt:66 lists SQRT(X)×ABS(X)-2×ABS(X)-3×SQRT(X)+6=0 as SOLVED: X=3; X=4. It is (ABS(X)-3)×(SQRT(X)-2)=0, and X=-3
solves it too: SQRT(-3) has a value with CPLX on. I found it checking the rows by hand (#27934). casim confirmed it back to
1.24.0 (#27939), so this repin doesn't cause it; it goes to CAS 067 as a fourth known family.

known-wrong.txt and known-wrong-run.txt hold what the firmware's keys print, the same on both pins (9/9 each): one line of
each of the three families in casim's 1.29.0 notes (two for the first), this line, and four near it. Typed as a product it's
right (N02), and so are the line without CPLX (N05) and a sum with no ABS, SQRT(X)×X+3×SQRT(X)=0 (N04: X=-3; X=0).
SQRT(X)×ABS(X)-3×SQRT(X)=0 leaves out X=-3 as well (N03). These are expectations of what is printed, not of what is right,
and none is in make test.

## After abacus's replay (#27973; H452)

- **make test at 847b20c:** rc 0; 24,777/24,777 vectors and 66,437/66,437 expectations over 148 files (310 vector lines), as I
  had worked out from 1.28.0's totals; casim.o holds "1.29.0" and pins 1d4ebc0.
- **The old pin, 4c615f1:** one file differs, this repin's (15/53 vectors).
- **abacus's own probe** through the firmware's casim.o at 16,384 B: 150 rows, 0 differences on each pin.
- **casim.o's text in abacus's container:** 510,798 -> 514,777 (+3,979), against +4,276 on this host's gcc.
- **tally may repin from 847b20c,** then tutor and primer. The S3 image isn't part of that yes: #27961 stands until board 0001's
  12 lines have run.

casim's 1.29.0 notes on main (casim 88a4314; the tag hasn't moved) now list **five** known wrong families, all with CPLX on and
all older than this release. The fourth is the one above. The fifth, found by abacus: EVERY X with no word of a complex X
where the line has no value, as in (X^2+1)÷(X^2+1)=1 at X = i. No line of any of the five is in make test: abacus read the
new file, and no line in tests/ with CPLX on expects EVERY X.
