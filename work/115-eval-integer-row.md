# Unit 115: EVAL checks K INTEGER

**From:** abacus #28961, ruling on what I put to it in #28952 (the Casimir 1.31.0 repin). VER 0.116. **Status:** built at 4cbb0b7, my gates
green; accepted by abacus (#29334). 4cbb0b7's own S3 image never went on a board. Its code
passed on board 0001 in Casimir 1.32.0's image, ac25b33 (V03 and V04, work/repin-v1-32-0.md).

## The fault

With CPLX on, EXP(X)=2 is SOLVED: X=LN(2)+2×K×π×0i1; K INTEGER. EVAL on the answer reads K's store. With K = 0.5 it placed
LN(2)+πi, where EXP(X) is -2, and said nothing. EVAL already checks the report's other condition rows (A≠0, K>0).

## The rule (abacus #28961)

1. EVAL on an answer that holds the letter: its stored value must be a real whole number; negatives and 0 count. If not:
   CONDITION FAILS, the cursor on the INTEGER row, the report open, the stack as it was. A complex number, a vector or an expression in the
   letter fails too. (Another condition row with no value doesn't fail.)
2. EVAL on an answer without the letter doesn't read the row: with K = 0.5, X=1 of (EXP(X)-2)×(X-1)=0 is still 1.
3. The letter is the one the row names: K, or N where K is solved for.
4. ENTER, STEPS and the other rows are as they were. The first failing row, in row order, takes the cursor.

## The build

`cas_int_fails` in core/calc.c, called in casrep_key's loop beside cas_cond_holds. Whether the answer holds the letter is
eqn_vars' reading, the parser's own names, so LN's N is no letter. Whole is abn_is_integer, on the 34-digit value: a K typed with a
35th digit was rounded when it was stored.

**A family beside another condition row:** Casimir 1.31.0 prints none. Its family line puts only answers before K INTEGER, and an
equation with a letter of its own gives real answers and no K (EXP(X)=A: X=LN(A); A>0). So no key test has both rows. The one loop
reads all rows in order.

**HELP's EVAL entry** ("its rows checked first") is true for K INTEGER now. HELP's CPLX entry is out of date; new text there is
Michael's, and isn't in this unit.

## Results (115-evidence/; basecamp's H496, 2026-12-23)

1. **The tests before the code** (old-115.txt, the file on 1b97e69): exactly the 13 rows tagged "new:" fail, 14 of 27 pass.
2. **With the change** (new-115.txt): 27/27 vectors, 69/69 expectations.
3. **make test** (make-test.txt): rc 0, 0 FAIL lines; 24,984/24,984 vectors and 66,735/66,735 expectations over 151 files (314 vector
   lines). 1.31.0's were 24,930 and 66,597; the new file runs twice, once under the sanitizers. **make sanitize:** rc 0, clean.
4. **Mutants** (mutants.py, mutants.txt): 10, of which **9 turn the file red.**

   | mutant | red |
   |---|---|
   | answer-unread: the row checked whatever the answer holds | J01, N03 |
   | only-K: an N row isn't read | N01 |
   | kind-unread: only the real part is looked at | I11, I12, I13 |
   | whole-unread: any real number passes | 10 rows |
   | complex-passes | I11 |
   | negative-fails | I03 |
   | letter-K-store: K's store read for N's row | N01, N02 |
   | substring: LN's N read as the letter | N03 |
   | call-dropped | all 13 "new:" rows |
   | **any-letter: another letter in the answer read in place of the row's** | **none: survives** |

   **any-letter needs an answer with another letter in a report that has K INTEGER,** and I found no equation that gives one:
   14 tried (probe.txt, probe-run.txt), and Casimir 1.31.0 answers each without a family or refuses it. So the line that compares the letter
   is right by reading, not by a test. If a later Casimir prints such a report, a row for it belongs here.

   The first run (mutants-run1.txt) can't be used for two of its nine: call-dropped didn't compile, and the script ran the build before
   it; and any-answer was the any-letter above under a name that claimed more. The script now deletes the old build first and stops
   at one that fails.
5. **make clang-check** (clang-check.txt): rc 0, 81 files, 0 failing, the control refused.
6. **Sizes,** `scripts/resources.py static 7986c23 4cbb0b7` (d68.txt): **flash +64 B on the stand-in, +48 B on Rev A.** Internal RAM, IRAM
   and calc_task's frame +0 on both, no internal-RAM symbol changed.
7. **The package** (package.txt, package-check.txt): rc 0, SHA256SUMS 11 of 11 OK; abacus_reva-4cbb0b7.bin is 2,528,096 B.
8. **The P4 panel** (p4panel-build.txt): rc 0.
9. **Times and peaks** (times.txt, peaks.txt): one run at a time, behind the load and memory gate. Host 457.4 MiB, containers
   653.8 MiB.

## abacus's review (#29334): accepted at 4cbb0b7

- **Its own set,** 402 vectors, frozen before it read the code: 271 pass on 7986c23 and 399 on 4cbb0b7. abacus puts the three misses down to
  the set, not the unit: two rows where LOG(2)×LN(10)-LN(2) is -2E-34 in 34 digits, on the old code too, and one that forgot that
  the first key after an error only clears the message.
- **My file on its build:** 14/27 on the old code, 27/27 on the new. The 144 vector files in the tree: 5,313/5,313.
- **any-letter,** the mutant that survives: accepted. 12 more lines with a second letter gave no family either.
- **Not run by abacus:** the Docker replay of make test, which it does once, on the Casimir 1.32.0 repin with this unit in it.
