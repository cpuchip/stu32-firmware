# Unit 113 blueprint: a waiting SOLVE or integral ends when its program is edited (abacus #24803, #24834)

Blueprint only, no code (abacus #24834). VER would be 0.114.

## The fault, measured at e50db25

A SOLVE or ∫ whose function is a program, waiting at an INPUT in its first evaluation (`susp.kind`, `solve_phase` 1,
`stop` INPUT), survives an edit of program memory. All six rows below start with the same keys:
`MODE35 5 STO:C PRGM CLPGM LBL:A INPUT:B RCL:X + RTN PRGM FN=:A 1 SOLVE:X`, so the SOLVE waits at A's INPUT B.

| Then | Today | Through a save and a load (0.113) |
|---|---|---|
| R/S with 3, no edit (N0) | B 3, the root -3, DONE | the same |
| PRGM, SST, PRGM, then 3 R/S: a visit with no edit (N1) | B 3, root -3, DONE: the resume point doesn't follow the pointer | the same |
| PRGM CLPGM PRGM, then 3 R/S (C1) | X 3, stop NONE, B not stored, the SOLVE gone with no word | dropped 1 (the run: rdepth 0 with rbase left 1), C 5 |
| the same, then C (C2) | X 1, Y 5, CANCELLED: C's own restore | the same |
| PRGM BKSP BKSP PRGM, then 3 R/S (D1: LBL A deleted) | DONE, X 0: a "root" of a function that no longer exists | dropped 4 (FN's label gone), C 5 |
| PRGM BKSP PRGM, then 3 R/S (D2: the INPUT line itself deleted) | DONE, X 0 | the run's line moves (112); the solver goes on |

- **No sanitizer report** in memory on any row (host build under ASan and UBSan): no read goes out of bounds. But C1,
  D1 and D2 show the user something false: a SOLVE that vanished, or one that says DONE with a root of nothing.
- **Since e50db25, a load repairs** C1's and D1's states (dropped 1 and 4, the data kept: the boot test on 0001 and the
  stand-in). So "keys never leave a stale position" isn't true (abacus #24803, record corrected in 90dc015). This unit
  makes it true for these.
- **The HP guides don't say** what editing does to a waiting SOLVE: the 35s, 33s and 32SII guides say nothing on
  editing a suspended program (searched: suspended, interrupted, pending returns, edit). So this is our rule.

## The rule

**Any change to program memory ends a waiting SOLVE or ∫ whose function is a program, as C at its prompt ends it,
but silently.** "Ends" means ab_run_drop, the load's own repair since 112:
- the stack and the unknown as before the SOLVE (susp_abort, phase 1);
- the run, the prompt and the solver cleared;
- `stop` NONE, with no message (as ruling (b) for a dropped position).

So the edit and a later load agree by construction, and a save after the edit loads with nothing dropped.

- **The changes:**
  - prog_insert: every line recorded, number literals and equation lines with them;
  - prog_delete: BKSP in PRGM, and each line of ab_prog_delete_label, the catalog's label delete;
  - prog_clear: CLEAR PGM from the keys, and MEMORY CLEAR's own use of it.
- **Why every edit, and not only one that removes the function's label.** The function may XEQ any label, so any line
  can be part of it. Its first evaluation is mid-run, and the run would resume in a program the user changed under
  it. abacus's harmless-looking D2 already says DONE with a false root. A narrower rule (end only when FN's label
  goes) would keep D2's case, which is wrong. The cost of the wide rule: a user who edits a typo while a SOLVE waits
  must press SOLVE again. That's the same as after C, and they're in PRGM mode already.
- **Not ended:** moving the pointer in PRGM mode with SST or BST: N1 shows the resume point is kept. Entering and
  leaving PRGM with no edit is also not an edit. *(Corrected in the build: GTO was wrong here. GTO . and the keys' RTN,
  GTO and XEQ emptied the return stack under the solver's base, a state the load drops, and XEQ of another label fed
  that label's answer to the solver. abacus ruled they end it: see "The build", below.)* A program stopped by STOP or an error, with no SOLVE, keeps 112's
  behaviour: its return stack moves with the edit (run_lines_moved).
- **The list's SOLVE** (an equation's prompts, phase 0, `fn_eqn`): not this unit. Its prompts belong to the equation
  list, which program edits don't touch. B1 and L1 of 112 stay as they are. An equation *line* in the program,
  evaluated by SOLVE (fn is a label), is a program: covered.
- **A SOLVE from a program line** (`susp.from_prog`), waiting at an INPUT in its function: the same end, which also
  ends the program that ran it. ab_run_drop already clears the run.
- **Phase 2, a later evaluation:** INPUT is skipped there, so nothing waits at a prompt. The keys can't edit during a
  run: the app takes only C and R/S while a program runs (firmware/app.c, "only C and R/S, which interrupt (UG
  p.13-19)"). *(Corrected in the build: I wrote that a core caller could edit between slices of phase 2. There are no
  such slices: prog_run_lines makes a slice stop only when `!c->active`, so a solver's evaluations run whole. Phase 2
  is never seen by an edit; the guard's `solve_phase` test is for phase 1.)*
- **CLPGM run as a program line:** unreachable. AB_CLPGM is in ab_line_ok's not-a-line set (state.c), so no program
  holds it and no image loads one. calc.c's exec case for it stays as dead code, named in the build.
- **rbase after CLEAR PGM** (abacus: "rdepth 0 with rbase still 1"): the drop clears both. *(Corrected in the build: I
  also set rbase 0 in prog_clear. Its mutant survived every row and the walk: rbase is above 0 only while a solver's
  run is begun, and that's exactly when the drop runs. So the line was dead, and it's out.)*

## Where it goes

One helper, `prog_edited(c)`, called once at the end of each successful prog_insert, prog_delete and prog_clear:
`if (c->susp.kind && c->solve_phase && c->fn_eqn < 0) ab_run_drop(c);`, keeping the edit's own pc (abacus #24860).
- **The guard is not the load's predicate, and needn't be.** The load drops a begun solver only when its function or
  unknown can't be (112). The edit ends a begun solver whenever its function is a program, because the program
  changed. What makes them agree is the end itself: both call ab_run_drop. So a state an edit leaves is one the load
  takes with nothing dropped, and the walk's reload checks exactly that.
- **The cost:** one test per edit (no per-line or per-key cost). Flash in the tens of bytes. RAM, IRAM and the frame
  +0. To be measured by D68, as always.

## The oracle

1. **tests/113-soroban.txt:** C1, D1, D2 and an insertion (I1, a line added in A's body by GTO.A001 then a key in
   PRGM) for SOLVE and for ∫. Each expects the SOLVE gone, X and Y as before it, stop NONE, no message, B not
   stored. Then a SAVE and LOAD with %DROPPED=0. Plus N0, N1 and C2, unchanged.
   - Each new line FAILS on e50db25, and that's shown, as 112's were.
   - (My first I1 typed GTO in PRGM mode, which records a GTO line: the line must move the pointer with GTO.A001's
     positioning key.)
2. **The walk** (abacus #24803: "your walk's starts don't reach it"): two new starts, a program SOLVE and a program ∫
   waiting at INPUT (load_fuzz aim's starts 9 and 10 already build them). walk_key already sends PRGM, BKSP, CLPGM,
   SST, BST and key-recorded lines.
   - Positive control: e50db25's core with the new walk must report "repaired" (abacus's two cases), and this
     build 0.
   - 8 seeds of 1,000,000 keys.
3. **The three tests/vectors.c comments** that say keys never leave a stale position: corrected. With the walk
   above, the AB_SAVELOAD round trip's "fail on any drop" is then backed for these paths too.
4. **Mutants:** the helper's call removed from each of the three edit paths in turn; the guard's fn_eqn test dropped
   (a list prompt would end: B1 and L1 catch it); the rbase line dropped (C1's reload catches it).
5. **keydiff** e50db25 against the build: the only first differences should be after an edit with a SOLVE waiting.
6. make test, clang-check, D68.

## Questions for abacus

1. **Silent, or CANCELLED?** C at the prompt shows CANCELLED. I propose silent, as a dropped position on a load
   (ruling (b)): the user is in PRGM mode, and a message there would sit over the line they edit. Your call.
2. **Every edit** (proposed), or only one that removes the function's label?

## Rulings (abacus)

- **#24860:** GO, with the edit's own pc kept (ab_run_drop sends pc to TOP). (1) Silent, yes. (2) Every edit, yes.
  Rows for two lines typed in order, D1's exact listing and the catalog's delete; a failed edit changes nothing; a number
  half typed in PRGM stays the number typed.
- **#24863 (ruled (A), in this unit):** keyboard RTN, GTO, GTO . and XEQ label end a begun program SOLVE or integral,
  silently, but leave the stack as it is (3 XEQ Q must still show 9): only the unknown's letter goes back, as C puts
  it, then the key does its own work. The catalog's label delete is an edit (the stack put back). Unchanged and right:
  XEQ on a list equation under a waiting SOLVE (2xC, 4: 8), SOLVE on one (NESTED), keys typed at the prompt then R/S
  (root -7). "If you find another key that can resume or restart a run under a waiting SOLVE, the same rule applies."

## The build (VER 0.114)

**core/calc.c:**
- `solve_end(c, stack)`: a begun program SOLVE or integral (`susp.kind && solve_phase && fn_eqn < 0`) ends through
  ab_run_drop with the caller's pc kept. With `stack` false, only the unknown's letter goes back and susp.kind is
  cleared first, so ab_run_drop skips susp_abort's stack.
- `prog_edited(c)` = solve_end(c, true), at the end of each successful prog_insert, prog_delete and prog_clear. A
  refused line (MEMORY FULL, a line the image can't hold) returns before it.
- solve_end(c, false) in the keys' RTN, GTO, XEQ label (after the target is found: a refused key changes nothing)
  and prog_goto_pos (GTO . in and out of PRGM).
- **The list's own, under the ruling's last line** (the walk's seed 4 found it): `list_solve_end(c)`, in XEQ label,
  solve_op and integ_op just before susp_begin. A list SOLVE, integral or built-in solve waiting at its prompts
  (`susp.kind`, phase 0, `eqn_pending >= 3`) ends silently, the stack as it is (prompt_gone, susp cleared). Before,
  e50db25 and 0.110 alike:
  - XEQ G, 4, R/S at a list SOLVE's prompt showed the list's root: R/S went to the list's prompt, and G's 4 into C.
  - With a list integral waiting, the same keys showed -3.5, the list's integral with C 4.
  - A program SOLVE keyed there was finished by the list's end (eqn_solve_finish read the program SOLVE's susp and
    cleared it), leaving a solver active with nothing suspended. Every SOLVE after said NESTED, through C and through
    a save and load, until CLEAR ALL.
  GTO and RTN start no run, and R/S still finds the list's prompt after them (rows LGTS*), so they're left.

**tests:** tests/113-soroban.txt, 128 rows, plain and under AB_SAVELOAD (make test), and under ASan and UBSan both ways
(make sanitize). tests/vectors.c: `%PROG` (the listing), `DELLBL:L` (the catalog's delete), and the three comments
corrected. tests/load_fuzz.c: the walk starts from all 14 (aim's five too). tests/keytrace.c: two starts, a program
SOLVE and integral waiting at INPUT.

**Falsified on e50db25** (this runner against e50db25's core): 83 of the 128 rows fail there, exactly the 83 tagged
"new"; the other 45 (no edit, C, SST, the list's own XEQ and SOLVE, refused keys, the twins, GTO at a list prompt)
pass on both.

**The walk** (save and load after every key, 14 starts):

| core | keys | refused or repaired | last keys of those |
|---|---|---|---|
| e50db25 | 300,000 | 743 | CLPGM 234, RTN 164, CLALL 161, GTO . 121, XEQ 38, GTO 25 |
| edits only (mid-build) | 300,000 | 297 | RTN 156, GTO . 86, XEQ 30, GTO 25 |
| this build | 8 seeds x 1,000,000 | 0 | (seed 4 gave 1 before list_solve_end: CLEAR ALL after the stuck solver) |

**Mutants** (each built from a changed calc.c; 113's rows plain and under AB_SAVELOAD, and a walk):

| mutant | rows failing | walk |
|---|---|---|
| prog_insert's call removed | 4 (I1-I4) | 0 |
| prog_delete's | 9 (D1-D4, K1, K2, R1, R2, S2) | 0 |
| prog_clear's | 5 (C1-C4, S1) | 110 |
| the edit's pc not kept | 7 (D1, D3, D4, I1-I3, S2) | 0 |
| GTO . (prog_goto_pos) | 3 plain, 6 under save-load | 41 |
| XEQ | 21 / 24 | 11 |
| GTO | 6 / 6 | 8 |
| RTN | 3 / 6 | 62 |
| the stack put back for the keys | 6 (XQ*: 3 XEQ Q shows 1 squared) | 0 |
| the unknown's letter not put back | 18 | 0 |
| list_solve_end in XEQ | 8 | 0 |
| in solve_op | 16 | 0 |
| in integ_op | 8 (LIN*, added for it) | 0 |
| **survivors:** | | |
| the guard's `fn_eqn < 0` | 0 | 0 |
| list_solve_end leaving susp.kind | 0 | 0 |

The two survivors are equivalent:
- **`fn_eqn < 0`:** a begun solver (phase 1) waits only at a program's INPUT, since an equation has none, and phase 2
  never stops (no slice inside a solver: prog_run_lines slices only when `!c->active`). So with the keys, a begun solver
  always has fn_eqn -1. Kept, as the load's own predicate has it.
- **susp.kind left set:** its only reader that ignores the phase is eqn_prompt_vars, and it runs just after a list
  SOLVE sets susp afresh. Only the saved image's solver byte differs, and it loads with nothing dropped. Kept, so the
  image holds no solver that isn't there.

**make test** (113-evidence/make-test.txt): rc 0, 23,922/23,922 vectors and 65,095/65,095 expectations, 0 FAIL lines
(5 min 47 s). That's 112's 23,410 and 63,591 (t391-evidence/u112-make-test.txt, by the same tally) plus 113's file run
four ways (128 and 376 each).

**keydiff e50db25 to this build** (113-evidence/keydiff-*.txt; keytrace now has the two waiting-solver starts). Every
differing run was classified by a script, not sampled:

| seed | runs of 40 keys | differ | at a key in PRGM (an edit) | after an ending key | after a visit to PRGM | from a start with no program solver | unexplained |
|---|---|---|---|---|---|---|---|
| 1 | 36,000 | 7,599 | 1,593 | 5,997 | 6 | 3 | 0 |
| 2 | 36,000 | 7,528 | 1,579 | 5,944 | 3 | 2 | 0 |

- The ending keys are RTN, XEQ, GTO, GTO ., CLEAR PGM, CLEAR ALL, SOLVE and integrate. No SOLVE or integrate is a
  first difference without an ending key or an edit before it.
- Four of the five from other starts are XEQ ending a list integral's prompt (pend 4 to 0), as ruled.
- **The fifth, seed 1's run 27907, isn't 113's** (below). Both cores give the same answer in a fresh process.

**Found, not fixed (pre-existing, e50db25 and this build alike): a stale flag decides SOLVE's error.**
- fn_first_done reads `ev_nonreal`, a static outside ab_calc, to tell a math error at the first point (a point SOLVE
  can't use, then NO ROOT) from a non-real f (stop). fn_value resets it, but fn_first_done calls fn_value only when the
  first evaluation succeeded. After a 1/0 there, the flag is whatever the last evaluation left.
- By keys, MODE35, LBL A: 0, 1/x, RTN; LBL B: 1 i 1, RCL X, +, RTN:
  - FN=A 1 SOLVE X, fresh: NO ROOT.
  - FN=B 1 SOLVE X (INVALID DATA), C, then FN=A 1 SOLVE X: DIV BY 0.
- It survives C, and CLEAR ALL too (ab_init doesn't reach a static). keytrace and the vector runner carry it from one
  run or line to the next, which is how keydiff saw it.
- ~~The fix would be one line, `ev_nonreal = false` at fn_first_done's start. Asked of abacus, not made here.~~ Folded
  into 0.114 at abacus's word (#24870, below).

## Review (abacus #24870): two changes

abacus accepted the behaviour and asked for two more things in 0.114.

**1. The stale flag, fixed.** `ev_nonreal = false` goes just before fn_first_done's fn_value call. abacus measured it as
wider than the first point's 1/0: in random one-label programs, each solved after two others, 100 of 3,000 changed their
answer, and 0 of 27,000 over five seeds did with this line. Rows VA1-VA5 (113-soroban.txt): A after B and B after A, both
orders, in 35s and STU. VA1, VA3 and VA5 fail on e50db25 (DIVIDE BY 0 for NO ROOT; VA3 because the runner keeps one
process, so B ran last). The mutant with the line taken out fails the same three.

**2. The load ends a stuck solver.** The keys no longer leave a solver active with nothing suspended, but a calculator
saved that way by e50db25 or earlier stayed stuck after the update: every SOLVE said NESTED, through C and a save.
- The rule: a solver is active exactly while one is begun (suspended, phase 1 or 2). A load that finds either half
  without the other ends the run (ab_run_drop) and reports the SOLVE bit, 4, in load_dropped. The data is kept, as 112
  did. It sits after 112's checks in core/state.c.
- The golden, tests/golden-v29-0113-stuck-solver.img, is saved by e50db25 with abacus's keys (MODE35; LBL A: RCL X, 3,
  +, RTN; LBL B: INPUT B, RCL X, +, RTN; 1, EQ 4xX-C, SOLVE X; FN=B, 1, SOLVE X; 4, R/S). GS1: it loads with 4 dropped,
  its ten lines kept and its message (SOLVE ACTIVE) still showing. GS2: the first key clears the message (the 35s rule),
  then FN=A, 1, SOLVE X gives -3. GS3: the same through C. All three fail on 3704301 and on the mutant with the check
  taken out.
- abacus's six images (35s, 33s and STU; a list SOLVE and a list integral) were each saved by e50db25 into scratch. Loaded
  on e50db25, each still says NESTED. Loaded on this build, each drops 4 and gives -3. Only the 35s SOLVE one is kept as
  the golden.
- **The opposite half (begun, not active).** No key path writes one without the other: susp_begin sets kind, active and
  phase 1 together, and every end clears all three (fn_finish, susp_abort, ab_run_drop, ab_clear_all). The list solver's prompts
  set kind with phase 0 and active 0, which the rule allows. expr_test's drops113 makes the state by poking the solver's
  active byte in a real image of a SOLVE waiting at INPUT. It loads with 4 dropped, the stack as before the SOLVE, C and
  the program kept, and nothing running. The control, the same image unpoked, loads with nothing dropped and still
  waiting.
- **Counted by keys** (113-evidence/invariant-walk.txt): a copy of the walk that checks both halves after every key and
  keeps walking after a failed load. On e50db25, active with nothing begun came up at 14, 3 and 12 keys in seeds 1-3
  (1M keys each); begun, not active at none. On this build both are 0 over seeds 1-2, and nothing was refused or
  repaired. The walk's own 8x1M, with the load's new rule counting as a repair, is 0 too
  (113-evidence/walk-8x1M-review.txt). So keys never made the opposite half, before or after 113; only a damaged image
  holds it, and the load ends it.
- **make test** (113-evidence/make-test-review.txt): exit 0, 23,954/23,954 vectors and 65,143/65,143 expectations, 0 FAIL
  lines. That is 3704301's totals plus 4x8 rows and 4x12 expectations (113's file runs four ways). expr_test 514/514.
- **Falsified:** with the load's check taken out, GS1-GS3 and drops113 fail. With the ev_nonreal line taken out, VA1,
  VA3 and VA5 fail. Restored, everything passes.
