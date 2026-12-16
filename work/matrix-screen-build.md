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
3. **The drawing (§4, A3, A4).** tbook's matrix node on X (scale 3, 2, then 1, then the grid read-only); the one-line
   form on Y, Z, T.
4. **The menus (§5.1 to §5.3, A1, A7).** MATRIX, MATRIX2, MATRIX3 as the CAS ring's fourth page; the bar that follows X;
   CPLX on MATRIX3; STU ONLY in 33s and 35s.
5. **The editor (§3, A2).** NEW's size prompt, the grid, its two bars, EDIT, the limits.
6. **EIGEN's report (§9, A8).** The PARTIAL row split; ENTER on the polynomial row puts it in the equation list.
7. **EIGVC's pages (§10).** casim_step's pages in the step pager, with ◀ ▶, ENTER and EVAL.
8. **The checks (§12).** tests/matrix-screen-soroban.txt against a Python fractions oracle; the plant and the two
   mutations; D68, clang-check, the relaxation check; the board run on the stand-in.

## The record

(Filled in as each step lands.)
