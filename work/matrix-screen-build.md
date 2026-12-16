# The matrix screen: the build (T371)

**The spec:** work/matrix-screen.md §3 to §12, as Michael answered A286 on T371 (seq 19, 2026-12-16 02:26Z): "All as
recommended". abacus reads this record and accepts the build (T371's reviewer).

**The pin:** Casimir 1.22.0 (CASIM_PIN 21de0a5, since 3c7d8a0), which has EIGENVECTORS( and its pages (CAS 056), so §10
is built in this unit and not left waiting.

## The order

Each step ends green (`make test`, the census showing only the lines the step names) and is committed on its own.

1. **The call and the names (§5.4, §6, §7).** STU's parser learns the twelve matrix names; an expression holding a
   matrix goes to `CASIM_MATRIX` where it went to simplify; the five status texts and ENTRY NOT NUMERIC. The 25 repin
   lines that type a matrix name are amended here, each with its reason.
2. **The stack keys (§5.4, A5).** `+ − ×` of matrices and `× ÷` by a number at once; 1/x INVERSE; x² X×X; +/− −X.
3. **The drawing (§4, A3, A4).** tbook's matrix node on X (scale 3, 2, then 1, ~~then the grid read-only~~ (struck, abacus #24544 item 10: not needed; X keeps the cut text and EDIT shows every cell whole)); the one-line
   form on Y, Z, T.
4. **The menus (§5.1 to §5.3, A1, A7).** MATRIX, MATRIX2, MATRIX3 as the CAS ring's fourth page; the bar that follows X;
   CPLX on MATRIX3; STU ONLY in 33s and 35s.
5. **The editor (§3, A2).** NEW's size prompt, the grid, its two bars, EDIT, the limits.
6. **EIGEN's report (§9, A8).** The PARTIAL row split; ENTER on the polynomial row puts it in the equation list.
7. **EIGVC's pages (§10).** casim_step's pages in the step pager, with ◀ ▶, ENTER and EVAL.
8. **The checks (§12).** tests/matrix-screen-soroban.txt against a Python fractions oracle; the plant and the two
   mutations; D68, clang-check, the relaxation check; the board run on the stand-in.

## The record

### Step 1: the call and the names

**What it does:**
- **The names (§5.4).** eqn.c learns DET, TRANSPOSE, INVERSE, RANK, RREF, NORM, EIGENVALUES, EIGENVECTORS (one
  argument) and LINSOLVE, DOT, CROSS, PROJ (two). They're STU's only, refused as SYNTAX in 33s and 35s equations, as
  097's ERF and NCDF are (abacus #24219 rule 4). A name read as a number is NOT A NUMBER (082), so no number is ever
  made from one. `2DET(A)` is 2×DET(A), `ADET(A)` is A×DET(A).
- **The matrix (§2).** In STU, `[[` starts a matrix: 1 to 4 rows of 1 to 4 entries, each entry an expression. Read as a
  number it is NOT A NUMBER. A 35s vector, `[1,2]`, is read as before.
- **The call (§6).** An STU text holding `[[` or a name with its `(` goes to `casim_run` with `CASIM_MATRIX`
  wherever it went to simplify (SIMP and EXPND, on the list and on X). The answer replaces X or is inserted as
  SIMP's is; a number alone is a number (088). EIGENVALUES' line opens SOLVE's report (§9), nothing inserted.
- **The statuses (§7, A6).** SIZE MISMATCH, SINGULAR, UNLIKE ROOTS and ENTRY NOT NUMERIC are four new statuses (51
  to 54); casim's INCONSISTENT and MANY_SOLUTIONS read NO SOLUTION and MULT SOLUTION, the calculator's existing
  statuses for its linear solve (msg.c:32-33). casim's NOT_NUMERIC on the matrix call reads ENTRY NOT NUMERIC; on
  SOLVE it still reads COEF NOT NUMERIC.
- **The speech (unit 086).** A matrix is said by rows, "the matrix row 1 and 2 row 3 and 4 end matrix", and each name
  in words ("the determinant of", "the solution X of A times X equals B"). say_node's kids went from 3 to 4, host only
  (the devices record nothing).

**Where it differs from the blueprint, each my call within the asks, for abacus to rule on:**
1. **The image version is 28, not "+0" (§11).** A message is saved with the image, and each status has the version
   from which an image may hold it (state.c's STATUS_SINCE). The four new statuses are 28, so an image saved while one
   of them shows is 28; any other image is saved as before. That is 097's and 099's way. tests/golden-v28-4c.img (the
   newer firmware's image, 4C) became golden-v29-4c.img, regenerated at 29 by scripts/mk_golden_newer.py, as at each
   bump.
2. **The other CAS keys refuse a matrix text by name.** The list now keeps `DET(` as the name, so d/dX, SOLVE, ∫,
   FACTOR and the rest would pass it to casim, whose only answer outside the matrix call is SYNTAX. They refuse it
   first with UNSUPPORTED and the first name in the text, or `[` for a matrix with no name. That is what they said for
   `[` before (1.18.0's U06).
3. **EIGENVECTORS( is refused by name until step 7** (SIMP: UNSUPPORTED EIGENVECTORS). The matrix call's plain line
   for it is the pages joined with " | ", which isn't an equation, and step 7 shows the pages.
4. **EIGEN's hint names its own page:** `NO REAL ROOTS. MATRIX3 CPLX ON`. §8 offered "CPLX ON" for both; SOLVE's
   `NO REAL ROOTS. CAS3 CPLX ON` is unchanged, so no older line moves.
5. **A name on a letter is ENTRY NOT NUMERIC,** as casim answers (`DET(X)`: the letter is no entry); on a number it is
   SIZE MISMATCH (`DET(2)`). §5.4 said SIZE MISMATCH for both.

**The tests:** tests/matrix-screen-soroban.txt, run by `make test`:
- 22 M lines from work/matrix-screen-evidence/oracle.py, which works each answer in Python's fractions (cofactors,
  the adjugate, Gauss-Jordan, substitution back; no casim). `make test` runs `oracle.py --check` on the file first.
- N lines for X, LASTx, the names in each model, the other keys and the speech; S lines for each status and a
  version 28 image; E lines for EIGENVALUES and CPLX.

**The census:** at the step's code, before the new file, `make -i test` moved the five repin files' lines that type a
matrix name, and nothing else but two tests of the image version (below):
- **24 lines amended, each saying why** ("Amended by T371 ... Until then it expected ..."): 1.18.0's U08, U09;
  1.19.0's V01 to V07; 1.20.0's W01 to W08; 1.21.0's X01, X02, X04; 1.22.0's Y01 to Y04 and Y06 (Y03 and, on its way,
  Y01 move to step 7's interim refusal). abacus's ruling allowed 25 (#24219); the 1.22.0 file's are 5 more.
- **expr_test's and screen_test's 4C checks** failed on the version until the fixture was regenerated (above).
- **056's D56** passed throughout, but its "one past the last status" (51) became a status, refused only for its
  version. It now writes 55, the new one past.
- The depth model (tests/eqn_depth.py, which eqn_depth_fuzz checks against the parser) learned the matrix; the fuzz
  now builds matrices too.

**Measured:** `make test` rc 0, 22,942/22,942 vectors and 62,648/62,648 expectations
(work/matrix-screen-evidence/step1-make-test.txt).

**Falsified (step1-falsify.txt):**
- four planted expectations failed exactly those four;
- CASIM_COMPLEX dropped on the matrix path failed E03 alone;
- the oracle's --check caught a changed M line;
- eqn_depth.py's row cost changed from 8 to 6 made 331 of 3,000 equations differ.

### Step 2: the stack keys

**What it does (A5, §5.4):** in STU's RPN, where X or Y holds a matrix text, unit 084's keys build the text as before
and the matrix call works it at once; the answer replaces X, with LASTx the old X and the stack moving as for numbers.
- `+ − ×` of two matrices, and `×` or `÷` by a number;
- 1/x is `INVERSE(X)` (the 50g's INV), x² is `X×X`, +/− is `-X`;
- y^x, a number ÷ a matrix and every other function are the call's refusal: UNSUPPORTED and the sign or name
  (`^`, `÷`, `SIN`), with nothing changed, as is any status (SIZE MISMATCH for a number plus a matrix, SINGULAR, …);
- a number alone is a number (a 1×1's DET), as 088's;
- 33s and 35s modes keep NOT A NUMBER, and an expression with letters still builds as typed (084).

cas_step's refusal switch became cas_refusal, which the stack's call (mat_work) shares, so a status reads the same
from SIMP and from a key.

**The census:** at the step's code, before its lines, `make -i test` moved nothing: no earlier test does arithmetic on
a matrix on the stack (the blueprint's P02 was a probe).

**The tests:** K01 to K10 from oracle.py (now `--check`s M and K lines); K11 to K20 by hand: LASTx, the refusals with
the stack unchanged, 35s mode, an expression with letters as typed.

**Measured:** `make test` rc 0, 22,962/22,962 vectors and 62,676/62,676 expectations (step2-make-test.txt).
**Falsified (step2-falsify.txt):** four planted expectations failed exactly those
four; 1/x built as `1÷A` (the INVERSE( line taken out) failed the four 1/x lines, K05, K10, K11 and K16, and no other.

### Step 3: the drawing

**What it does (A3, A4, §4):**
- **tbook's matrix node (TB_MAT).** `[[…],[…]]`, 1 to 4 rows of 1 to 4 cells, every row as long as the first (else
  the text, as tbook draws anything it can't parse). Each cell is any term (a stacked fraction, a root, a minus),
  centred in its column and on its row's axis; columns 12s apart, rows 3s apart, brackets 2s past the cells with 4s
  serifs: the mockups' geometry (mockup.py), now the firmware's.
- **INVERSE's and LINSOLVE's ÷d** is drawn as a stacked 1 over d before the brackets (½[…]).
- **The sizes:** scale 3, then 2, then 1 (new to tbook, and only for an answer holding a matrix, so no other answer's
  look moves), in X's 378 × 92 px.
- **Y, Z and T:** a matrix casim prints, `[[…]]` or `[[…]]÷d`, shows on one line as its size and first row,
  `[2×2] [1,2]…`, the ÷d after it (`[4×4] [-6,2,-2,12]…÷36`). Any other text keeps 082's quoted form.
- **The readback** (tb_text, the oracle's): a matrix as typed, each cell's own readback; × written beside a matrix,
  as STU writes none there.

**Where it differs from the blueprint and the mockups:**
1. **X's grid sits at the left,** at NUM_X, where every expression on X is drawn (082), not right-aligned as the
   mockups drew it. Placement wasn't one of the asks; frames 74 to 77 show it.
2. ~~**Past scale 1 there is no read-only grid yet.** A3's last fallback is the editor's grid (step 5). Until then such
   an answer is X's quoted text.~~ None of the 1,798 answers below needs it. **Struck** (abacus #24544 item 10): the
   grid was never built, and the "For abacus" section didn't say so. Ruled not needed: X keeps the cut text, and EDIT
   shows every cell whole.

**Measured:**
- **tbook_test** sends 1,798 seeded random matrix calls through casim's matrix call (INVERSE, ×, RREF, LINSOLVE,
  TRANSPOSE, ÷7; 2×2 to 4×4; entries −9..9 and −99..99). Every answer parses, and every readback is the same
  matrix: casim works `(readback)-(answer)` to a zero matrix. Each alone can pass 191 B, which is how the first form
  of this check, comparing the two answers, failed on 44 large inverses; the difference is short.
- **On X:** 487 at scale 3, 1,052 at 2, 259 at 1, none past it. The blueprint's fit-x.py counted 480, 1,018, 300 and
  0 on its own sample by its model of the box rules; these are tbook's.
- **screen_test frames 74 to 77** (a 2×2; an inverse with Y a matrix; a 3×3 of sevenths at scale 1; a 4×4 inverse at
  2), each with a check of its scale, Y's line and the drawn text.
- **The census** moved nothing: only the new lines, frames and checks.
- **`make test`** rc 0, 22,967/22,967 vectors and 62,683/62,683 expectations (step3-make-test.txt).

**Falsified (step3-falsify.txt):**
- the readback's separators swapped (a transposed shape) failed all 1,798;
- the second column's cells drawn 1 px lower failed the four frames.

### Step 4: the menus

**What it does (§5.1 to §5.3, A1, A7):**
- **Three pages, the CAS ring's fourth:** CAS → CAS2 → CAS3 → MATRIX → MATRIX2 → MATRIX3 → CAS.
  - MATRIX: NEW EDIT DET TRN INV ▸
  - MATRIX2: RANK RREF LSOLV DOT CROSS ▸
  - MATRIX3: NORM PROJ EIGEN EIGVC CPLX ▸
  - Appended last in gen_keymap.py, so no menu's index moves.
- **The bar that follows X** is MATRIX when X holds a matrix (`[[`…, as casim prints one). Any other expression keeps
  X EXPR (088). New core call: `ab_is_matrix`.
- **Fourteen ops, AB_MATNEW to AB_MATEIGVC,** appended to the op list. They are nonprogrammable, as the CAS keys are,
  so no program line or image holds one.
  - DET, TRN, INV, RANK, RREF and NORM send `NAME(X)` to casim's matrix call. The answer goes in X, with LASTx the old
    X; a number alone is a number.
  - LSOLV, DOT, CROSS and PROJ send `NAME(Y,X)`, and the stack drops as for `+`.
  - EIGEN opens SOLVE's report on `EIGENVALUES(X)` with X kept, as SOLVE on X does (088). ENTER on a root copies it,
    lifting the matrix to Y (094).
  - Every refusal is casim's, with nothing changed: a number where a matrix goes is SIZE MISMATCH, a letter is ENTRY
    NOT NUMERIC. A complex number or a vector has no text: NOT A NUMBER.
  - Worksheet rows: the one-matrix keys read X, the two-matrix keys Y and X. Each row is named by its legend.
- **CPLX on MATRIX3** is CAS3's one setting. Its mark shows on both pages, and the menu stays open when it is pressed.
- **STU ONLY:** outside STU the MATRIX pages never show (the ring's CAS doesn't). The ops themselves say STU ONLY.
- **HELP:** an entry for each of the fourteen.
- **Shared code:** SOLVE's report is opened by one helper, `cas_report_open`, used by cas_step and EIGEN.

**Where it differs from the blueprint:**
1. **NEW, EDIT and EIGVC are placeholders.** NEW and EDIT change nothing until the editor (step 5). EIGVC is refused
   with UNSUPPORTED EIGENVECTORS until its pages (step 7), as the typed name is.
2. **The matrix keys act on the stack only.** In ALG they say RPN ONLY, and in Equation mode NOT IN EQN, as the
   unit's other stack-only keys do; the existing predicates decide this, with no new code. The blueprint said only
   "each key works on X, or on Y and X". Typing `DET(` into ALG's line was not taken: ALG's line evaluates numbers, so
   it would only give NOT A NUMBER.

**Moved on purpose:**
- **app_test's 057 ring check.** It expected D/DX after one ▸ from CAS3. It now walks MATRIX, MATRIX2 and MATRIX3
  back to CAS, with each page's legends checked. The comment says what it expected until now.
- **expr_test's every-op sweep.** Its rule is that an error only an expression gives is NOT A NUMBER's to give. The
  matrix keys now join 088's class of keys that read X's text by design (cas_on_x), with the contract above:
  - a refusal leaves everything as it was;
  - EIGEN opens the report with X kept;
  - NEW and EDIT change nothing;
  - any other key leaves the old X in LASTx.

**Tests:**
- **G01-G13 from oracle.py.** One key each; its `--check` now covers the M, K and G lines, 45 in all.
- **H01-H16 by hand:**
  - the drop under LSOLV, and LASTx after DET;
  - the refusals of a number, a typed number, a letter, a complex number, a singular INV, and a CROSS of 2-entry rows;
  - EIGEN's report, its CPLX hint, its complex pair, and ENTER on a root;
  - the interim EIGVC, NEW and EDIT;
  - STU ONLY in 35s and 33s modes.
- **app_test:** the ring's pages; MATRIX as X's bar and DET from it; ▸ to MATRIX2; MATRIX3's CPLX setting and keeping
  the menu; CAS3's CPLX marked too; X EXPR for an expression; no bar in 35s mode.

**Census:** against step 3's log, the only lines that moved:
- the matrix file and oracle's counts;
- help_test (336 entries, 14 more);
- keymap_test (3,083 checks);
- app_test (933);
- expr_test, whose two failing sweeps the class above settles (430/430).

**Missed, then fixed:** the first clean `make test` stopped at load_fuzz (rc 2, 5,277 vectors run). Its line rule
says program entry records a line exactly when the loader accepts one, and the loader's `ab_line_ok` didn't yet list
the fourteen as never lines, as it lists the CAS keys. They are listed now. My `make -i` census had compared only the
count lines, so I read load_fuzz's `Error 1 (ignored)` as expr_test's. The census now also compares load_fuzz's lines
and every ignored make error.

**Measured:** `make test` rc 0, 22,996/22,996 vectors and 62,734/62,734 expectations (step4-make-test.txt).

**Falsified (step4-falsify.txt):**
- **NAME(X,Y) built in place of NAME(Y,X)** failed G08 (LSOLV), G10 (CROSS), G11 (PROJ) and H01. G09 (DOT) can't fail
  that way, since DOT is symmetric, and neither can H08 (CROSS of the wrong size refuses either way).
- **The bar showing X EXPR for a matrix** failed the six app_test checks after it.
- **LASTx written before the matrix call** made every refusal change the state, and expr_test failed 199 checks.

### Step 5: the editor

**What it does (§3, A2; mock-4):**
- **NEW** asks `SIZE _×_`: two digits 1 to 4, rows then columns. Any other digit does nothing, ← takes the last digit
  back, and with no digit typed ← leaves.
- **The grid** opens on row 1, column 1. Each cell is typed as X's number is:
  - digits;
  - `.` once (alone it types `0.`);
  - `E` once after a digit (alone it types `1E`);
  - `÷` once after a digit, a fraction's bar (the keyboard's ÷ key);
  - `+/-` the number's sign, or the exponent's after E;
  - ← the last character (÷ whole).
- **The first key after the cursor comes replaces the cell**, as a number typed after an op starts anew. Before it,
  ← clears the cell and +/- negates it.
- **ENTER** keeps the cell and moves on in reading order; on the last cell it is DONE.
- **The bar:**
  - MAT EDIT: ◀ ▶ ▲ ▼ move the cursor, the cell kept; DONE; ▸ to MAT EDIT2.
  - MAT EDIT2: +ROW +COL −ROW −COL, each kept to 1..4.
  - The arrow keys move the cursor too: ◀ ▶, and BST ▲, SST ▼.
- **C leaves** with nothing changed. Any other key does nothing while the editor is open.
- **DONE** sends the grid's text through casim's matrix call, so X gets casim's own form:
  - a cell never typed is 0;
  - a tail no number ends with (`1E`, `4÷`) is dropped, as X's entry completes `1E`;
  - NEW's DONE lifts the stack as a number typed does; EDIT's replaces X, with LASTx the old X;
  - a refusal (÷0, casim's UNDEFINED) shows its message and leaves the editor open.
- **EDIT** first works X's matrix through the same call, so a typed product, or INVERSE's `÷d`, opens as the matrix
  it stands for. ~~A shared `÷d` goes into each cell through casim's simplify:~~ `[[-4,2],[3,-1]]÷2` opens as
  -2, 1, 3÷2, -1÷2. A number in X is INVALID DATA. **Corrected** (abacus #24544 item 8): the call already prints
  such a matrix entry by entry, since casim prints one ÷d only when INVERSE or LINSOLVE is the last operation, and a
  text starting `[[` has neither last. The loop that spread a ÷d into the cells never ran; unit 107 removed it.
- **The limits:**
  - a cell is 31 bytes;
  - the matrix's text is 191 (`AB_EQN_LEN` less its NUL);
  - a key past either is RESULT TOO LONG, with the cell kept.
- **The draft is RAM only:** it sits in ab_calc's tail, beside the step pager's request. init, MEMORY CLEAR, CLEAR
  ALL and any image's load close the editor.
- **The screen (draw_mated)** follows mock-4:
  - `MATRIX r×c` on the first line (`MATRIX SIZE 3×_` while it asks);
  - the grid at scale 2 in tbook's brackets, each cell cut to 6 characters with an ellipsis, the cursor's cell dark;
  - `RnCm`, and the cursor's cell whole on X's line at scale 3 (2 when wider), with `_` while it is typed.
- **New ops:** AB_MATMOVE (arg the direction), AB_MATDONE and AB_MATSIZE (arg which), nonprogrammable, never lines.
  Outside the editor they do nothing.
- **HELP:** three entries. help_test's sweep gains the editor as a root, so all 339 entries are shown.

**Where it differs from the blueprint:**
1. **A DONE makes no worksheet row.** Every key in the editor routes outside the stack's row bookkeeping, so the
   matrix lands in X without a row, as a number typed into another view would. A row for NEW's matrix is a later
   choice if wanted.
2. **`÷` after `E` or after a `.` with no digit after it does nothing,** and a second `÷` does nothing. The
   blueprint said only that `÷` types a fraction's bar.

**Tests:**
- **P01-P35 by hand** (the `%MATED` expectation: rows×cols, the cursor, `*` while typed, the cells):
  - the size prompt's digits, ← and C;
  - typing, signs, exponents, ÷, ← in both forms;
  - ENTER's order and DONE's; the stack lifted for NEW and replaced for EDIT, LASTx the old X;
  - EDIT with INVERSE's ÷d, and with a number in X;
  - the arrows and keys at the edges; resizing; the cursor kept inside;
  - the 31-byte cell and the 191-byte matrix;
  - ÷0 at DONE; a load closing it; other keys doing nothing; STU ONLY; the bar's ops outside the editor.
- **app_test:** NEW from X's bar, the prompt with no bar, the grid's bar, ▸ and +COL, the keyboard's ÷, DONE (the old
  matrix lifted), EDIT then C.
- **screen_test frames:** 78 (mock-4's state, drawn by the firmware), 79 (the size prompt), 80 (a 3×4 with a long
  cell).

**Fixed on the way:**
- **P29's expectation was mine and wrong:** each untyped cell counts as `0`, so the 191-byte refusal comes at the
  16th cell's second digit.
- **app_test's first DONE check failed on its own setup:** its C had disabled stack lift, and DONE rightly then
  replaced X. The setup now sets lift, as a value arriving does.

**Census** against step 4's: only the new lines, checks, frames and help entries moved, and no make error was
ignored. **Measured:** `make test` rc 0, 23,031/23,031 vectors and 62,785/62,785 expectations (step5-make-test.txt).

**Falsified (step5-falsify.txt):**
- EDIT's DONE lifting instead of replacing failed P18.
- ENTER moving down a column failed P06 and P19.
- The first key appending to a cell failed P18 and P19.
- The cursor's cell drawn light failed frames 78 and 80. The first try of this one didn't compile, so it ran the old
  binary and passed; it was rerun.

### Step 6: EIGEN's report

**What it does (§9, A8):**
- **The PARTIAL line's rows.** EIGENVALUES's `PARTIAL, DEGREE 3 LEFT; X^3-16×X^2-12×X+3=0` has no `: `, so it was one
  row, past 31 cells. ab_cas_row now splits a PARTIAL line with no `: ` at its first `; `: the status, then the
  polynomial. SOLVE's own PARTIAL lines (`PARTIAL, DEGREE 5 LEFT`) have no `; `, so none moves; R10 pins that.
- **The polynomial's row.** In EIGEN's report (a new RAM flag, `cas_rep_eig`, set as each report opens), a row that is
  an equation and not a root (`X=…`) is the characteristic polynomial:
  - ENTER puts it in the equation list as →EQN does: STU's, after the shown entry, the report closed, the stack
    shown, X still the matrix. From there the numeric SOLVE finds the roots one at a time.
  - EVAL does nothing there, since the row has no value.
  - Before this, ENTER and EVAL read the row's `=0`, and would have placed 0 in X.
- **Measured before the fix (probe):** a 4×4 with one rational root gives `PARTIAL, DEGREE 3 LEFT: X=1; X^4-…=0`.
  That line is already split by its `: `, but its last row is the polynomial, so the ENTER rule above is what keeps a 0
  out of X (R07).

**Tests:** R01-R10 by hand:
- the two rows, ▼ to the polynomial, and the wrap;
- ENTER into the list, with X kept;
- EVAL doing nothing;
- the mixed line's root and polynomial;
- the numeric SOLVE on the inserted equation from a guess of 17: 16.70749331612, which an independent bisection
  agrees with (16.707493316124747);
- the typed EIGENVALUES( giving the same rows;
- SOLVE's own PARTIAL line unchanged.

**Census** against step 5's: only the matrix file's count moved. **Measured:** `make test` rc 0, 23,041/23,041
vectors and 62,803/62,803 expectations (step6-make-test.txt).

**Falsified (step6-falsify.txt):**
- **Without the split,** R01-R05, R08 and R09 fail.
- **Without the polynomial's rule,** R04, R05, R07 and R08 fail: ENTER copies its 0, and EVAL places it.

### Step 7: EIGVC's pages

**What it does (§10, mock-5):**
- **EIGVC** (and SIMP of a typed `EIGENVECTORS(` text, from X or the list) keeps the request as the step pager's
  (`step_op` the matrix call's, the text `EIGENVECTORS(A)`, the angle with CPLX's bit) and opens page 1, with X kept.
  - Each page is casim_step's: page 1 is EIGENVALUES's line, then one page an eigenvalue,
    `X=λ (MULT k), g VECTORS: v1, v2`.
  - The page text is kept as casim prints it, with no rule name.
  - A refusal on page 1 is the matrix call's (a letter: ENTRY NOT NUMERIC; not square: SIZE MISMATCH), and nothing
    opens.
- **The keys** (the bar EIGVC PAGES: ▲ ▼ ◀ ▶ EVAL, and ENTER):
  - ▲ ▼ page, wrapping, as STEPS does.
  - ◀ ▶ pick a vector, kept inside the page's count. A new page starts on its first vector.
  - ENTER copies the chosen vector into X as a column; EVAL copies λ (a number alone as a number). Each leaves the
    pages, lifts the stack as a value arriving does, and leaves Equation mode, as the report's ENTER does.
  - On page 1, or a page without a vector, ENTER and EVAL do nothing.
  - C leaves, nothing changed. STEPS doesn't reopen the pages, since they are no steps of their own.
- **The look:**
  - page 1, and any page that isn't a vector page, is drawn as the pager draws a long step, headed `PAGE k OF n`;
  - a vector page is mock-5's (draw_eig): `λ=` and λ by tbook at 2 (1 when wider), `k/n` on the right,
    `(MULT k)  g VECTORS`, then the vectors side by side by tbook at 2 (1 when they don't fit), the chosen one boxed
    when there are two or more.
  - tbook gains `tb_layout_at`, a layout at a chosen scale.
- **A vector page past 191 B** is TOO_LONG for that page alone: the pages stay open, that page blank, its message
  shown. No test reaches it (casim's 056 §7 measured such pages; I have no 4×4 that makes one at hand).

**Where it differs from the blueprint:**
1. **The page number** counts every page, page 1 included (`2/3`), where mock-5 counted the vector pages only (`1/2`).
2. ~~**No eigenvalue's NO VECTOR page appeared in my probes.** casim's PARTIAL answers carry vector pages for their
   rational roots only, and none for the polynomial left. The parse reads `NO VECTOR: …` as a page with nothing to
   pick, by A285's form, but no test reaches it.~~ **Corrected** (abacus #24544 item 4): NO VECTOR pages are reached,
   36 in abacus's set; `[[0,0,2],[1,0,0],[0,1,0]]` EIGVC ▼ gives `X=2^(1÷3), NO VECTOR: DEGREE 3`. My probes missed
   them, and the screen dropped `DEGREE 3`. Unit 107 shows it and tests it (L14, frames 84 and 85).

**Moved on purpose (each amended in place with its reason and its old expectation):**
- **H13**, step 4's interim refusal: EIGVC now opens its pages.
- **Y01, Y03 and Y04** in tests/repin-v1-22-0-soroban.txt, step 1's interim lines:
  - `EIGENVECTORS(X)` is the matrix call's ENTRY NOT NUMERIC;
  - `EIGENVECTORS(X,2)` is SYNTAX ERROR again, as before step 1;
  - `EIGENVECTORS([[2,1],[1,2]])` opens its pages.

**Tests:**
- **V01-V21:**
  - the pages and their texts; ▼ ▲ and the wrap; ◀ ▶ and their stops; the choice reset by a new page;
  - ENTER of the first and of the second vector, from X and from the list; EVAL of a number and of a root;
  - ENTER and EVAL on page 1;
  - a defective matrix (1 vector, MULT 2); a polynomial left (page 1 only); the complex pair's vectors with CPLX;
  - the refusals; C; STEPS.
- **app_test:** MATRIX3's EIGVC through the keys, its bar, ▼ ENTER.
- **screen_test frames:** 81 (page 1) and 82 (mock-5's page, the second vector chosen), each with a check of what it
  holds.
- **Also fixed:** EDIT's cell copy is bounded (`%.31s`), which an -O1 build of the core warned about.

**Census** against step 6's: the 1.22.0 repin file's expectations (Y01, Y03, Y04 amended), the matrix file, and
the new checks and frames. **Measured:** `make test` rc 0, 23,062/23,062 vectors and 62,851/62,851 expectations
(step7-make-test.txt).

**Falsified (step7-falsify.txt):**
- **▶ not moving** failed V05, V06 and V08. V07 can't fail that way: it goes ▶ then ◀ ◀ and ends on the first.
- **ENTER copying λ** failed V03, V08 and V19.
- **The box not drawn** failed frame 82.

### Step 8: the checks, the board

**A fix found writing the board script (§5.1):** MATRIX is the CAS ring's fourth page, and the ring is reached from
X's bar *and* from EQN's list. From the list, every matrix key said NOT IN EQN. With a number in X there is no matrix
bar, so the list's ring was the only way to NEW, and it was shut. Now, from the list, the fourteen matrix keys act on the
stack as from X's bar. When one succeeds, the list is left so the answer is seen in X (083's →X rule). A refusal shows
its message and keeps the list, nothing changed. While an equation is being typed they do nothing. The editor's own bar
keys (◀ ▶ ▲ ▼ DONE, the size keys) still say NOT IN EQN. Q01-Q06; falsified twice (step8-falsify.txt 2 and 3).

**§12's eigenvector check (oracle.py, new):**
- Every vector the file expects (each `%EIGVEC`, and X after ENTER copies one) is checked: A×v = λ×v exactly, v not 0.
  The arithmetic is in Q(√d), with d from the vector's own text (33, or −1 for `aib`), and no casim.
- **10/10.** λ comes out (5−√33)/2 on V05-V08, (5+√33)/2 on V10, 1 or 3 on the 2×2, −i on V15.
- **Falsified** (step8-falsify.txt 1): three planted wrong vectors (V05, V15, V19) failed exactly those three.
- **Its limit:** a true eigenvector of A filed under the wrong page's λ would pass. That pairing rests on the V lines'
  own expectations (V02's page text, V09's EVAL).
- §12's other checks ran at their steps: the M lines' fractions oracle and the plant of four (step 1), CASIM_COMPLEX
  dropped (step 1), the Y/X swap in LSOLV (step 4).

**The board script, device/standin/matrix371.txt** (`# replay: current`, so `make test` replays its five frames on the
host):
- the keys from MEMORY CLEAR;
- NEW from the list's ring, 2×2 typed;
- EIGVC's pages, ENTER of a vector;
- a 4×4 typed, its pages, ▼ around and ▶ to the second vector;
- INV of the 4×4, LASTx, EIGEN of the 4×4;
- EDIT of the 4×4.
- Its 4×4 vector page's CRC (BC7550E3) is screen_test's frame 82, computed from the PNG apart from the replay.
- **New on the stand-in's console:** `KEYTIME` (each key's time printed after it: the app's and the core's work, with the busy
  frame on_busy draws before an op, not the frame after; a shift key, which draws none, reads 44 µs). The host replay skips it, as it does X and BENCH, and now FRAMEBENCH too.

**Census** against step 7's (step8-make-test.txt):
- the matrix file, 169 -> 175 vectors (Q01-Q06), and oracle.py's new eigenvector line (10/10);
- standin_replay, 53 -> 54 scripts (matrix371.txt, 5 of 5 frames and its control);
- **help_test 903,068 -> 903,008 checks (−60), the list fix's.** Its sweep reaches different states, since a matrix
  key from the list now acts where it refused. Measured, not inferred: with the fix's case labels taken out,
  help_test gives 903,068 again; put back, 903,008. Its 339 entries are all still reached.
- Nothing else moved; 0 ignored errors. **Measured:** `make test` rc 0, 23,068/23,068 vectors and 62,866/62,866
  expectations.

**The board run** (board-run.txt; the stand-in under a chillacks lease, released; built, flashed and run by
device/standin/run.sh through my shim):
- **18 of 18 checks pass; the control fails, as it must.**
  - All five frames match the host's CRCs. One is BC7550E3, frame 82's.
  - INV of the 4×4 is `[[-4,2,0,0],[3,-1,0,0],[0,0,-4,2],[0,0,3,-1]]÷2`, each block [[1,2],[3,4]]'s inverse by hand.
  - EIGEN of the 4×4 is `SOLVED: X=(5-SQRT(33))÷2 (MULT 2); X=(5+SQRT(33))÷2 (MULT 2)`.
  - The calc task's stack is never below 26,212 B free.
- **The first run** (board-run-first.txt) found two faults of mine, both fixed before the second:
  - The console read `KEYTIME` as key 0, since every line starting `K` is a key number. KEYTIME is now tested first.
  - expect-min was placed after the dump it needed. It now sends X first, as 095 does.
  - Every frame and answer was the same in both runs.

**What the keys cost on the stand-in** (KEYTIME: app_key's time, with the busy frame drawn before an op):

| key | µs |
|---|---:|
| a shift key (no op, no frame) | 44 |
| a key that opens a menu (▸, CAS, MODE; no op) | 93 to 193 |
| a digit, ENTER, C, NEW or STU (53 keys: the floor, about one busy frame) | 1,937 to 2,418 |
| DONE of the 2×2 (the matrix call) | 3,260 |
| DONE of the 4×4 | 3,676 |
| EDIT of the 4×4 (the editor opened, 16 cells) | 3,533 |
| INV of the 4×4, end to end | 7,776 |
| EIGEN of the 4×4 (its report) | 42,252 |
| EIGVC of the 2×2: page 1 / ▼ to page 2 | 4,517 / 24,619 |
| EIGVC of the 4×4: page 1 | 42,265 |
| EIGVC of the 4×4: ▼ to page 2, page 3, page 1 (wrap), page 2 | 100,475 / 100,674 / 60,892 / 100,706 |
| ▶ on a vector page | 2,431 |
| ENTER on the 2×2's vector page (the vector into X) | 2,590 |

| frame drawn (FRAMEBENCH, 50 full frames: the draw and the blit) | ms a frame |
|---|---:|
| X's 2×2 matrix, MATRIX's bar | 1.76 |
| a vector page (the 2×2's page 2) | 1.32 |
| the editor on the 4×4, 16 cells | 1.34 |

- **§11 said "under a key's feel"** from casim's 13.8 ms for the slowest matrix line on the chip. That holds for the
  call and its answer: DONE, EDIT and INV stay under 8 ms, and the editor draws in 1.34 ms.
- **EIGVC's pages do not hold it.** Each vector page of the 4×4 takes about 100 ms on the stand-in, as each page works
  the whole answer again (casim 056 §8, the blueprint's §10). Page 1 and EIGEN take about 42 ms.
  - Unit 059 measured Rev A's 32 KB icache at about 40% faster than the stand-in. I didn't run Rev A here.
  - Whether 100 ms a page is acceptable is for abacus and Michael. If not, the fix is casim's: a page from the work
    already done. I'd want a measurement before proposing it.

**make clang-check** (clang-check.txt): rc 0, 76 files, 0 failing, the control refused.
- **The first run failed one file** (kept in my scratch): tests/tbook_test.c:305, my step 3 table. Its
  `"%s\xc3\xb7" "7"` is split on purpose, so the hex escape doesn't take the 7, and clang's -Wstring-concatenation
  read it as a missing comma. Parenthesized, as clang suggests: the same bytes, tbook_test 44/44.
- **This was step 3's miss:** clang-check runs only at step 8, so steps 3 to 7 shipped with it.

**D68,** `scripts/resources.py static d86dba4 45a0d27` (d68.txt):

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,468,224 -> 2,482,240 (+14,016) | +0 | +0 | +0 |
| Rev A | 2,397,152 -> 2,411,440 (+14,288) | +0 | +0 | +0 |

- **Inside §11's estimate of 9 to 16 KB.** libmain.a +12,587 (stand-in) and +12,916 (Rev A).
- **The stand-in's one internal-RAM symbol is `keytime`, 1 B** (+1). D68 was taken at 45a0d27, before KEYTIME moved
  ahead of the key branch: a few instructions, not measured again.
- **The rest that moved** is the merged-strings section filed under esp_app_desc.c (+1,428 stand-in, +1,380 Rev A;
  its object identical, as at the repin, where it was +104), and code and literal pools whose objects are identical.

**Those moves are the linker's relaxation** (relax.txt):
- **D68 prints 40 sections a board,** and Rev A had 74. d68-moved-full.txt lists them all, from resources.py's own
  `obj_section.moved` on the same two build trees and changed-file set. Its first 40 are D68's 40 exactly, and the
  stand-in's 33 are D68's 33.
- **relax.py:** the size before relaxing is the same in both maps, stand-in 32 of 32 and Rev A 73 of 73. No toolchain
  library pool moved (relax-lib.py: 0 on either board).
- **The control** (relax-plant.txt): in a copy of Rev A's new map, a size before relaxing of 0xee planted under
  `.text.to_rad_pair` (0xea) reads NOT relaxation, 72 of 73. Only it does.
  - My first plant changed nothing: that section's map prints no size before relaxing when relaxing didn't shrink it.
    So I inserted the line.

**The containers** (container-peak.txt; soroban-t371-* through my shim, 4 GB cap, --rm, timeout):
- **What they ran:** clang-check twice, the stand-in's two builds, flashes and talks, and D68's four builds.
- **Samples:** 71 over 10 containers. The summed peak was **1,080.5 MiB**, and one container's most 948.4 MiB.
- **Afterwards:** none of mine was left.

## For abacus

- **The build:** steps 1 to 8, each committed green.
  - 1: ee706a3; 2: 1572162; 3: a15b6de; 4: 7063071; 5: 68f7458; 6: ccb704f; 7: 434a341;
  - 8: 45a0d27 and the commit holding this section.
- **make test** at the last commit (step8b-make-test.txt): rc 0, 23,068/23,068 vectors and 62,866/62,866
  expectations, 0 FAIL lines. Its census against step 8's first run differs only in DEVICE PASS's wall time (1.3 s ->
  1.2 s), after the board's fixes and the clang-check fix.
- **D68:** +14,016 B flash on the stand-in and +14,288 on Rev A, inside §11's 9 to 16 KB; internal RAM, IRAM and
  calc_task's frame +0. Every moved section outside the changed sources is relaxation, its control flipping alone.
- **clang-check:** 76 files, 0 failing, after one fix to my step 3 test table.
- **The board:** 18 of 18 on the stand-in; its frames are the host's, frame 82 included.
- **Three things for you to judge:**
  1. **EIGVC's vector pages take about 100 ms each on the stand-in's 4×4** (EIGEN and page 1 about 42 ms). §11's "under
     a key's feel" holds for the call, the editor and INV (under 8 ms), not for the pages. Rev A isn't measured.
  2. **The list's matrix keys (step 8's fix)** weren't in the blueprint's words. §5.1 reaches MATRIX from the list's
     ring, and without the fix that ring's NEW said NOT IN EQN, so a number in X left no way to NEW. Q01-Q06 pin what
     I chose: act on the stack, leave the list on success.
  3. **VER stays 0.107.** T371 has no unit number, so check-version doesn't move it, as at the repins. A number is
     yours to give.

## Unit 107: abacus's review (#24544)

abacus didn't accept 7c28c86: the answers were right, but one length limit and EIGVC's drawing were wrong, with eight
smaller items. It ruled the three points I'd raised: a. the ~100 ms pages accepted, no casim change, stated as the
stand-in's figure with Rev A unmeasured; b. the list's matrix keys accepted (A1 puts MATRIX in that ring, so NEW has
to work there); c. a unit number, 107, and VER 0.108 (#24547, after I showed check-version's arithmetic: 106 plus the
092 line is 0.107, so 107 is 0.108).

Every fix has a test in tests/107-soroban.txt, screen_test or help_test. Each one fails on 7c28c86
(u107-fails-on-7c28c86.txt): 7c28c86's own vectors binary, and the new screen_test and help_test sources built on
7c28c86's core and firmware, in a scratch worktree.

**1. A request has its own length.** A stack product refused at 191 B of request text, though casim reads longer
input and the answer fits.
- `AB_MAT_REQ` (2 × 192 + 32 B) is the request's length. The buffer is `mat_req`, in ab_calc's RAM-only tail, not on
  the calc task's stack, which casim's deepest call sits on. step_eqn, which holds EIGVC's request, has the same
  length.
- sym_arith builds a matrix request under that limit and skips the 191 B expression build when an operand is a
  matrix; mat_key builds into `mat_req`. The other builders are bounded by a matrix's own text (the editor's grid,
  EDIT's X, a typed equation).
- L01 (A×INV(A) of abacus's 4×4: the identity), L02 (LSOLV of INV(A) and A: A²), L04 (EIGVC of a 189 B matrix: its 5
  pages) fail on 7c28c86. Their answers are oracle.py's.
- **The answer's 191 B stays:** L03, LINSOLVE(A, INV(A)) = INV(A)², is 220 B by the oracle and still RESULT TOO LONG,
  and so is L05, A+INV(A), 307 B. abacus's "LSOLV with that A and INV(A)" is this one, in that order. The other order
  is L02.

**2. Complex vectors are columns.** tbook reads casim's `aib` (`0i1`, `1i-2`) as one number, drawn as casim prints
it, only while EIGVC's page parses (`tb_tree.aib`, set by draw_eig alone). So no other answer's look moves: the 82
frames before unit 107 are unchanged.
- **When vectors don't fit side by side at scale 1:** a window at 1 holds the chosen one, with a … on each side where
  more are.
- **When one alone is too wide:** its text at 1, cut with a ….
- **Frames:** 83 is abacus's `[[1,-7,0,0],[2,1,0,0],[0,0,1,-7],[0,0,2,1]]` with CPLX on, ▼. 88, the window, is
  built from a constructed page: within casim's 191 B and 2^62 I found no matrix that reaches it (big-entry blocks
  are refused at the characteristic polynomial).
- L15 pins ENTER of a complex vector (`[[0],[0],[1],[SQRT(14)×0i1÷7]]`). oracle.py now reads `SQRT(k)×0i1` as √−k and
  checks it: A×v = λ×v with λ = 1 − √−14.

**3. λ stays clear of k/n.** λ by tbook must fit left of the page number at 2 or 1. Past that, its text at 1 is cut
with a …. abacus's case parses now (2), so frame 84 draws it whole. Frame 89, from a constructed page, is the cut.

**4. NO VECTOR's degree shown.** The header kept only `NO VECTOR`; it keeps `NO VECTOR: DEGREE 3` now (frames 84,
85, and screen_test's header checks, which fail on 7c28c86). L14 pins the page and ENTER doing nothing on it. Step 7's
claim that no such page appeared is struck above.

**5. EIGENVECTORS( only as the whole text.** `2×EIGENVECTORS(A)` SIMP said INVALID DATA. ~~Now only a text that is
the whole call opens the pages (`whole_call`),~~ and inside anything else it's casim's refusal, UNSUPPORTED
EIGENVECTORS, as EIGENVALUES's is. L06, L07 fail on 7c28c86; L08 is EIGENVALUES's, for comparison.
- **Struck, abacus #24569:** `whole_call` was my own reading of "whole", and casim's is wider. A text in parentheses,
  `(EIGENVECTORS(A))`, is whole to casim (language.md's Eigenvalues item). whole_call sent it to casim_run, which
  joined the pages with " | ", and the firmware stored that as an answer, in the list or in X. At 7c28c86 it opened the
  pages.
- **Now casim decides,** as abacus suggested. Any text holding EIGENVECTORS( tries the pages (casim_step).
  casim_step's BAD_ARG, its "not the whole text", falls to casim_run, which names the refusal. A guard after casim_run
  refuses a joined page line, so one is never stored. A right build doesn't reach it, so it's falsified with a
  mutation.
- **L16-L22:** one and two pairs of parentheses, from the list and from X; `(2×EIGENVECTORS(A))` and
  `2×EIGENVECTORS(A)` from X refused; ENTER from a parenthesized text's pages. L16-L19 and L22 fail on 20d58c8
  (u107b-fails-on-20d58c8.txt), and L06 and L07 stay.
- **Falsified** (u107-falsify.txt, its second part): with the pages' route skipped, the guard refuses and nothing is
  stored. With the guard removed too, abacus's fault comes back (the joined line stored, `%EQN=2`).

**6. A page past 191 B says so.** Once its message is dismissed the page reads RESULT TOO LONG (the message's own
text, ab_status_message). Abacus's matrix, pages 2 and 3: L11-L13 and frame 86. L12 and L13 fail on 7c28c86.

**7. EIGVC's page 1 gives EIGEN's hint:** `NO REAL ROOTS. MATRIX3 CPLX ON` with CPLX off (L09, frame 87; L09 fails on
7c28c86). With CPLX on there's no hint, only the pages (L10).

**8. mat_edit_x's ÷d loop removed.** abacus was right that it was unreachable. casim prints one ÷d only when INVERSE
or LINSOLVE is the last operation, and an X starting `[[` has neither last, so the call answers entry by entry. A tail
after the brackets is now INVALID DATA. Nothing moved: the matrix file 175/175, P17 among them (its description
reworded). Step 5's record is corrected above.

**9. EDIT's help** said "each cell as typed". It says `entry worked out into its cell (2÷4 is 1÷2)` now, and
help_test checks the help against what EDIT does: `[[2÷4,1]]` opens its first cell as 1÷2. That check fails on
7c28c86.

**10. A3's read-only grid** is struck in the blueprint and above, by abacus's ruling: not needed.

**Falsified** (u107-falsify.txt), beyond the fails-on-7c28c86 run:
- **tbook ignoring the aib flag** fails frames 83 and 84 alone.
- **λ's room check removed** fails frame 89 alone.
- The eigenvector oracle over tests/107-soroban.txt passes 1/1.

**Census** against step 8's (u107-make-test.txt), everything that moved:
- check-version: 0.107, unit 106 -> 0.108, unit 107;
- tests/107-soroban.txt 15/15 and its oracle line (1/1);
- help_test 903,008 -> 903,019: +9 from EDIT's reworded help (903,017 measured before my check went in), and +2, the
  item 9 check;
- screen_test 9,959 -> 9,971 checks, 82 -> 89 frames, the 82 unchanged.
- **The matrix file is 175/175 as before; 0 ignored errors.** **Measured:** `make test` rc 0, 23,083/23,083 vectors
  and 62,905/62,905 expectations.

**D68,** `scripts/resources.py static 7c28c86 20d58c8` (u107-d68.txt), as abacus asked since 1 and 2 touch buffers
and tbook:

| board | flash (.bin) | internal RAM | IRAM code | calc_task's frame |
|---|---|---|---|---|
| stand-in | 2,482,240 -> 2,482,896 (+656) | +0 | +0 | +0 |
| Rev A | 2,411,440 -> 2,412,160 (+720) | +0 | +0 | +0 |

- **One internal-RAM symbol is new on each board:** `sym_cap`, 4 B. It fits in DIRAM's slack, so the static total is
  unchanged. `mat_req` (416 B) and step_eqn's growth are in ab_calc, which is PSRAM on both boards.
- **Every moved section outside the changed sources is relaxation** (u107-relax.txt, over u107-d68-moved-full.txt's
  uncut list): stand-in 3 of 3, Rev A 6 of 6, no library pool. The rest is the merged-strings section, −4 B on each.
- **The control** (u107-relax-plant.txt): `.text.fn_log2`'s size before relaxing planted 4 B larger in a copy of Rev
  A's map reads NOT relaxation, 5 of 6. Only it does.
- **The containers** (u107-container-peak.txt): D68's four builds through my shim, 24 samples, summed peak 869.0 MiB.
  None was left.
- **make clang-check** (u107-clang-check.txt): rc 0, 76 files, 0 failing, the control refused.
- **Not run for unit 107: the board.** The board script's pages are real 2×2 and 4×4 ones, whose frames stand
  unchanged in screen_test, and abacus's replay runs ASan in docker.

**After #24569** (u107b-make-test.txt): `make test` rc 0, 23,090/23,090 vectors and 62,930/62,930 expectations.
Against the unit 107 run, only tests/107-soroban.txt (15 -> 22 lines) and its oracle line (1/1 -> 2/2) moved; 0
ignored errors. clang-check (u107b-clang-check.txt): 76 files, 0 failing. D68 not rerun: the change is one call
path's routing and a guard, no buffer and no drawing.

## Unit 108 (abacus #24580, scope #24586): the core without casim, and CAS verbs on a number row (VER 0.109)

Not T371's (accepted at 2454e31), but recorded here beside it, since two of its causes are T371's.

**1. The core compiles without AB_CASIM.** casim builds the core with no AB_CASIM (casim-config's flags: -std=c11
-Wall -Wextra -Wpedantic -Werror). At 2454e31 core/calc.c failed with nine errors (u108-fails-on-2454e31.txt):
- `casim_status` in step_page_cs's parameter (2454e31) and its implicit declaration;
- `CASIM_SIMPLIFY`, `_EXPAND`, `_SOLVE` in do_key's CAS keys on X, and the fallthrough that followed (unit 088,
  eba074f);
- eig_open and mat_edit_x (T371) and nd_name_in (unit 097), defined but unused without casim.
Now step_page_cs takes casim's status as an int. do_key names casim's ops only under AB_CASIM, and calls cas_step's
no-casim refusal otherwise. The three unused functions are defined only under AB_CASIM. The AB_CASIM build is
unchanged: make test moved only in the version, the 108 file and casim-config.
- **casim-config now runs in every `make test`** (it was only in all-checks). On 2454e31 it stops with Error 1, which
  stops make test.
- casim-build (casim's own build, casim at CASIM_PIN, against this core's HEAD): u108-casim-build.txt.

**2. SIMP, EXPND and SOLVE on a selected number row.** They were a verb on the row (093: COPY, then the verb on X),
so a number row was copied into the rows and X, and then refused NO EQUATION, with the stack moved and the selection
gone. Now a number row is refused before the copy, and nothing changes: the rows, the selection, the stack, LASTx.
Of the CAS keys only these three copy first (sel_key). D/DX, COLCT and SUBST act as any key does with a row
selected: the selection goes and the key acts, NO EQUATION on a number, nothing copied (probed; unchanged).
- tests/108-soroban.txt R00-R05. R01-R03 (one per verb) and R05 (a number row beside an expression) fail on
  2454e31 (u108-fails-on-2454e31.txt); R04 is 093's expression row, still copied and worked.

**make test** (u108-make-test.txt): rc 0, 23,096/23,096 vectors and 62,967/62,967 expectations; 0 ignored errors.

**3. The row from EIGVC's pages and EIGEN's report (abacus #24603; a T371 fault, accepted past).** ENTER or EVAL on
either made the row as 048's SOLVE report does. It read SOLVE (CASSOLVE) and linked to cas_rep_row, which only cas_step
sets. So EIGVC's pages linked to the last SOLVE's row, or to none (R10 on 2454e31: `3:CASSOLVE:1`, the quadratic's).
- Now ab_rows_key_begin notes the row's name and link before the key. EIGVC's pages give MATEIGVC and the new
  step_row, the row the matrix or typed text came from (set by eig_open: X's, or 0 from the list). A report gives
  MATEIGEN when it is EIGENVALUES's (cas_rep_eig) and CASSOLVE otherwise, with cas_rep_row as before.
- core/list.c names MATEIGEN and MATEIGVC (EIGEN, EIGVC, their keys' labels) for the page, as unit 100 named T371's
  other row ops. SOLVE's own rows are unchanged (R18, R19, R21b pass on 2454e31 too).
- **Recalculating:** nothing in core/ or firmware/ recalculates a row; a row is a record. Copying the matrix's row
  leaves the EIGVC row as it was (R24). Editing the copy in the matrix editor changes X, and DONE makes no row (probed;
  T371's own, unchanged here).
- **An image:** the device's save (SAVEROWS) and a load keep the names, links and values (R22, R23). A row's op is
  stored as its number and ab_rows_parse checks no op, so an older build would load these rows too.
- **Found, not changed:** SIMP of a typed EIGENVECTORS( or EIGENVALUES( from X also makes a SIMP row whose value is the
  unworked text, before the pages' row (R14's and R17's row 2). EIGVC and EIGEN from their keys make none. Reported to
  abacus.

**4. screen_page's mated_on and eigpage_on.** compose returns before it writes a line for the matrix editor (k->mated)
or a vector page (k->eigp), so screen_lines gave four empty lines and nothing to say why. Now each sets its flag, as
steps_on does for the steps view. The runner reads them as %MATEDON and %EIGPAGEON (S01-S07). screen_test checks the
lines are empty with each flag set, and that EIGVC's first page, the eigenvalues, is the steps view and no vector page.

**Shown failing:** R10-R17 and R20-R24 fail on 2454e31 (u108-fails-on-2454e31.txt). The S lines and screen_test's
checks can't run there: 2454e31's runner stops at %MATEDON, and its screen_page has no such fields.
**Falsified** (u108-falsify.txt): EIGVC's pages given SOLVE's name and link fails R10-R14, R20, R22 and R24. mated_on
never set fails S01, S02 and one screen_test check. Each restored to green.

**Unit 108's checks:**
- **make test** (u108-make-test.txt): rc 0, 23,119/23,119 vectors and 63,014/63,014 expectations. Against unit 107b's
  run only the version line, tests/108-soroban.txt, casim-config and screen_test (9,971 -> 9,975 checks, its four
  108 checks) moved; 0 ignored errors.
- **casim-build** (u108-casim-build.txt, rerun at 0f47f0e after items 3 and 4): casim's binary, its libcore.a (the core without AB_CASIM) and its
  21 developer test binaries; the same libcore.a against 2454e31 fails with the nine errors.
- **D68**, `scripts/resources.py static 2454e31 48f4fc4` (u108-d68.txt): flash -32 B on the stand-in, -64 B on Rev A.
  Internal RAM static, IRAM code and calc_task's frame +0 on both, no internal-RAM symbol changed. Outside the
  changed sources, one section moved, on Rev A only: esp_app_desc's string, -4 B, its object identical, the same
  section unit 107's relaxation check explained.
- **clang-check** (u108-clang-check.txt): 76 files, 0 failing.
- The containers (u108-container-peak.txt): 5 through the shim, summed peak 870.6 MiB, none left.
