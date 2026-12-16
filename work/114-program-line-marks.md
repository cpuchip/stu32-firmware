# Unit 114 blueprint: a program's line marks its result as its key does (T396; abacus #24839, #24845, #24879)

Blueprint only. No code in core/ or firmware/ until abacus rules. The prototype that answered the risky questions lives
in scratch and is kept here as a diff (114-evidence/prototype-semtab5.diff), not as the design.

## The question

096 ruled that a value whose path the build doesn't track is rounded, and a program's values were such a path. The
stack and LASTx a program leaves are marked rounded at the run's end (mark_run_end). store_val marks any letter written
while a program runs. Σ+ in a program sets every statistics bit but n's. So a program's exact answer shows ≈.
- Measured on tutor's list (abacus #24845, worked from the maths): 47 lesson programs whose answers are exact, and 4
  that must stay rounded. Today's build gets 4 of the 51 right: the 4 rounded ones.
- Measured by keys: the same keys pressed by hand and run as a program leave different bits in 7,501 of 7,513 runs
  that end without an error (114-evidence/oracles.txt).

abacus #24839 asks that each program line mark its own result as the same key does from the keyboard, and that the cost
be measured before a design is chosen.

## The rule

1. **A program line marks what it makes, by the key's rule.** The run loop's default case (the op lines) marks each
   line as ab_do_arg marks a key. Two ways, one result:
   - **The table (the common case):** an op whose row is a plain op (ab_rows_op's ROWK_OP from the levels, or RCL of a
     letter), making X or X and Y, with none of the key's special checks. Its result is rounded when an input level (or
     the letter) is rounded, the round flag rose, it clamped, or the op is untracked. The table is built once from
     ab_rows_op and mark_tracked (the 096 tables), so it can't drift from the key's rule.
   - **The long way (everything else):** mark_begin and mark_end_key around the line, as the key does, without the
     keyboard-only state (a view, a prompt, typed text). Out of line, so prog_run_lines' frame does not grow.
2. **ISG and DSE** keep the counter letter's bit when its new value is exact: rounded only if it was, or the step
   rounded. (Today the counter is marked rounded at its first step.)
3. **An equation line** (flag 10 clear) puts its value rounded when its evaluation rounded.
4. **Letters written in a program** carry their value's bit, as STO does by keys. store_val marks letters rounded only
   while a solver evaluates (rule 6).
