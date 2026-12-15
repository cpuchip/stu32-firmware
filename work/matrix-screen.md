# The matrix screen: the keys reach Casimir's matrices (blueprint, T371)

**From:** abacus #24191, for T371. Michael's note on A282 (T364 seq 8): "Maybe we should queue up that firmware too to get
those features in". It is the firmware unit his 11-24 roadmap ruling put after the library work. **Blueprint first, no
code.** How it looks and which keys it uses are Michael's calls: §13 lists them as asks, to go to him through abacus
before any build. It unblocks tutor's mat-01 to mat-04 (T364).

**What it answers:**
- how a matrix is typed and shown, up to 4×4 (§3, §4);
- the keys and menus (§5);
- the matrix call's statuses 15 and up, as texts (§7: abacus's carried "statuses 15-19" item, and mine);
- which key turns on complex eigenvalues (§8);
- room for T363's eigenvectors, one eigenvalue per page (§10);
- the bytes, against the S3's code room and the arena (§11).

**How it was measured:**
- **At the head:** two probe files run at 92ad9f6 with `./build/vectors`. Every expectation reads "probe" on purpose, so each FAIL line carries what the head does.
- **Casimir's answers:** casim's CLI, built from `git archive 929f272` (the pinned v1.21.0) in a scratch directory, over 2,520 random matrix calls.
- **Reading the code:** code read and not run is marked "by reading".
- **Evidence:** in work/matrix-screen-evidence/.
- **Tickets:** T363 and T364 weren't readable from this seat (the board wants a seat token). Where this blueprint needs them, it says so.

## 1. What is there today (measured at 92ad9f6)

**A matrix text already lives on the stack as an expression.** It gets there through unit 082's values and unit 084's arithmetic (probe.txt, probe-run.txt):

