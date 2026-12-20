# Repin: Casimir 1.25.0 (casim c0d12c8, the v1.25.0 tag)

**From:** abacus #26181 (the release, 01:58:12Z 2026-12-20); basecamp's H349 for the host runs and containers. The same
chain as 1.24.0's (work/repin-v1-24-0.md): the prediction, the pin, the census, a test file, the gates, the board, then
abacus's replay. **Status:** pinned at ad51388 (pushed); board 0001 on ad51388 with its own state; abacus's replay green (#26214).

## What changes

- **CASIM_PIN is c0d12c8edca45e06a69c04d4651221ab5459c039,** the commit of the v1.25.0 tag (tag object de63ab47...,
  read back as `git rev-parse v1.25.0`). I ran `git fetch --tags origin` in casim's clone for the tag and the commit,
  which moved its remote refs only, as at 1.24.0. c990569 and 99a94c9 are both ancestors of c0d12c8.
- **1.25.0's source over c990569:** src/casim.c, 14 lines changed, and src/casim.h, the version text alone. The rest is
  casim's tests, scripts, CI and records.
- **CAS 060:** a solve line that 1.24.0 left `PARTIAL, DEGREE n LEFT` answers where the polynomial solve already holds
  has even degree 4 or more and no real root (CAS 059's exact count), with the complex bit off and not for a relation.
  Plain solve prints NO REAL ROOTS, or SOLVED, n CPLX with the roots it found; a LN or LOG line and an exponential's
  P(t) print NO SOLUTION. The same count reaches a 4x4's EIGENVALUES and EIGENVECTORS, and integrate's check of a
  cancelled factor, so some integrals that were NOT_INTEGRABLE answer. No text, form or status is new.
- **tw_read (99a94c9):** the loop the P4's riscv gcc 14.2 misread now sits inside the block that sets its buffers. So the
  P4-only `-Wno-error=maybe-uninitialized` on casim.c (ec0dc23, T404) is dropped, as abacus asked; casim's CI now
  compiles casim for the P4 at -Werror with a planted control.
- **No firmware code changes.** NO REAL ROOTS, SOLVED with a CPLX count and NO SOLUTION are all existing report lines.
- **A tension, kept as before:** for a rootless polynomial of degree 4 or more, the firmware's NO REAL ROOTS line still
  carries its hint "CAS3 CPLX ON" (unit 076), though CPLX on leaves the same line PARTIAL (casim's rule 6). 1.17.0's
  H01/H02 (X^4+X^2+2) already showed this pair, under casim's ruling then. K01 here pins the PARTIAL side.

## Prediction, then the census

**The prediction** (PREDICT.txt, written 02:00:19Z before any build or test at the new pin) named exactly two moves:
1.17.0's U03 (X^4+X^3+X^2+X+1) and 1.24.0's Y15 (X^4+X+1), each CPLX off with no real root, from PARTIAL to NO REAL
ROOTS with the firmware's hint. It also said tbook_test's corpus line might move (44 corpus lines change), and that
nothing else would: every other PARTIAL in the vectors is odd, has real roots, runs under CPLX, or is a root line
casim's notes carry; no CAN'T INTEGRATE line has a cancelled factor of degree 4 or more without a real root.

**The census** (census.txt: `make -i test` at the new pin, against base-test.txt, the same tree at c990569;
files-diff.txt) **moved exactly U03 and Y15,** each to `NO_REAL_ROOTS._CAS3_CPLX_ON`. The tbook, glyph, help and
screen lines are identical on both pins, so the corpus line didn't move. Both lines are amended in place, each saying
so.

## The new file: tests/repin-v1-25-0-soroban.txt (in make test)

**26 vectors, 32 expectations,** through the CAS and matrix keys. Each expected text is casim's work/060-examples.txt,
cited by line, or its release notes (Z17-Z19).

- **Z01-Z06, NO REAL ROOTS** (with the firmware's CAS3 CPLX hint), each checked by hand to have no real root:
  - Z01, X^4+X+1 = (X^2-1/2)^2 + (X+1/2)^2 + 1/2 > 0. Z02, X^4-X+1, is Z01 at -X.
  - Z03, X^3+1÷X=-1: X can't be 0, and times X it is Z01.
  - Z04, X^6+X+1: for X ≥ -1 both X^6 and X+1 are at least 0 and not both 0; for X < -1, X^6 > -X > -X-1.
  - Z05, (X^4+X+1)×(X^4+3): both factors are positive.
  - Z06, 8648640×X^12+X^11+X+8648640: for |X| ≤ 1, 8648640 > 2 ≥ |X^11+X|; past 1, X^12 > |X|^11 ≥ |X|.
  - Z01 also pins the cursor's row.
- **Z07-Z10, SOLVED with a CPLX count:** the real roots are the other factors' (1, 1 twice, ±SQRT(2)), and the count
  is X^4+X+1's 4 non-real roots, 8 when squared, as CAS 028 counts them.
- **Z11-Z15, NO SOLUTION:**
  - Z11 and Z12: LN(X^4+1)=LN(X) (and LOG) needs X > 0 and X^4-X+1 = 0, which is Z02.
  - Z13 and Z14: t = e^X (or 2^X) is positive, and t^4+t+1 > 0 there.
  - Z15, EXP(3×X)+8×EXP(-X)=1: t^4-t+8 = 0 with t > 0; for t ≤ 1 it is at least 7, and past 1, t^4 > t.
  - Z11 also pins the row.
- **Z16:** Z11's steps are still UNSUPPORTED (casim's BAD_ARG), the report open, as CAS 059's Y10.
- **Z17-Z18:** the companion matrix of X^4+X+1 (its characteristic polynomial, as 1.24.0 printed it): EIGEN is NO
  REAL ROOTS with MATRIX3's hint, as a 2x2's; EIGVC shows page 1 only, as 107's L09.
- **Z19:** ∫ of ((X^4+X+1)×X)÷((X^4+X+1)×(X^2+1)) is LN(X^2+1)÷2. The cancelled factor has no real root, so the
  integrand is X÷(X^2+1) at every real X, and the answer's derivative is that.
- **K01-K07, as at 1.24.0:** CPLX on (K01-K03, so the count is off), a quartic with real roots (K04), P(t)'s real roots
  all below 0 at the calculator's 16,384 B (K05), a root beside a rootless rest on the exponential path (K06), and a
  kernel t = LN(X) (K07). The last three are casim's "Not yet".

**Checks:**
- **On the new pin:** 26/26 and 32/32 (new-run.txt).
- **On the old pin** (old-pin-run.txt, the old worktree's build at c990569): **7/26, 10/32.** Exactly Z01-Z19 fail,
  each with the text casim's notes say 1.24.0 printed (PARTIAL, DEGREE n LEFT, the 4x4's polynomial, CAN'T
  INTEGRATE).
- **The plant** (plant.txt, plant-run.txt): each K line's DEGREE_4 changed to DEGREE_5, run on the new pin: K01-K07 all
  FAIL, 7 of 7 caught, so the both-pins lines are checked.

## The gates (basecamp H349)

1. **make test** at ad51388 (make-test.txt): rc 0, 0 FAIL lines; the new file 26/26.
2. **The version text:** build/casim.o holds "1.25.0".
3. **The host casim.o** (Makefile's rule on each pin's src from `git archive`; host-casim-o.txt): text 531,653 ->
   531,880 (**+227 B**), data 1,832 both. The old figure is 1.24.0's new one, and the new object's size equals
   build/casim.o's.
4. **make clang-check** (clang-check.txt): rc 0, 81 files, 0 failing, the control refused.
5. **D68,** `scripts/resources.py static be4a4b7 ad51388` (d68.txt):
   - **flash +128 B** on the stand-in (2,513,040 -> 2,513,168) and on Rev A (2,443,616 -> 2,443,744);
   - internal RAM, IRAM and calc_task's frame +0 on both; no internal-RAM symbol changed.
   - **Every other move is relaxation** (relax.txt, 1.24.0's relax-all.py over every loaded section outside
     casim.c.obj): on the stand-in 10 of 3,852 moved in size and 0 before relaxing; on Rev A 0 of 3,746.
6. **The package** (package.txt, package-check.txt): device/reva/package.sh ad51388, rc 0, SHA256SUMS 11 of 11 OK; the
   image abacus_reva-ad51388.bin is 2,509,280 B (1.24.0's was 2,509,152).
7. **The P4 panel without the exception** (p4panel-build.txt): device/p4panel/build.sh at ad51388, rc 0. casim.c is
   compiled at -Werror=all with -Werror=frame-larger-than=1024 and no -Wno-error (read from the build's
   compile_commands.json), and the build prints no compiler warning. The image (2,575,520 B) holds "ad51388" and
   c0d12c8. At 08499c8, with 1.24.0's tw_read, the same build stopped on it (work/t404-p4-panel.md).
8. **Times and peaks** (container-times.txt, container-peak.txt): one run at a time, each behind a loop that waited for
   load under 24 and at least 8 GiB available. Host peak 478.7 MiB (the census); container peak 1,054.7 MiB.

## Board 0001 (basecamp H351, and its addition)

- **The state before** (state-reads.txt): read twice, both dc7aa8e7..., the kept backup's hash.
- **The app** (app-flash.txt): device/reva/state.sh app with abacus_reva-ad51388.bin, 2,509,280 B at 0x0, verified;
  abstate and abapps untouched.
- **The own-state check** (device/reva/t396-own.txt; 0001-repin125-own.log): `ver=0.115 core=ad51388`, `load: 842
  bytes ok`, X=254, stack-free 27,964 B at boot. 5 PASS, and the control FAILs.
- **CAS 060's lines through the keys** (device/reva/repin125-cas060.txt, new; 0001-repin125-cas060.log), each from a
  hard reset that loads 0001's own state, with no WIPE. The keys are tests/stackkeys.c's `cas s TEXT`; a scratch copy
  that prints the report (one added line) gave each answer on the host first (sk-lines.txt). The dump also names
  casim c0d12c8.

| line | rep= | calc_task stack-free |
|---|---|---:|
| boot (0001's own state) | | 27,964 B |
| Z06, 8648640×X^12+X^11+X+8648640=0 (1.24.0: PARTIAL, DEGREE 12 LEFT) | NO REAL ROOTS. CAS3 CPLX ON | 25,276 B |
| Z08, (X-1)×(X^4+X+1)^2=0 (1.24.0: PARTIAL, DEGREE 8 LEFT: X=1) | SOLVED, 8 CPLX: X=1 | 25,168 B |
| Z13, EXP(4×X)+EXP(X)+1=0, eq_kern's count | NO SOLUTION | 25,100 B |
| Z11, LN(X^4+1)-LN(X)=0, eq_tower's count | NO SOLUTION | 25,100 B |

  - **Every answer is right, and the control FAILs.** Z08's status row reads `SOLVED, 8 CPLX ROOTS NOT SHOWN`, unit
    079's form.
  - All four are above T407's lowest on this board (21,804 B) and far above the 8,188 B floor. The run doesn't time
    the lines.
- **The state after was NOT dc7aa8e7** (f07e8495...). 886 bytes differed, all at 0x1000-0x1399 of the span: abstate's
  second slot, all FF before, now held a new state image whose equation list ended with Z11's line.
  - **The cause:** the app saves a changed state after 30 s without a key (firmware/app.h APP_QUIET_MS, app.c's
    APP_SAVE). Each line stores its equation, which is a change. The run ended at 02:31:08Z and the after-read's
    reset came past the 30 s, so the app saved first. 1.24.0's same check passed, so its after-read must have come
    sooner (not measured then). The firmware is right; this file's old premise, "a line from reset saves nothing", was a premise about
    timing.
  - **I stopped there** (H351 allowed the app partition only) and asked basecamp, who granted putting the state back.
  - **The restore** (write-back.txt): before1's hash checked first (dc7aa8e7), then `state.sh write` of it at
    0x710000, verified, reset; then read twice, **both dc7aa8e7.**
- **0001 is left on ad51388 with its own state.**

## For the next repin: the state check after a key script is a restore step

basecamp's ruling (#26204, #26207): the after-check can't depend on timing. A reset "inside 30 s" is still timing: a
slow line, a stalled port or a new APP_QUIET_MS breaks it. So after any key script on a board:
1. read the state; if it equals the before-read, done;
2. if not, check the before-read file's hash, `state.sh write` it back, and read twice more, each equal to it.

That step is proven on 0001 by this run (dc7aa8e7 -> f07e8495 -> written back -> dc7aa8e7 twice). It is in
device/reva/t396-own.txt's notes and repin125-cas060.txt's header, and the plan for the next board claim names the
write-back as a step, so the grant covers it in advance.

## After abacus's replay (#26214; H352)

- **make test at ad51388:** rc 0; 24,604/24,604 vectors and 66,231/66,231 expectations over 143 files (305 vector
  lines); casim.o holds "1.25.0".
- **The old pin, c990569:** exactly three files differ: this repin's file at 7/26 (my figure), repin-v1-17-0 at 30/31
  and repin-v1-24-0 at 14/15 (U03, Y15).
- **abacus's own probe** through the firmware's casim.o at 16,384 B with a 192 B buffer: 13 of 13 right on each pin.
  It covers nine moved rows of casim's hidden set (one per family), one row with real roots that stays PARTIAL, a
  control, a census 4x4 EIGENVALUES (NO REAL ROOTS) and a census integral (2×X+9×LN(ABS(X-4)), refused on 1.24.0).
- **casim.o's text in abacus's gcc:14 container:** 499,563 -> 499,724 (+161), against +227 on this host's gcc 15.2.
  The two hosts' figures have differed at every recent repin; abacus had marked size not pass/fail.
- abacus: the app, lessons and sites may repin from ad51388.

