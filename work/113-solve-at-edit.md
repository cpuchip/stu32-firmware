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
- **Not ended:** moving the pointer in PRGM mode (SST, BST, GTO): N1 shows the resume point is kept. Entering and
  leaving PRGM with no edit is also not an edit. A program stopped by STOP or an error, with no SOLVE, keeps 112's
  behaviour: its return stack moves with the edit (run_lines_moved).
- **The list's SOLVE** (an equation's prompts, phase 0, `fn_eqn`): not this unit. Its prompts belong to the equation
  list, which program edits don't touch. B1 and L1 of 112 stay as they are. An equation *line* in the program,
  evaluated by SOLVE (fn is a label), is a program: covered.
- **A SOLVE from a program line** (`susp.from_prog`), waiting at an INPUT in its function: the same end, which also
  ends the program that ran it. ab_run_drop already clears the run.
- **Phase 2, a later evaluation:** INPUT is skipped there, so nothing waits at a prompt. The keys can't edit during a
  run: the app takes only C and R/S while a program runs, slices included (firmware/app.c, "only C and R/S, which
  interrupt (UG p.13-19)"). The core alone doesn't refuse between slices, because `c->running` is 0 at a slice stop.
  So the guard below covers phase 2 too: a core caller that edits between slices gets the same end.
- **CLPGM run as a program line:** unreachable. AB_CLPGM is in ab_line_ok's not-a-line set (state.c), so no program
  holds it and no image loads one. calc.c's exec case for it stays as dead code, named in the build.
- **rbase after CLEAR PGM** (abacus: "rdepth 0 with rbase still 1"): the drop clears both. Without a waiting SOLVE,
  prog_clear sets rbase 0 beside rdepth 0, in the same change.

## Where it goes

One helper, `prog_edited(c)`, called once at the end of each successful prog_insert, prog_delete and prog_clear:
`if (c->susp.kind && c->solve_phase && c->fn_eqn < 0) ab_run_drop(c);`. Plus the rbase line in prog_clear.
- **The guard is not the load's predicate, and needn't be.** The load drops a begun solver only when its function or
  unknown can't be (112). The edit ends a begun solver whenever its function is a program, because the program
  changed. What makes them agree is the end itself: both call ab_run_drop. So a state an edit leaves is one the load
  takes with nothing dropped, and the walk's reload checks exactly that. Phase 2 is in the guard: the keys can't
  reach it (above), but a core caller between slices can.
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