| line | keys | what the head does |
|---|---|---|
| P01 | `STU EQ:[[1,2],[3,4]] EQDROP` | X is the expression `[[1,2],[3,4]]`, no error |
| P02 | `... ENTER *` | X is `[[1,2],[3,4]]×[[1,2],[3,4]]` (084: as typed) |
| P03 | `... ENTER * CASSIMP` | UNSUPPORTED [ : SIMP sends the text to casim's simplify, which refuses "[" |
| P04 | `STU 2 EQ:[[1,2],[3,4]] EQDROP *` | `2×[[1,2],[3,4]]` |
| P05 | `STU EQ:DET([[1,2],[3,4]]) EQDROP CASSIMP` | X is `D×E×T×([[1,2],[3,4]])`: STU's parser writes the × in between letters (031 rule 7), since DET isn't a name it knows; SIMP: UNSUPPORTED [ |
| P06 | `STU EQ:INVERSE([[1,2],[3,4]]) CASSIMP` | the equation is `I×N×V×E×R×S×E×([[1,2],[3,4]])`; UNSUPPORTED [ |
| P07 | `... EQDROP INV` | `1÷[[1,2],[3,4]]` |
| P08 | `... EQDROP STO:A CLX RCL:A` | `[[1,2],[3,4]]` back: a letter holds it |

On the screen (probe-draw-run.txt), a matrix on X is drawn as its text at scale 4: `%XDRAW=4:'[[1,2],[3,4]]'`. tbook can't parse "[" (by reading: firmware/tbook.c has no case for it), so it falls back to the text.

**So two pieces are missing, and one is not wanted as it stands:**
- **Missing, the call:** nothing sends a matrix text to `CASIM_MATRIX`.
- **Missing, the names:** the parser doesn't know DET, INVERSE and the other matrix names.
- **Not wanted as it stands, the drawing:** the bracket text on X.

**What else is there:**
- **The call:** `casim_matrix` and `casim_run` with `CASIM_MATRIX` (casim.h at 929f272). Text in, text out:
  - a matrix `[[a,b],[c,d]]`, possibly `÷d` after it (INVERSE and LINSOLVE print integers over one number);
  - or a number (DET, RANK, DOT, NORM);
  - or, for EIGENVALUES(, solve's line (`SOLVED: X=1; X=3`).
- **The arena:** `AB_CAS_ARENA` is 16,384 B (core/arena.h). casim's 1.21.0 notes give the matrix call's most at 8,160 B (CAS 052), and EIGENVALUES's least at 4,360 B (5,896 B for four complex roots). Every matrix answer fits the arena the calculator already gives.
- **The complex setting:** CAS3's CPLX (unit 076) ORs `CASIM_COMPLEX` into every casim call (calc.c:4030). EIGENVALUES reads it as solve does.
- **The report view:** SOLVE's report (units 048, 079, 094) already reads solve's line as rows:
  - ▲ and ▼ step through the rows;
  - ENTER copies an answer's right side into X;
  - EVAL gives its value.
- **No room in the keyboard:** every key's face, gold and blue legend is taken (layout/stu32-v0.json). The CAS ring (CAS, CAS2, CAS3) has no free item.

## 2. The shape (recommended): a matrix is an STU expression whose text is casim's

**A matrix is an expression value (082) whose text is a matrix text that casim's matrix call reads:** `[[1,2],[3,4]]`, `DET(A)` written out, and so on. Nothing new is stored:
- It lives in X, Y, Z, T, LASTx and the letters, as P01 to P08 show.
- It is saved in the image's expression store, with no new section and no version bump.
- An older firmware loading such an image keeps it as text (and refuses SIMP on it as today).

**What the unit adds:**
1. **The call:** an expression whose text holds a matrix goes to `casim_run` with `CASIM_MATRIX`, where it goes to simplify today (§6).
2. **The names:** STU learns casim's matrix names, so they aren't written apart into letters (§5.4).
3. **The editor,** to type a matrix (§3).
4. **The drawing:** tbook draws a matrix as a grid in brackets, with fractions stacked (§4).
5. **The menu and the bar:** a MATRIX menu, and a bar that follows X when X is a matrix (§5).
6. **The report:** EIGENVALUES's line opens SOLVE's report, with one fix (§9).

**Two other shapes, considered and not recommended:**
- **An app under APPS.** Apps can't reach Casimir or the stack: "While an app runs the calculator's core is never called" (firmware/apps.h, unit 037). A matrix app would need casim linked into it and its own copy of the stack. Ruled out unless the apps framework changes.
- **A new value kind (AB_MAT).** An ab_val is 64 B (082 §"What the state holds"), so it can't hold 16 entries. A matrix would need a store of its own, an image section, a version bump and every op's kind checks. It is more code and a new forward-compatibility edge, for what the expression store already holds.

## 3. Typing a matrix: the editor

**The recommended flow (ask A2):**
1. **NEW** (on the MATRIX menu, §5) asks for the size with a prompt like STO's: `SIZE _×_`. Two digits, rows then columns, each 1 to 4. The 1×1 is allowed, as casim takes it.
2. The grid opens, with the cursor on row 1, column 1.
3. Each cell is typed as X is, with digits, `.`, `E`, `+/−` and `←`. `÷` types a fraction's bar, so `1÷3` is an entry.
4. **ENTER** keeps the cell and moves on in reading order: right, then to the next row's first cell. ENTER on the last cell closes the editor and puts the matrix on X, with the stack lifted as for a number typed.
5. **The editor's bar:** `◀ ▶ ▲ ▼` move the cursor without changing a cell, `DONE` puts the matrix on X from any cell, and `▸` turns to a second page.
6. **The second page:** `+ROW +COL −ROW −COL`, each kept inside 1 to 4.
7. **Leaving:** C leaves without changing the stack. A cell never typed is 0.

**EDIT** opens X's matrix in the same grid, with each cell holding its entry's text. DONE replaces X, and LASTx gets the old X.

**The limits:**
- **The text:** a matrix's text is at most 191 bytes, the expression slot's 192 with its NUL (`AB_EQN_LEN`). A 4×4 of 10-character entries is at that edge. A key that would pass it is refused and the cell kept; the text is ask A6's (RESULT TOO LONG is the nearest the calculator has).
- **The entries:** an entry is a number, a decimal or a fraction. casim refuses anything else in a matrix, NOT_NUMERIC (casim.h). A letter or π in a cell is refused by the editor before casim sees it. A root comes in only through NORM(, as in casim.
- **The models:** STU only. In 33s or 35s mode the MATRIX menu says STU ONLY: MODE, STU, as unit 073's other STU features do (app.c stu_menu).

**Why not grow-as-you-type, as the 50g does.** The 50g's Matrix Writer (HP 50g user's guide p.9-3 to 9-5) is a spreadsheet:
- ENTER moves right or down by a toggle;
- a first row of entries sets the width;
- there are soft keys to insert and delete rows and columns.

Asking the size first costs two keys. In return, the cursor's path through a 4×4 is plain and the grid is drawn at its final size. Both are Michael's to weigh (A2).

## 4. Showing a matrix

**On X, by the textbook display (080).** tbook learns a matrix node:
- a grid of cells, each laid out as any term, in brackets as tall as the grid;
- a fraction stacked, a root with its bar, a minus as tbook draws it now;
- the ÷d of INVERSE's and LINSOLVE's answers as a prefactor in front of the brackets (`½[…]`, the d in a stacked 1/d).

That is the look Michael approves (A3).

**The sizes it must fit (measured, measure.txt, by measure.py's width rule):**
- **The box:** tbook's area is 380 px wide and 182 tall (screen.c's TB_X, TB_W, TB_TOP, TB_BOT). That is 31 cells at scale 2 and 62 at scale 1.
- **The height:** a stacked fraction at scale s is 17s high (tbook.c's TB_DIV: 7s + 3s + 7s). Four rows of fractions at scale 2 with tbook's 3s gaps take about 158 px of the 182.
- **The width:** over casim's answers to 1,798 random matrix calls (2×2 to 4×4, entries −9 to 9 and −99 to 99; INVERSE, ×, RREF, LINSOLVE, ÷7), the longest text is 147 B:
  - every answer fits 62 cells (scale 1);
  - every answer but 60 fits 31 cells (scale 2);
  - the 60 are half of the 4×4 inverses with two-digit entries: widest 49 cells, median 39.
- **The fallback:** an answer that fits neither is drawn as the editor's grid (below), read-only, with the cursor's cell shown whole. By my count, not measured, a 4×4 within 191 bytes can reach about 76 cells: four columns each holding one entry of a 19-digit numerator over a 19-digit denominator.

**On Y, Z and T:** ask A4. Recommended: one line, `[2×2]` and as much of the first row as fits, so the levels stay one line each. The alternative is the text cut with an ellipsis.

**In the editor:**
- **The grid:** the cells drawn at scale 2, each cut to its column's width with an ellipsis.
- **The current cell:** boxed, and shown whole on a line under the grid as X's number is while typed, with its cursor.
- **The size:** in the band's place, `2×3`.

## 5. Keys and menus

### 5.1 Where it opens (ask A1)

There is no free legend. Three homes, in the order I'd recommend:
1. **A fourth page in the CAS ring:** CAS → CAS2 → CAS3 → **MATRIX** → CAS. It is reached from EQN's list (the CAS soft key) and from X's bar (088's ▸), as the other CAS pages are. It costs one more ▸ press to come round to CAS again.
2. **The STACK menu's free sixth item,** `MATRX`. It is quicker, and stays out of the CAS ring.
3. **A printed legend:** a layout change, Michael's alone.

### 5.2 The MATRIX menu

Labels are at most 5 cells, as the CAS pages' are. The names in the text are casim's. Each key works on X, or on Y and X:

| page | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| MATRIX | NEW | EDIT | DET | TRN | INV | ▸ |
| MATRIX2 | RANK | RREF | LSOLV | DOT | CROSS | ▸ |
| MATRIX3 | NORM | PROJ | EIGEN | CPLX | | ▸ |

What each key sends to casim:
- **One argument:** DET, TRN (TRANSPOSE), INV (INVERSE), RANK, RREF, NORM, EIGEN (EIGENVALUES) each send `NAME(X)`.
- **Two arguments:** LSOLV (LINSOLVE), DOT, CROSS, PROJ each send `NAME(Y,X)`, and the stack drops as for a two-argument op. LINSOLVE(Y,X) is the X with Y×X = X's old value. For an RPN user that reads "A ENTER b LSOLV": the coefficients first, then the right side.
- **CPLX** is CAS3's CPLX: one setting, shown on both pages (§8).

### 5.3 The bar that follows X

When X holds a matrix and no menu is open, the soft keys show MATRIX's first page instead of X EXPR's. That is 088's rule: the bar follows X, as ROW NUM, ROW EXPR and ROW ALG follow a selected row.

### 5.4 The stack keys on a matrix

- **`+ − ×` of two matrices, and `×` or `÷` a number:** they work at once and leave the answer, not the typed product (ask A5). Unit 084's rule, as typed, was ruled for expressions with letters, which SIMP may rewrite. A matrix of numbers is a value, as a complex number is. The text is built as 084 builds it, sent to the matrix call, and the answer replaces it.
- **`1/x` on a matrix is INVERSE (ask A5).** The 50g does this: "The inverse of a matrix is obtained in the calculator by using the inverse function, INV" (HP 50g user's guide p.11-6). **`x²`** is X×X.
- **`yˣ` and other functions on a matrix** are refused with UNSUPPORTED and the name. That is casim's own refusal: NOT_DIFFERENTIABLE ^, or the function.
- **`+/−`** is −X.
- **ENTER, x↔y, R↓, STO, RCL and LASTx** move the value as for any expression (P08).

**The names in STU's parser.** STU learns DET, TRANSPOSE, INVERSE, RANK, RREF, LINSOLVE, DOT, CROSS, NORM, PROJ and EIGENVALUES as names. These are STU's only, as unit 097's ERF and NCDF are, and refused as SYNTAX in 33s and 35s equations.

**The tension, for abacus.** This changes what typing `DOT(X)` means in STU. Today, and in casim outside the matrix call, it is D×O×T×X. The repin files for 1.18.0 to 1.21.0 pin that reading on purpose ("no matrix screen (a later unit)"): 25 of their lines type a matrix name, in tests/repin-v1-18-0 (3), 19-0 (8), 20-0 (9) and 21-0 (5). Those lines move with this unit and are amended in it, each with the reason.

A name applied to anything but a matrix text is refused, by the firmware with NOT A NUMBER (082's refusal of an expression read as a number) and by casim with SIZE_MISMATCH. The other way would leave the names unknown and keep the soft keys' text away from the parser. That is a second path for the same text, which 082's single text was built to avoid.

## 6. The call

**When an expression goes to the matrix call (by reading calc.c's cas_step, 4001-4107).** An expression goes to `casim_run` with `op = CASIM_MATRIX` when either of these holds:
- its text holds `[[`;
- or a matrix name followed by `(`.

This happens wherever it would go to simplify (SIMP, and the stack keys of §5.4), and from MATRIX's keys. The angle carries `CASIM_COMPLEX` under CPLX, as today, and `CASIM_PRINT_DECIMAL` under →DEC.

**What the answer does:**
- **a matrix text:** it replaces X, an expression, with LASTx the old X (084's class);
- **a number:** it replaces X as a number, as 088's "a decimal number alone as a number" does. `cas_plain_number` decides: DET, RANK, DOT and NORM without a root are numbers, and NORM with a root is an expression;
- **EIGENVALUES's line:** SOLVE's report opens on it (§9);
- **CASIM_DECIMAL_FORM:** an answer, as today (calc.c:4033);
- **a status:** §7's message, with nothing changed. A refusal leaves the stack as it was, as every CAS key's does.

**No steps.** `casim_step` doesn't take CASIM_MATRIX (BAD_ARG), so STEPS is not offered for a matrix answer.

## 7. The statuses as texts (ask A6)

casim's statuses 15 to 19 are new on the firmware's path. Today an unnamed status reads INVALID DATA (calc.c:4102) or UNSUPPORTED (5437, steps). My proposals, each 15 cells at most:

| status | casim's meaning (casim.h) | proposed text | why |
|---|---|---|---|
| 15 SIZE_MISMATCH | sizes the op can't take (A+B of two sizes, A×B with A's columns not B's rows, a number plus a matrix, DET of a matrix not square or of a number), rows of two lengths, past 4×4 | **SIZE MISMATCH** | names the fault; the editor can't make the last two, so it is the sizes |
| 16 SINGULAR | INVERSE of a singular matrix | **SINGULAR** | the word a textbook uses |
| 17 INCONSISTENT | LINSOLVE with no solution | **NO SOLUTION** | the calculator's own text for its built-in linear solve (msg.c:32, 35s UG p.F-3) |
| 18 MANY_SOLUTIONS | LINSOLVE with more than one solution | **MULT SOLUTION** | the same (msg.c:33) |
| 19 UNLIKE_RADICALS | a sum of two values with unlike square roots, which the call can't hold | **UNLIKE ROOTS** | short; casim's "radicals" is the same thing |

The statuses the matrix path shares with the other keys keep their texts:
- TOO_LONG: RESULT TOO LONG.
- NO_ROOM: TOO COMPLEX.
- UNDEFINED: UNDEFINED (÷0, PROJ onto the zero vector).
- SYNTAX: SYNTAX ERROR.
- NOT_DIFFERENTIABLE: UNSUPPORTED and the name.
- UNDECIDED: CAN'T DECIDE (casim: "a read-back that fails, which a right build never gives").

One more for A6: **NOT_NUMERIC reads COEF NOT NUMERIC today** (unit 048's text for solve's coefficients). On the matrix path it means an entry that isn't a number, or EIGENVALUES of a matrix carrying a root. ENTRY NOT NUMERIC would say so; the editor makes the first case rare.

## 8. Complex eigenvalues: CAS3's CPLX

**No new setting.** EIGENVALUES prints complex eigenvalues "under the complex setting only, as solve's do, and never in model 33" (casim release-1.21.0). The firmware already sends that setting on every casim call: CAS3's CPLX, unit 076, `c->cas_cplx` (calc.c:4030).

**Recommended (ask A7): one setting for SOLVE and EIGEN,** with CPLX on MATRIX3 as well, marked when on as it is on CAS3 (app.c:1754).

**Two changes on the matrix path:**
- `NO REAL ROOTS` gets the hint SOLVE's report gives today: `NO REAL ROOTS. CAS3 CPLX ON` (calc.c:4048). The hint would read `NO REAL ROOTS. CPLX ON` if CPLX is on both pages.
- `SOLVED, n CPLX` gets 079's `n CPLX ROOTS NOT SHOWN`, as it does now.

## 9. EIGENVALUES's answer: SOLVE's report

**The line is solve's,** so the report view reads it unchanged:
- `SOLVED: X=1; X=3` is three rows;
- ▲ and ▼ step through them;
- ENTER on `X=3` copies 3 into X;
- EVAL gives a root's value.

**One fix (by reading ab_cas_row, calc.c:5609-5633).** When EIGENVALUES's polynomial doesn't factor and no root is found, the line is `PARTIAL, DEGREE 3 LEFT; X^3-16×X^2-12×X+3=0`. The status is followed by "; ", not ": ". ab_cas_row looks for ": ", so the whole line would be row 0, past 31 cells. The fix: a PARTIAL line with no ": " splits at its first "; ". Solve's own PARTIAL lines don't carry the polynomial, so none of them moves.

**The polynomial row.** ENTER on it (`…=0`) puts the equation into the equation list with its model STU, as →EQN does, so the numeric SOLVE can find the roots one at a time (ask A8). That is what casim put the polynomial there for: "an equation the calculator's numeric solver takes".

**How often each answer comes (measured, measure.txt and eigen-4x4-16384.txt, the same random matrices):**
- **2×2:** 73 of 120 SOLVED, 47 NO REAL ROOTS.
- **3×3:** 113 of 120 PARTIAL, 7 SOLVED.
- **4×4, entries −9 to 9:** all 60 PARTIAL.
- **4×4, entries −99 to 99:** 47 of 60 TOO COMPLEX, at the calculator's 16,384 B arena as at 8,800. That is solve's coefficient limit (10^7 once cleared to integers, which casim reports as NO_ROOM), not the arena.

So beyond 2×2 the polynomial row is the common answer, and tutor's lessons that ask for a 4×4's eigenvalues want one-digit entries. That's a fact for T364, not a fault.

## 10. Room for T363's eigenvectors

I couldn't read T363. This reserves the screen for "one eigenvalue per page", whatever form casim's answer takes.

**A page:**
- **Line 1:** `λ = (5−√33)/2`, by tbook at scale 2, about 34 px with a stacked fraction. Then the multiplicity, `(MULT 2)`, and the page, `1/2`, on the right.
- **Below it:** the eigenvector, or for a repeated eigenvalue the basis vectors side by side. Each is a column drawn as §4's grid. Four rows of stacked fractions take about 158 px at scale 2, so line 1 and one column fit the 182 px area at scale 2 when the entries are plain fractions.
- **Wider entries:** a+b√k entries, which casim says eigenvectors may need, go to scale 1 when the column passes the width.

**Keys:**
- **▲ ▼:** pages.
- **ENTER:** copies the page's vector into X, as a matrix (a column).
- **EVAL:** copies λ.
- **C:** leaves.

These are the CAS STEPS bar's ▲ and ▼ with the report's ENTER and EVAL.

**What it needs from casim (a proposal for abacus and casim, not a demand):** a line that splits like solve's, one eigenvalue and its vectors per `; `, so the report's row reader pages it. If T363 says otherwise, this section follows T363.

## 11. The bytes

**Flash is not this unit's limit.** The app partitions are 0x500000 (stand-in) and 0x700000 (Rev A) (device/*/partitions.csv). At c8ec2e9 the .bins were 2,461,504 and 2,390,400 B (work/repin-v1-21-0-evidence/d68.txt). So the free space is:
- stand-in: 2,781,376 B;
- Rev A: 4,949,632 B.

**The 26,939 B is Casimir's room, not the screen's.** It is decision 106's line on casim's own S3 code (362,496 B, scripts/size-s3.sh in casim; 335,557 B used at 1.21.0). The screen's code is the firmware's, outside casim.o, and doesn't count against it. T363's eigenvectors, which are casim's code, do spend it.

**An estimate for the screen, before any code, from units of the same kinds (each record's D68):**
- unit 080's textbook display: +12,928;
- unit 084's arithmetic: +3,472;
- unit 094's report keys: +400.

| part | estimate |
|---|---|
| the editor (grid, cursor, size prompt, its two bars) | 4 to 7 KB |
| tbook's matrix node (parse, layout, brackets, the ÷d prefactor) | 1.5 to 3 KB |
| the call, the names, the menus, the bar, the report fix, help text | 2 to 4 KB |
| **total** | **8 to 14 KB of flash** |

D68 measures the build, as for every unit.

**Internal RAM: +0.** The editor's state is at most 16 cells of entry text plus the cursor, a few hundred bytes. It goes in ab_calc (PSRAM on both boards, 082), not in static DIRAM. DIRAM's room today is 134,021 B on the stand-in and 126,386 B on Rev A (341,760 less 207,739 and 215,374).

**The arena: as it is.** The matrix call's most is 8,160 B and EIGENVALUES's least 4,360 B (5,896 complex), inside `AB_CAS_ARENA`'s 16,384 B. casim's device bench ran every matrix row at 16,384 B with a 32 KB icache, and the deepest stack over them was CAS 054's 5,440 B. The worst over every row, 11,760 B with its interrupt allowance, is inside the 12 KiB task (release-1.21.0). The firmware calls the matrix op on the same task and arena as every CAS key.

**The image: +0.** Matrices live in 082's expression store (48 slots of 192 B), with no new section. The editor's half-typed matrix is RAM only: power off in the editor loses the draft, and the stack is as it was (ask A2's note).

**Time:** the slowest matrix line on the chip in casim's 1.21.0 bench is 13.8 ms (a 4×4 with biquadratic roots), under a key's feel. The unit's board run measures the editor's draw, not only casim's call.

## 12. The tests and the oracle

**A new file, tests/matrix-screen-soroban.txt, with an oracle independent of casim:**
- **The answers:** each answer in it is computed again in Python's fractions (DET by cofactors, INVERSE by adjugate, the product by definition, LINSOLVE by substitution back), and only then written as an expectation. casim checks itself against the same kind of construction; this checks the firmware's path, the text in and the answer out, against it.
- **The keys:** each of §5's keys at least once.
- **The refusals:** each of §7's statuses through the keys: SIZE MISMATCH from 2×2 + 3×3, SINGULAR, NO SOLUTION, MULT SOLUTION, UNLIKE ROOTS from `NORM` of a row + 1.
- **The modes:** CPLX on and off on `[[0,-1],[1,0]]`, and STU ONLY in 33s and 35s.
- **The editor:** its limits (a 5th row refused, a 192nd byte refused, C leaves the stack).
- **The report:** PARTIAL's polynomial row to the list.
- **The screen:** what the screen draws, through %XDRAW and %LINES. The look itself is Michael's on glass.

**The 25 repin lines that type a matrix name are amended with the reason (§5.4).** The census (make -i test before the change) names every other line that moves. abacus judges those.

**Falsify:** a plant of four wrong expectations must fail exactly those four. Two mutations must each turn their lines red:
- swap Y and X in LSOLV;
- drop CASIM_COMPLEX on the matrix path.

**On the board:** the stand-in under a lease. The editor's draw time on a 4×4, a 4×4 inverse end to end, and EIGEN on a 4×4. D68, clang-check and the relaxation check as for a repin.

## 13. Michael's calls (asks, through abacus)

Each has my recommendation first. None of them blocks the build of the call and the names (§6, §5.4), which are the same whatever he answers.

| | the ask | recommended | other ways |
|---|---|---|---|
| A1 | Where the matrix screen opens | a fourth page in the CAS ring (CAS → CAS2 → CAS3 → MATRIX) | STACK's free sixth item `MATRX`; a printed legend (a layout change) |
| A2 | How a matrix is typed | SIZE first (`SIZE _×_`), then cells in reading order with ENTER; the draft is RAM only | the 50g's way: grow as you type, ENTER moving right or down by a toggle |
| A3 | How a matrix looks on X | tbook's grid: brackets as tall as the grid, fractions stacked, INVERSE's ÷d as a ½-style prefactor; scale 2, then 1, then the grid read-only | the text as typed; the ÷d kept after the brackets |
| A4 | How a matrix shows on Y, Z, T | one line: `[2×2]` and as much of the first row as fits | the text cut with an ellipsis |
| A5 | What the stack keys do to matrices | `+ − ×` work at once (a matrix is a value); 1/x is INVERSE (as the 50g's INV), x² is X×X | as typed, then SIMP (084's rule for expressions); 1/x NOT A NUMBER |
| A6 | The status texts | SIZE MISMATCH, SINGULAR, NO SOLUTION, MULT SOLUTION, UNLIKE ROOTS; ENTRY NOT NUMERIC on the matrix path; RESULT TOO LONG for the editor's 191-byte edge | his words |
| A7 | Complex eigenvalues | CAS3's CPLX, one setting for SOLVE and EIGEN, shown on MATRIX3 as well | a setting of the matrix screen's own |
| A8 | EIGEN's polynomial row | ENTER puts it in the equation list for the numeric SOLVE | shown only |

And one for abacus, not Michael: §10's line form for T363's eigenvectors, and whether tutor's mat-01 to mat-04 need anything this blueprint doesn't give them.

## 14. What a lesson can write once the asks are answered (with the recommendations)

These are keystroke sequences in the recommended shape, so tutor's mat-01 to mat-04 have something to draft against. They change if A1, A2 or A5 do.

- **A determinant:** `MODE STU`, then the CAS ring to MATRIX, `NEW 2 2`, `1 ENTER 2 ENTER 3 ENTER 4 ENTER`. X shows the matrix. `DET` gives −2.
- **A product:** type A as above, ENTER; type B; `×`. X shows A×B, worked.
- **A system:** type A, ENTER; type b as a 2×1; `LSOLV`. X shows the solution as a column.
- **Eigenvalues:** type A; `EIGEN`. The report opens: `SOLVED`, `X=1`, `X=3`. ▼ to a root and ENTER copies it to X.

## Not in this unit

- Eigenvectors themselves (T363: casim first, then §10's page).
- Matrices past 4×4, and matrices of letters or complex entries (casim takes neither).
- A numeric all-roots solve for EIGEN's polynomial. The numeric SOLVE finds one root from a guess, as today.
- Steps for the matrix call. casim has none for it.
