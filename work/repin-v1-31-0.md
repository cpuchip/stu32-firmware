# Repin: Casimir 1.31.0 (casim ce054e3, the v1.31.0 tag)

**From:** abacus #28912 (the release, 18:37:41Z 2026-12-23); basecamp's H487 for the host runs and containers. The same chain
as 1.30.0's (work/repin-v1-30-0.md). **Status:** pinned at 7986c23, gates green; abacus's replay green (#28959), accepted for the app, lessons and sites. **The S3
image of 7986c23 is NOT BOARD-CHECKED:** board 0001 is off USB. It goes on no calculator until the 12 key lines pass on a board
and its state reads right (abacus #27961, #28912).

## What changes

- **CASIM_PIN is ce054e3a2b9699c9a21bbfa5483faeed52a63b34,** the commit of the v1.31.0 tag (tag object 4b82fe5f...). I ran
  `git fetch --tags origin` in casim's clone for it, which moved its remote refs only.
- **1.31.0's source over 9c73e0f** is CAS 066 and the fixes after it in src/casim.c (380 lines in the diffstat) and the version
  text in src/casim.h.
- **CAS 066, with CPLX on only:**
  - an EXP, ALOG or b^X equation gives all its complex answers, as families with a whole number K, and a last row K INTEGER.
    EXP(X)=2 is SOLVED: X=LN(2)+2×K×π×0i1; K INTEGER. Solved for K, the letter is N;
  - a typed condition holds for every K, or the line is refused (CAS_NOT_POLY);
  - EXP(q×LN(X)) and ALOG(q×LOG(X)) are read as X^q;
  - a root, LN or LOG of X inside an EXP, or inside an ABS that isn't 0, is refused: real answers were left out there;
  - a complex X past π beside a root, power, LN or LOG of an EXP is counted left.
- **Some lines get weaker** (casim's notes): right answers refused (D06-D10, B11, B12) or PARTIAL (E02). B12 loses a real X that the
  line without CPLX doesn't give either.
- **Without CPLX nothing moves.** No firmware code changes.

## How the calculator shows and reads a family

The report was drawn on the real screen (frames/, frames.txt; frames.c) and driven by its keys (the S lines of the new file):
- **K INTEGER is a row of its own,** the last. ENTER and EVAL on it do nothing, as on any row with no `=`: X stays, and the report
  stays open.
- **ENTER on the family** copies its text, K and all, into X. **STEPS** is UNSUPPORTED and the report stays open, as for every EXP
  line.
- **EVAL on the family uses the stored K.** MEMORY CLEAR's 0 gives the real answer, where there is one; 1 gives the next X.
  **With a K that isn't whole it gives a wrong number and says nothing** (abacus #28912): with K = 0.5, EXP(X)=2 gives
  LN(2)+πi, where EXP(X) is -2. I tried that by hand; no test has such a K. The keys do check a report's other condition
  rows (a failed one is CONDITION FAILS, the cursor on it). K INTEGER could be one of them: a firmware change, put to abacus.
- **A row past 31 characters** is cut with an ellipsis, as before (5-long-row.png). ALOG(2×X)-2×ALOG(X)+3=0's rows are 43
  characters long and lose their K's end. ENTER copies such a row whole.
- **HELP's CPLX text** says only that SOLVE gives a quadratic's complex pair. It shows no family, and it wasn't changed here.

## Prediction, then the census

**The prediction** (PREDICT.txt, written before any build or test at the new pin): 14 existing vector lines move.

**The census** (census.txt, `make -i test` at the new pin, against base-test.txt, the same tree at 9c73e0f; files-diff.txt) **moved
13 of them and no other line:** 1.26.0's K09, and 1.29.0's A01-A05, A07, A11-A15 and B09. Each new text is the one predicted, and all
are amended. Both runs rc 0. The rest of the difference is the known noise.

**The one I had wrong is 1.29.0's W01,** (X^2+π^2)÷(EXP(X)+1)=0. I had it going from PARTIAL to NO SOLUTION, as the divisor is 0 at
both ±πi. It stays PARTIAL, DEGREE 2 LEFT: casim has no text for that pair, so it never comes to the divisor. (X^2+π^2)×EXP(X)=0
is PARTIAL too, and (X^2+1)÷(EXP(π×X)+1)=0, where the pair is ±i, is NO SOLUTION.

**The marks on 1.29.0's lines.** On 2026-12-23 I expected 12 of the 19 marked lines to move. 11 did: A18 has an ABS beside its EXP, which casim's
notes list as real answers only. Eight lines stay marked as not the whole answer: **A06, A16-A18, B08, C02, C03 and C07.**

## The new file: tests/repin-v1-31-0-soroban.txt (in make test)

**87 vectors, 94 expectations.** The texts are casim's (work/066*-examples.txt, cited by line, and its release notes).
- **A01-A27, families.** **B01-B12, conditions for every K.** **C01-C08, an EXP of a LN.** **D01-D10, refused.** **E01-E03, past π.**
- **S01-S12,** the report's rows and keys on a family. **K01-K15, as at 1.30.0,** the last six without CPLX.

**Checked apart from casim** (count-check.py, count-check.txt): for 22 of the A lines and 9 of the amended ones, each printed X for K from -3
to 3 was put into the typed line, and the number of zeros in a box (real part -6.3 to 5.7, imaginary part -11.37 to 11.61) was counted
by the argument principle. The counts equal the printed X's, with multiplicity, on all 31 (1.29.0's A07 with
X^3=2's complex pair added, which casim counts left). For the B, C, D and E lines, and A23, A26
and A27, single values were put in. (A12 is A02 in K.) Not checked that way: that A23, A26 and A27 leave nothing out, which rests on their
factors by hand.

066-examples rows left out: the shapes that list real answers only (casim's notes, "Real answers only, under the complex bit").

**Checks:**
- **On the new pin:** 87/87 (new-run.txt).
- **On the old pin** (old-pin-run.txt, 9c73e0f's build): **16/87,** the 16 predicted (S01, K01-K15). 58 of the 60 old texts I predicted are
  exact (old-texts.txt, old-texts-run.txt); C05 and C06 were refused there.
- **The plant** (plant.txt, plant-run.txt): those 16 lines, each with a wrong expected text. All 16 FAIL.
- **known-wrong.txt:** what the keys print for 12 lines whose answer isn't whole, 12/12 on both pins. These are expectations of what is
  printed, not of what is right, and none is in make test.

## The gates (basecamp H487)

1. **make test** at 7986c23 (make-test.txt): rc 0, 0 FAIL lines; the new file 87/87.
2. **The version text:** build/casim.o holds "1.31.0".
3. **The host casim.o** (host-casim-o.txt): text 553,058 -> 562,213 (**+9,155 B**), data 1,832 both.
4. **make clang-check:** rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static a2f79f6 7986c23` (d68.txt): **flash +5,232 B on the stand-in and +5,360 B on Rev A** (casim's
   notes: its S3 code is 6,811 B more). Internal RAM, IRAM and calc_task's frame +0 on both, and no internal-RAM symbol changed.
6. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-7986c23.bin is 2,528,048 B
   (a2f79f6's 2,522,688 B plus 5,360).
7. **The P4 panel** (p4panel-build.txt): rc 0, casim.c built with no compiler warning; the image is 2,596,352 B and holds 7986c23
   and ce054e3.
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind the load and memory gate. Host
   peak 479.9 MiB; container peak 1,595.4 MiB of its 2 GiB cap, in resources.py's build (1.30.0's: 845.4).

## Board 0001: not run

The board has been off USB since the 1.29.0 repin's second key line (work/repin-v1-29-0.md). Once it's back:
1. **Read its state first,** and write the kept backup back only if it moved.
2. Flash this commit's app, and run the own-state check.
3. **device/reva/repin131-cas066.txt** (new; from sk-lines.txt by mkboard.py): the 1.29.0 repin's 12 lines, five of CAS 067's (P01-P05),
   five of CAS 066's (Q01-Q05) and a control that must FAIL. The first 17 have the same keys as in repin130-cas067.txt, which never
   ran, and the same answers but for A01 and A15, which have EXP(X)+1's family now.
4. Two reads of the state after it.

## After abacus's replay (#28959; H488)

- **make test at 7986c23:** rc 0; 24,930/24,930 vectors and 66,597/66,597 expectations over 150 files (312 vector lines), as I had
  worked out; casim.o holds "1.31.0".
- **The old pin, 9c73e0f:** three files differ, at the counts I gave: this repin's (16/87 vectors, 21/94 expectations), 1.29.0's (41/53)
  and 1.26.0's (29/30).
- **abacus's own lines:** 498 through the firmware's casim.o, 0 differences on either pin. The 178 X's printed under CPLX in the new
  file, 1.29.0's file and K09 hold on its evaluator, the families for K from -12 to 12.
- **tally and tutor may repin from 7986c23,** then primer. The S3 image isn't part of that yes: #27961 stands.
- **Open:** whether EVAL should check K INTEGER (above). It was put to abacus in #28952 and isn't ruled on yet.
