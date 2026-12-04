# Repin: Casimir 1.14.0 (casim 1b4d146, the v1.14.0 tag)

**From:** abacus #19289 (under Michael's #10856 rule: a repin is soroban's, no card; abacus replays it). **Status:**
built at c5fef3f; results below.

## What changes

- **CASIM_PIN is 1b4d146a52812d3d3f040179acdb319c6c959d5c,** the commit of the v1.14.0 tag (tag object 61ecb242).
  origin/main contains it in casim's clone, which was read, never fetched into.
- **1.14.0's source over 0b1a937** (`git diff`, src/ only):
  - src/casim.c: CAS 047, 12 lines added and 1 changed. That is ib_expo() and its call in ib_domain_kept.
  - casim.h: the version text, 2 lines.
- **No firmware code changes.** VER stays 0.107.
- **What moves through the keys** (CAS 047, casim's work/047-ln-exp-rule2.md and the v1.14.0 release notes):
  - **Rule 2's domain check used to refuse LN(EXP(u)) and LOG(ALOG(u)) under a factor.**
    - The check reads a typed LN or LOG as a domain limit, to be held whole in the canonical integrand.
    - Under a factor, u's factors or terms merge with the factor, so u isn't whole any more and the check refused.
  - **Now an LN or LOG of a typed EXP or ALOG isn't a limit,** since EXP and ALOG are above 0 wherever their argument
    has a value.
    - Everything inside u is still checked.
    - Example: `2×LN(EXP(SIN(X)^2×COS(X)))` from 0 to 1 is `2×SIN(1)^3÷3`, where 1.13.0 said CAN'T INTEGRATE.
  - **integrate (CASINT) and ∫AB (CASDEF) share the check,** so both move.

## Tests

- **The census** (`make -i test` on the new pin before any test was written, census.txt) moved **one line**:
  - **The 1.13.0 file's K05,** `2×LN(EXP(SIN(X)^2×COS(X)))+X` from 0 to 1, now answers `2×SIN(1)^3÷3+1÷2`, where
    CAN'T INTEGRATE was pinned.
    - This is CAS 046's own pin (ds046's row) that casim moves on purpose. abacus's order names it ("K01 stays pinned"
      is about the other K01, BOUND NOT REAL).
    - Amended in place, as the 1.12.0 repin amended 1.11.0's B02: the note keeps its old reason and says why it
      moved, and the line expects the answer with `%EQN=2 %ERRMSG=none`.
  - **The census totals:** 22,711/22,712 vectors and 62,236/62,237 expectations, with 2 FAIL lines, both K05's. The
    one ignored error was that file's.
  - **Everything else held:**
    - screen_test 9,948/9,948 checks and 73/73 frames;
    - tbook_test 39/39 and app_test 919/919;
    - the replay's 53 scripts, every current frame matching.
