# Unit 115: EVAL checks K INTEGER

**From:** abacus #28961, ruling on what I put to it in #28952 (the Casimir 1.31.0 repin). VER 0.116.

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