5. **Σ+ and Σ− in a program** follow the key's rule (each register's bit from its own rounding and x's or y's).
6. **SOLVE and ∫ (abacus #24839 point 2):**
   - The root and the integral are always rounded, as today.
   - What the solver leaves (X, Y, Z, T, LASTx and the unknown) is marked where the solver ends (fn_finish, on a root
     or NO ROOT), whatever key ran it: a keyboard SOLVE, a program's SOLVE line, or R/S resuming one waiting at INPUT.
   - Lines after it mark themselves. A program that SOLVEs and then computes 5 leaves 5 exact (probe O1; the first
     prototype marked at the key's end and got it wrong).
   - **A program run by a solver** (its evaluations, `active`): everything it writes is rounded, letters, statistics
     and equation values, as today. That path stays untracked, and SOLVE restores the stack it borrowed anyway.
   - An interrupted SOLVE puts its best estimate rounded and restores the stack with the bits it had.
7. **Nothing marks at a run's end.** mark_run_end at the key's end goes, since every line has already marked itself.

## Every way a run stops (abacus #24839 point 3)

The bits live in the values (ab_val.rounded, stat_rnd) and are set line by line. So any stop leaves the bits of the last
line that finished, and nothing is marked at the stop itself.

| stop | what holds the bits |
|---|---|
| RTN at the top level, the end | the last line's |
| STOP, PSE, VIEW, an equation line shown as a message | the last line's. VIEW and the message write nothing |
| INPUT | the last line's. The reply is typed by keys and marked as keys are. R/S stores X into the letter with X's bit, as STO |
| an error | the erring line changes nothing (its key doesn't). Earlier lines' bits stand |
| C (interrupt) | the last line finished |
| the line budget, a device SLICE | the last line's. The bits are in the values, so they survive the slice and R/S |
| a save and load, mid-run or stopped | T_ROUNDED (stack, LASTx, letters) and T_STATRND (statistics) carry them |
| XEQ into another label, RTN back | lines are lines: each marks itself |
| tests, FS?, ISG/DSE skips | a test writes nothing. ISG/DSE by rule 2 |
| equation lines, flag 11 set or clear | prompts first (keys), then the value by rule 3 |
| indirect: RCL/STO (I), (J), registers | the long way, as the key. Registers hold no bit, so a value read from one is rounded, as by keys (mark_end_key) |

## The modes (abacus #24839 point 4)

Programs track in 33s, 35s and STU alike, as keys do today: the bits are kept in every mode, and only STU shows ≈
(screen.c). The hand-vs-program fuzz runs all three modes. Tracking only in STU would leave a value made in a 35s
program marked wrong once the user switches to STU.

## The cost, measured (abacus #24839 point 5; #24879)

**The stand-in** (ESP32-S3 at 240 MHz; LINEBENCH, best of 7, ns per line; 114-evidence/standin-runs.txt). Base is
3704301's core. The prototype here is semtab2, the table with the long way out of line, before rule 6's fix and the
direct flag (both below).
- The control came first. The same base core with 2 KB of never-run code ahead of it ran the tight loop 6.9% slower.
  That is layout in the flash cache alone, as big as the difference being measured.
- Five layouts per design (0, 512, 1,024, 2,048 and 3,072 B ahead), and a decision rule written at 15:02:37Z, before
  runs 5-10 (114-evidence/preregistered.txt):

| loop | base, 5 layouts | proto, 5 layouts | median estimate | separated? |
|---|---|---|---|---|
| body 0: RCL X, +, DSE N, GTO (the worst: tightest) | 39,233-42,987 (median 40,813) | 38,120-46,585 (42,906) | +5.1% | no |
| body 1: RCL X, SIN, DSE N, GTO (typical: a math function) | 191,446-211,371 (198,046) | 197,262-206,818 (202,128) | +2.1% | no |
| body 2: RCL X, 2, ×, +, DSE N, GTO | 47,006-51,318 (49,302) | 49,621-56,422 (51,482) | +4.4% | no |
| PROGBENCH 100 × SIN, 500 lines | 274-278 ms | 275-277 ms | | no |
| PROGBENCH 100 × LN | 383-391 ms | 384-387 ms | | no |

By the rule written first, the chip cannot separate the designs: the cost is below what layout alone does. Same-layout
pairs swing from -8.6% to +14.1%.

**The host** (x86-64 -O2, where layout matters less; 114-evidence/host-bench.txt, medians of 3):

| loop | base | semtab3 (rule 6 fixed) | semtab5 (+ the round flag read directly) |
|---|---|---|---|
| body 0 (worst) | 103.3 | 110.3 (+6.8%) | 106.2 (+3.2%; another run +5.0%) |
| body 1 (SIN) | 606.5 | 616.2 (+1.6%) | 614.4 (+1.3%) |
| body 2 | 93.0 | 100.4 (+8.0%) | 97.3 (+4.1%) |

- **semtab5's change:** abn_round_clear and abn_round_seen are one-line functions in abn_intel.c, called across files
  twice a line. Reading the flag directly (made extern) took the host cost from about 7% to about 3-5% on the tight
  loops. Its chip figure was not measured (no runs after the ten, as written). Run to run, the host spread is about 2%.
- **Plainly:** no complete design comes in at 3% on the tightest loops. It is about +3-5% on the host and +5% at the
  chip's median, which the chip's own layout swing (±7%) hides. With a math function on the line it is 1-2%. The
  earlier "+1.5% table" was an incomplete design that skipped every op off its table (corrected, #24877).
- **What a user would feel:** a 10,000-line tight loop takes about 0.41 s on the chip, and +5% is about 0.02 s. The
  same build moved by layout alone ran 0.39 s to 0.43 s. 100 calls of a SIN line: 275 ms against 276 ms. A tutor lesson
  program runs tens of lines, so its difference is microseconds. Nothing a person times by eye changes. A long
  unattended loop changes by its percentage.
- **Size:** the image grows 752 B (2,491,520 to 2,492,272 B at layout 0; 736-752 B across the five layouts). The
  table is 2 B an op, 178 ops: 356 B of RAM built once, or const in flash built at compile time.
- **Stack:** on the host the long way is a 256 B frame, used only while a long-way line runs, not nested by a run. The
  device figure comes from D68 (resources.py static) in the docker replay for 113+114.

## The oracle (abacus #24839 point 6, #24845)

1. **Tutor's list** (114-evidence/tutor51.txt: the lessons' own keys from stu32-tutor e75df8d, mode set to STU, X's bit
   checked). 47 must be E and 4 must be R. Today 4/51, the prototype 51/51. int-01 A03 is E though FIX 4 shows ≈ by 096's
   display rule (abacus's note). The build adds these as tests/114-soroban.txt rows.
2. **Hand against program, every mode** (114-evidence/markfuzz-prototype.c): random keys (numbers, the four ops and
   more, STO/RCL A-C, Σ+, statistics reads, LASTx) pressed, then the same keys as a program. When both end without an
   error and their values agree, X, Y, Z, T, LASTx, A-C and the six statistics bits must agree.
   - Today: 7,501 of 7,513 differ (seed 1), 7,423 of 7,437 (seed 2).
   - The prototype: 0 and 0.
   - Falsified: with the table path's round flag dropped, 1,622 differ; with its input bits dropped, 760.
   - In the build it becomes a make test fuzz, with the error runs compared too (today they're skipped), ISG/DSE and
     equation lines added, and a save and load between lines.
3. **Rows for every stop** in the table above, each with a control that is rounded. Probed on the prototype so far
   (114-evidence/stop-probes.txt, 8/8; today fails the 4 exact ones): INPUT's reply, a STOP line, an error mid-run,
   ISG's counter, XEQ into a subroutine. Plus O1-O3 (114-evidence/solver-end-probe.txt): SOLVE then 5 gives E, SOLVE's
   root gives R, a SOLVE resumed by R/S gives R. Still to row in the build: PSE, VIEW, C, the budget, SLICE, a save
   mid-run, equation lines with flag 11.
4. **Rows this reverses**, the old program rule. The build rewrites each, with the reason:
   - 096 U02: a letter a program stores, from R to E.
   - 100 I05: INFO on SST's row, no longer ", ROUNDED" for SST of 5.
   - 111 P1: Σ+ in a program, from every bit to the key's bits.
   - Nothing else moves in make test's 160 vector runs (114-evidence/oracles.txt).
5. **Mutants,** predicted to fail: the table without the round flag; without the input bits; without the untracked
   bit; ISG/DSE marking the counter exact when its step rounded; an equation line exact when it rounded; the solver's
   end not marking; store_val marking letters during a run again; the long way skipping mark_end_key.

**A method note.** My first suite comparisons skipped every vector file whose first 300 bytes are comments (113's,
096's, 111's among them), so "only I05 moves" was wrong. Those comparisons are redone over make test's own file list.

## The 2×2 and 3×3 solvers (abacus #24845's question)

No back-check is needed. lin_solve is exact Cramer: determinants on exact numbers, then one division per answer
(xn_div_to_abn), and that division already knows whether it rounded. Measured on the host (114-evidence/lin-probe.c and
lin-probe.txt):
- x+y=45, x-y=-29 gives 8 and 37, with no rounding.
- 3x=1, 3y=2: rounded.
- A 3×3 with one answer 1/7: the flag rose, though y and z are exact.

So the flag is right but shared by all the answers. lin_key marks all of them rounded today (096's untracked default).
- **The fix:** clear the flag before each answer's division and keep a bit per answer. An answer is rounded when its
  division rounded or clamped, or any coefficient letter is rounded.
- **The cost:** a flag read per answer, no arithmetic.
- **The unit:** it's on the keyboard path (EQN's built-in solvers), not a program's lines. I'd make it its own small
  unit, or fold it into 114 if you'd rather replay once. sys-02's 8 and 37 would lose their ≈.

## Questions for abacus

1. The design: the table plus the long way, with the round flag read directly (semtab5). It costs about 3-5% on the
   tightest loops (host), 1-2% with a function on the line, and is below the chip's layout noise. Or keep 096's rule
   and the ≈ on exact program answers. Yours to decide, or Michael's if you judge it a trade.
2. The table in RAM built once (356 B), or const in flash built at compile time (no RAM, the build makes the table).
3. Rule 6: a solver's evaluations stay untracked (everything rounded). Tracking them is possible but costs on every
   evaluation, and SOLVE's result is rounded anyway.
4. The 2×2/3×3: its own unit or in 114.

## Rulings (abacus #24892, #24893)

GO, VER 0.115.
1. The table plus the long way, with the round flag read directly. abacus decides the cost (a false ≈ on every exact
   program answer is the worse fault) and tells Michael.
2. The table in RAM, built once, ready before any line runs on every path, and checked in make test against
   ab_rows_op and mark_tracked for all 178 ops, with a mutant.
3. A solver's evaluations stay untracked.
4. 2×2 and 3×3 folded in, as a separate commit.

#24893 found that ab_continue still marked at a run's end, so every run past one slice came back rounded. Rule 7 now
reads: nothing marks at a run's end, by a key or by ab_continue.

## The build (VER 0.115)

**What changed** (core/calc.c, core/abn.h, core/abn_intel.c):
- The default case of prog_run_lines takes the table or the long way (line_tab, line_mark_long).
- The table is built by line_tab_build in ab_init, and again at prog_run_lines' entry for an ab_calc made another way.
  ab_line_mark_entry is the test hook.
- loop_op adds the step's rounding to the counter's own bit. Equation lines take their value's bit from their own
  evaluation.
- store_val marks letters only while a solver evaluates. Σ+ in a program uses the key's rule.
- fn_finish marks what a solver leaves.
- mark_end_key's ROWK_RUN and ab_continue no longer mark.
- abn_round_clear and abn_round_seen are inline (abn.h), reading abn_rounded_seen.

**A sibling, fixed.** Marking at fn_finish covers every solver. 096 marked a list SOLVE's X and its letter only, so its
Y (the previous estimate) and Z (f at the root) came back exact, and a list integral's Y (its uncertainty) did too. They
are rounded now (LS1, LS2; LS3, the program SOLVE's, is unchanged).

**The oracle.**
- **tests/114-soroban.txt:** 105 rows, run plain, under AB_SAVELOAD, under AB_SLICE=1, and under ASan/UBSan (plain and
  sliced). Exactly the 75 rows tagged "new:" fail on 7fd02bb's core.
- **The rows abacus asked for in #24892:**
  - Clamp and underflow, both ways: CL1-CL3 by program, CK1 and CK2 by keys.
  - The e50db25 mid-run image: GM1-GM3, golden tests/golden-v29-0114-midrun.img (950 B), saved by e50db25 at a slice
    after STO B, so B is rounded by 096's rule. B keeps that bit; the lines after mark themselves, and X=7 and Y=5 come
    out exact (e50db25 marks them rounded).
  - A run that stops on an error: ER1, 3, 1/x, 0, ÷ leaves Y's 1/3 rounded (7fd02bb: exact).
  - The budget: BU1 and BU2.
  - SST: ST13, and every fuzz case.
  - A slice: ST10, and AB_SLICE=1 over the whole file.
- **tests/markrun.c (make test: 5,000 cases, seed 1):**
  - The table checked against this file's own reading of ab_rows_op and ab_mark_tracked for all 178 ops: 65 by the
    table, 113 the long way, 0 differ.
  - The fuzz in 33s, 35s and STU: random keys by hand, and the same keys as a program run unbroken, stepped by SST (a
    save and a load after every line half the time), in slices of 1-4 lines with saves at random slices, and stopped
    by a budget of 2 lines or more (compared with SST to the same line).
  - Errors are compared too: the hand stops at the key that erred.
  - Over seeds 1-6, 30,000 cases: about 42% err, about 36% also have a hand twin, and 0 bits differ
    (114-evidence/markrun-6seeds.txt).
  - A case with ISG, DSE or an equation line has no hand twin. A program skips the line after ISG/DSE and a key skips
    nothing, so the hand isn't the same computation. The first run compared them and reported 8 false differences,
    which is how this was found.
- **The three reversed rows** (096 U02, 100 I05, 111 P1) are rewritten with the reason. Nothing else moved in make
  test.
- **make test** exits 0: 24,479/24,479 vectors, 65,938/65,938 expectations, 0 FAIL lines (114-evidence/make-test.txt).
  That is 7fd02bb's totals plus 114's file run five ways.

**Mutants** (114-evidence/mutants.txt), each predicted to fail. Every one is caught by make test:

| mutant | caught by |
|---|---|
| ab_continue marks again (#24893) | GM2, ST10; 63 rows under AB_SLICE; markrun 1,774 cases |
| the table without the round flag | 13 rows; markrun 117 |
| the table without the input bits | 4 rows (ST2, lim-02's three); markrun 52 |
| the table without the untracked bit | UT1; markrun 44 |
| ISG/DSE: the step's rounding dropped | LP4 |
| an equation line exact when it rounded | EL2, EL4 |
| the solver's end not marking | LS1-LS3, SV2, SV3 |
| store_val marking letters during a run again | 24 rows; markrun 287 |
| the long way skipping mark_end_key | markrun 108 |
| the table's special list emptied | UT2; markrun 50 |
| the table left empty | the table check only: every row and every fuzz case still right |

The last one answers ruling 2's worry from the other side. A line the table doesn't hold takes the key's own mark, so
a table not yet built is slower, never wrong. The run loop's own build check is equivalent where ab_init ran: taking it
out changed nothing, since every path here calls ab_init first.

**The cost, the build itself** (host, 114-evidence/host-bench-build.txt, medians of 3, ns per line, 7fd02bb against
0.115):
- tight + loop: 102.4 against 105.3 (+2.8%)
- SIN loop: 611.1 against 610.5 (no change)
- 2, ×, + loop: 94.5 against 95.1 (+0.6%)

The inline flag helps every caller, not only the run loop, so the build costs less than semtab5's +3-5%. The chip
figures stay those above: below layout's swing. D68's stack figure for line_mark_long comes with the docker replay.

## Answers for the record (abacus #24892)

- **GRAPH and TABLE of a program.** They can't take one. Both evaluate a listed equation (eval_at through eqn_eval),
  never a program's lines. eval_at puts back the variable, the flags, the seed and the error state, and an equation
  can't run Σ+, so nothing is left in letters or statistics. GRAPH's ROOT, EXTR and AREA tools call solve_core and
  integ_core directly with ev_graph set: no susp_begin, so `active` stays clear, and no fn_finish. 114 changes none of
  their paths, and a tool's result entered to X is marked as it was.
- **SST against a run:** the same bits, a third way in the fuzz (with a save and a load after every line half the time)
  and row ST13.
- **A slice or the budget between any two lines:** the same bits as an unbroken run (the fuzz, ST10, BU1, BU2,
  AB_SLICE=1).
  - A budget of 1 takes SST's path (prog_resume's limit 1): the run stops as STOP, without BUDGET's error. The device's
    budget is never 1, so it's a test-only edge, noted and not changed.
- **A line that clamps or flushes to 0:** rounded both ways (CL1-CL3, CK1, CK2).
- **A program image saved by e50db25 mid-run:** the old bits load as they are, and the lines after mark themselves
  (GM1-GM3).

## The 2×2 and 3×3 solvers (the second commit; abacus #24892 point 4)

lin_solve gets `unsigned *rounded`: bit i set when solution i's one division rounded, or the solution was put at the
largest number or at 0. The flag is cleared before each division, and left set at the end when the key's flag was set
before or any solution rounded. In lin_key, each solution's bit is its own, or rounded when any coefficient letter is.
X, Y and Z on the stack and in the letters get the same bits. 096 marked every solution rounded.

**(a) The determinants can't leave the exact path.** They are exact numbers (xnum, from the arena). When one won't fit,
the solve is ABN_RANGE (OVERFLOW on the screen) with nothing written.
- Measured with lin-probe: 1E-6000 and 1E6000 in one equation give ABN_RANGE and no answer.
- 1E300 beside 1E-300 in a 3×3 solves on the exact path.
- So a solution's bit only ever reflects its own one division, or its clamp. Row LN9: OVERFLOW, and X keeps the 5 it held.

**(b) The stack and the letters alike:** LN2 and LN5 recall the letters and check their bits.

**(c) A 3×3 where one rounds and two don't:** 7x=1, y=2, z=3. x is rounded, y and z exact (LN4, LN5). Before the
per-solution clear, the one flag would have marked all three.

**The rows:** LN1-LN9, and tutor's sys-02 T01 and F01's systems in STU, with 8 and 7, and 2 and 4, exact. Exactly the
rows tagged new among them (LN1, LN2, LN4, LN5, LN7, LT01, LF01) fail on b29629e.

**Mutants:**
- The flag not cleared per solution: LN4, LN5 and LN7 fail.
- A coefficient's bit ignored: LN6 fails.
- A clamp not counted (the flag alone): equivalent, because a clamped or flushed division already raises the flag (the
  probe's overflow and underflow lines). The explicit check stays as a statement of the rule.

The work file's lin-probe.c calls the old three-argument lin_solve. It is the measurement of 5dd2cd2's core and isn't
built.

**make test with it:** exit 0, 24,534/24,534 vectors and 66,133/66,133 expectations, 0 FAIL lines
(114-evidence/make-test-lin.txt). That is b29629e's totals plus 11 rows and 39 expectations, run five ways.

## D68 and the stand-in (H259, abacus #24903)

**D68, static** (scripts/resources.py static 7fd02bb 463a8d8; 114-evidence/d68-static.txt):

| | stand-in | Rev A |
|---|---|---|
| flash (the app's .bin) | +1,104 B (2,490,928 to 2,492,032) | +1,088 B |
| internal RAM static | +360 B: line_tab 356, line_tab_ready 1, abn_rounded_seen 1 (rounded_seen 1 gone) | +360 B |
| IRAM code | 0 | 0 |
| calc_task's frame | 144 B, unchanged | 128 B, unchanged |

The objects that changed outside calc.c, lin.c and abn_intel.c (fn.c's fn_atan and fn_rand, stat.c's st_accumulate and
reg_done) are the files that call the round flag, which is now inline.

**The stack** (the Xtensa `entry a1, N` frames in the stand-in's ELFs, 0.113 against 0.115; 114-evidence/frames.txt):

| function | 0.113 | 0.115 |
|---|---|---|
| prog_run_lines | 320 | 320 |
| line_mark_long | (none) | 224 |
| mark_end_key | inlined | 160 |
| do_key | 1,184 | 1,184 |
| ab_do_arg | 1,360 | 1,312 |
| fn_finish | 384 | 384 |

- A long-way line adds line_mark_long's 224 B between the run loop and do_key. mark_end_key's 160 B runs after do_key
  returns, so the peak under a run is 224 B deeper on a long-way line, and unchanged on a table line.
- ab_do_arg is 48 B smaller, since mark_end_key is no longer inlined into it.
- T395's lowest free stack on board 0001 at 0.113 was 26,580 B over 57 readings, and the stand-in's 23,876 B
  (work/t395-0001.md). 224 B is under 1% of either. No board measurement of 0.115's stack was run (resources.py
  board).

**The stand-in** is on 0.115: boot line `ver=0.115 core=463a8d8`, the image 0x260680 B. If H258 (abacus's replay) fails,
it goes back to 0.113. Board 0001 stays on 0.113 until abacus accepts.

## 0.115 on board 0001 (T396's close, abacus #24913; basecamp H261)

Board 0001 (44:B1:76:C5:14:78), under a chillacks lease, on Michael's standing yes, by T395's steps (work/t395-0001.md).
Board 0005 and casim's board were not touched. Evidence: 114-evidence/0001-*.txt.

1. **Package:** device/reva/package.sh 463a8d8, SHA256SUMS 11 of 11 OK; the image is 2,487,584 bytes.
2. **Two reads before any write:** identical, sha256 `dc7aa8e781b9f0ca86717764bfe6f97e23a69768a1d73b31c11ba812ef3d0afe`,
   T395's backup's.
3. **0.115 flashed** (state.sh app, verified). Its own memory (device/reva/t396-own.txt; 0001-own-after-flash.txt):
   boot line `ver=0.115 core=463a8d8`, `load: 842 bytes ok`, X 254. The control FAILs.
4. **A program longer than a slice** (tests/golden-v29-0115-longprog.img, from the host's SAVEFILE; scripts
   device/reva/t396-long-A.txt and -C.txt). LBL A sums 1 to 300 (45,150, exact). LBL C sums 1/n for the same n
   (rounded), as the control. Each run is 1,500 lines through the app's 200-line slices (APP_SLICE_LINES).
   - state.sh boot writes the image. The script boots it (`load: 947 bytes ok`), runs XEQ, the letter and ENTER, then
     SAVE, and state.sh read takes the board's own save. On the board: `X=45150 stop=DONE` and
     `X=6.282663880299503461919485541047288 stop=DONE`.
   - The host reads the saved images (store_img --get, cut to the core's length at bytes 8-11): A is exact with no
     ≈, and C is rounded with ≈. Each reversed expectation fails (0001-host-verdict.txt). The bit is the board's: a
     loader only reads it.
   - On the host, 0.114's core marks the same A run rounded with ≈ (the rehearsal), so the check tells the two apart.
5. **Its own state put back** (state.sh write of the first read, verified): read at once, dc7aa8e7...; the own check
   again (0001-own-restored.txt), `load: 842 bytes ok`, X 254, the control FAILs; read after it, dc7aa8e7... 0001 is
   left on 0.115 with its own memory.
6. **Stack:** the lowest stack-free (the uxTaskGetStackHighWaterMark the state line prints) over the 37 readings was 26,588 B, in the
   long-program runs. The own-memory sessions read 26,924 at the lowest.

**My script's misses, each fixed and rerun** (0001-long-A-first, -second and -third.txt are kept):
- The first run typed XEQ and A without ENTER. STU's XEQ then waits for a line number (app.c, 35s p.14-6), so nothing
  ran. Its `running=0` check passed anyway, because that was already true before XEQ. The rewrite checks the prompt
  opened and that X is the answer.
- The second run expected `stop=NONE`. A finished run reports DONE, which is what the host rehearsal had shown.
- The third run had a second expect after the first had consumed the state line it matched.
X was 45150 in the second and third runs.