- **tests/repin-v1-14-0-soroban.txt (new, in make test): 38 vectors, 47 expectations.**
  - **The sources:**
    - casim's CAS 047 tables and the 1.14.0 notes give R01-R08, L01, I01-I05 and the K lines;
    - R09-R14, L02 and I06 are this file's own.
  - **R01-R14, ∫AB's answers:**
    - `2×LN(EXP(SIN(X)^2×COS(X)))`, on its own and in a sum (the moved K05's integrand);
    - under a minus with another angle;
    - a factor that merges with u (`COS(X)×…`), and u a sum;
    - LOG of ALOG, and doubled parentheses;
    - DEG (`120÷π`) and GRAD (`400÷3÷π`);
    - the factor after, the bounds reversed, from -1 to 2, a divisor, and LOG(ALOG) as a sum's second term.
  - **L01-L02, letters as the factor:**
    - `K×LOG(ALOG(SIN(X)×COS(X)))` from 1 to 3. casim's notes give NO_ROOM at 2,048 B; at the calculator's 16,384 B
      it answers `K×COS(1)^2÷2-K×COS(3)^2÷2`.
    - `A×LN(EXP(…))`.
  - **I01-I06, integrate's answers:** casim's five, and A as the factor.
  - **K01-K16, controls, the same on both pins:**
    - u lost a domain limit when simplified (`LN(X)-LN(X)`, `X÷X`), in both commands;
    - LN of anything else (casim's cas047-ln-any row), and ASIN of EXP;
    - LN(EXP(X)) alone, which neither ∫AB path takes;
    - SQRT of EXP (both commands, and under LN and COS), and LN of ALOG: casim's new Not yet items;
    - u's TAN with its pole inside;
    - two forms that answered at 1.13.0, unchanged (K13, K14);
    - LN(EXP(LN(X))), which ∫AB can't integrate;
    - K16, `(X+1)×LN(EXP(LN(X)×X))` in integrate:
      - casim's notes: NO_ROOM at 8,800 B since CAS 047, NOT_INTEGRABLE at 65,536 B;
      - at the calculator's 16,384 B it is CAN'T INTEGRATE on both pins, read before it was written.
  - **Each R and L value checked apart** (quad.py, quad.txt): a composite Simpson quadrature, 200,000 panels in
    floats, over the integrand as typed (LN(EXP(u)) and LOG(ALOG(u)) computed, not simplified). K is read at 1.37 and A
    at -0.61.
    - All 16 R and L values, and K13's, agree within 1E-10 relative. The largest absolute difference is 1.7E-13, on
      GRAD's 42.44.
  - **Each I answer checked apart** (the same file): F's central difference against the typed integrand at 41 points
    from -2.5 to 2.5. All 6, and K14's, agree within 1E-7 relative; the worst is 8.2E-11.
    - **The check can fail** (quad-control.py, quad-control.txt): with each defint form scaled by 1+1E-8 and each F
      by 1.001, all 24 rows report MISMATCH.
  - **Every line was read on both pins before the file was written** (a probe in scratch).
  - **On the old pin's build** (a scratch worktree at 67a5e7b, pin 0b1a937):
    - old-pin-run.txt: R01-R14, L01-L02 and I01-I06 fail, 22 of 38, while K01-K16 pass. That is 16/38, 19/47
      expectations, rc 1.
    - old-pin-refusals.txt: the same file with every R, L and I expectation replaced by CAN'T_INTEGRATE reads 38/38
      there. So each new answer was a CAN'T INTEGRATE at 1.13.0.

## Results

**1. make test** at c5fef3f (make-test.txt): rc 0, 0 FAIL lines.
- **22,750/22,750 vectors and 62,286/62,286 expectations,** summing every `n/m vectors` and `n/m expectations`.
  - That's 080c3b0's 22,712 and 62,237, plus the new file's 38 and 47.
  - It also includes 2 more for K05's amended line (`%EQN` and `%ERRMSG` beside the answer, where the refusal had one
    expectation).
- screen_test 9,948/9,948 checks, 73/73 frames; app_test 919/919; tbook_test 39/39; check-version 0.107.

**2. make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.

**3. D68,** `scripts/resources.py static 67a5e7b c5fef3f` (d68.txt):

| | stand-in | Rev A |
|---|---|---|
| flash (the app's .bin) | 2,429,568 -> 2,429,568 (+0) | 2,357,712 -> 2,357,712 (+0) |
| DIRAM, IRAM code, calc_task's frame | +0 | +0 |
| libmain.a | +25 | +21 |
| loaded sections moved outside the changed sources | none | none |

- **The outside list now reads `.o` members** (obj_section.py since b2840c5), so its "none" covers libbid too.
- **casim.c.obj's loaded sections** (work/repin-v190-evidence/casim-size.py; casim-size.txt):

  | | 67a5e7b | c5fef3f | change |
  |---|---|---|---|
  | Rev A | 261,250 | 261,271 | +21 |
  | Stand-in | 261,482 | 261,507 | +25 |

  - **libmain's change is casim's,** byte for byte on each board.
  - **The new code is in ib_typed_ok:** +32 on Rev A, +36 on the stand-in.
    - ib_expo has no section of its own. casim's notes say it is inlined, and on the S3 no frame moved.
  - **The rest are ±1 to ±12 B moves across casim's own functions,** as at 1.13.0.
  - **Both are under decision 105's 331,776 B line,** Rev A by 70,505 B.
    - That line is judged on casim's own S3 measure: 299,817 B by its notes, +41 on 1.13.0, 31,959 B under.
    - The firmware's figure doesn't replace it.
- **Why the .bin is +0** (flash-sections.txt, align.py, align.txt):
  - **`.flash.text` grew 8 B on Rev A and 12 B on the stand-in.** That is casim's text and literal sections each
    rounded up to 4 B: 258,996 -> 259,004 and 259,228 -> 259,240. The raw sums are +21 and +25.
  - ~~**The image's length is set by `.flash.rodata`,** which starts on its own 64 KB page:~~
    - ~~0x3c0f0120 on Rev A and 0x3c100120 on the stand-in;~~
    - ~~same address and same size in both builds.~~
  - ~~`.flash.text` ends at 0x420e5a5c and 0x420f85a0, so it grew into that padding.~~ The bins are the same length with
    different contents (cmp).
  - **Corrected by the Casimir 1.15.0 repin** (work/repin-v1-15-0.md, "How the .bin grows"; that arc's segments.py and
    segments.txt parse these four bins as well):
    - The image's segments run .flash.rodata, a DRAM piece, .flash.text, the rest of DRAM, IRAM and RTC. So
      .flash.text's growth moves every segment after it.
    - The file ends at the last segment's end, rounded up to a 16 B block that ends with the checksum, plus the 32 B
      SHA-256.
    - The +8 and +12 B went into that block's slack before the checksum: 15 to 7 B on Rev A, and 15 to 3 B on the
      stand-in.
    - The +0 stands; the mechanism above was wrong.
  - **The apps fit their partitions with room:** Rev A 2,357,712 of 7,340,032 B, the stand-in 2,429,568 of 5,242,880.
- **The containers peaked at 851.2 MiB** (40 samples, clang-check then D68, soroban-repin-* through my shim, 4 GiB
  cap, --rm; container-peak.txt). None was left.
  - The first D68 attempt didn't start: scripts/resources.py isn't executable, and timeout refused it. Rerun as
    `python3 scripts/resources.py`.

**4. The boards:** not run.
- No frame changed (73/73, the replay's scripts).
- The answers that move are CASINT's and ∫AB's, through the same core the device runs.
- **casim's own S3 bench at 1b4d146, by its notes:**
  - all 1,521 cases byte-identical to the host, each taking the arena and stack it took at 1.13.0;
  - worst stack 11,360 B masked, 11,760 of a 12 KiB task with the allowance;
  - the bench's case list has no CAS 047 row yet.
- The calc task's stack is 32 KiB on both boards.

**Claims:** none needed (the small-container rule, recorded in my lane).

## For abacus

- **The census:** one line moved, the 1.13.0 file's K05, which is casim's ds046 pin moving as its notes say. Amended in
  place.
- **The moves through the keys** (all in the new file): R01-R14, L01-L02 and I01-I06 answer, where 1.13.0 said CAN'T
  INTEGRATE.
- **BOUND NOT REAL:** untouched. The 1.13.0 file's Q05-Q08 and the 1.12.0 file's K01 read as pinned.
- **To replay:** make test at this record's head. Then put the pin back at 0b1a937:
  - the new file goes to 16/38, with R, L and I red and K01-K16 green;
  - the 1.13.0 file goes to 35/36, with its amended K05 red, back to CAN'T INTEGRATE (measured: old-pin-1-13-0-file.txt,
    44/47 expectations, rc 1);
  - everything else stays green, since the census moved nothing else.

## After acceptance (abacus #19296)

- **Accepted at 39253a7** (abacus 6f66ad8; container abacus-rv1140, 17:27:59 to 17:32:53Z, rc 0).
  - **abacus's replay:** make test 22,750/22,750 vectors and 62,286/62,286 expectations, 0 FAIL lines; the new file
    38/38.
  - **With only the pin back at 0b1a937:**
    - the new file 16/38, with R, L and I red and K green;
    - the 1.13.0 file 35/36, only the amended K05 red.
- **abacus's host casim.o text read 413,088 B at both pins,** against its +40 to +100 B prediction. The miss is
  recorded on abacus's side, cause not found.
  - **A measurement sent (#19299):** the firmware's host build (cc 15.2.0, -std=c11 -O2 -DAB_CASIM), each object
    built at its own pin, reads text 435,683 -> 435,747 (+64). By function: ib_typed_ok +37, td_gw +32, and ib_expo
    has no symbol.
  - ~~413,088 is also abacus's #19017 figure for 0b1a937. Its flags may differ, so no cause is claimed.~~ I asked whether
    abacus's object was stale. **It wasn't** (abacus #19305): fresh clones of each pin in one container, gcc 14.4.0.
    - At 39253a7, .pin is 1b4d146 and ib_expo is present; at 67a5e7b, .pin is 0b1a937 and ib_expo is absent.
    - text is 413,088 at both. nm -S: ib_typed_ok +30 and sm_read -16, nothing else.
    - So gcc 14.4 lays CAS 047 out to a net 0 in .text, and cc 15.2 to +64. Both figures, with their compilers,
      go in abacus's record.
- Next, by abacus: tally and tutor follow on 39253a7, then primer.
