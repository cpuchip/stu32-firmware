#!/bin/bash
# the host's keys and report for each board line, from the scratch copy of stackkeys built on the new pin
R=<scratch>/repin133
r() { echo "== $1 | $2 | $3"; $R/stackkeys_cplx cas s "$3" X | grep -E "^stored|^cplx|the CAS key|^report"; }
r K11 "without CPLX, A01's line, unmoved" '(EXP(X)+1)×(X^2+1)=0'
export SK_CPLX=455355555
r A01 "CPLX on: 1.28.0's known wrong family (1.28.0: NO SOLUTION)" '(EXP(X)+1)×(X^2+1)=0'
r A06 "CPLX on: beside ABS (1.28.0: SOLVED: X=-1; X=1)" '(ABS(X)-1)×(X^2+X+1)=0'
r A10 "CPLX on: no product typed (1.28.0: NO SOLUTION)" 'X^2×EXP(X)+EXP(X)=0'
r A15 "CPLX on: four factors, five answers (1.28.0: SOLVED without X=-2×0i1 and X=2×0i1)" '(LN(X)-1)×(EXP(X)+1)×(X^2+X+1)×(X^2+4)=0'
r B02 "CPLX on: a divisor holding SQRT(2) (1.28.0: NO SOLUTION)" '(X^2+2)÷(X-SQRT(2))=0'
r B04 "CPLX on: LN(ABS(X)) shown 0 at both (1.28.0: PARTIAL, DEGREE 2 LEFT)" '(X^2+1)÷LN(ABS(X))=0'
r B08 "CPLX on: LN(ABS(X)) a factor (1.28.0: SOLVED: X=-1; X=1)" 'LN(ABS(X))×(X^2+4)=0'
r C02 "CPLX on: a sum with ABS (1.28.0: SOLVED: X=-1; X=3)" 'X^2×ABS(X-1)+4×ABS(X-1)=2×X^2+8'
r C06 "CPLX on: a SQRT factor through an ABS (1.28.0: SOLVED: X=0)" 'SQRT(X^2+X+5)×ABS(X)-2×ABS(X)=0'
r C07 "CPLX on: ABS(X-1)-SQRT(2) shared, which needs 16,384 B (1.28.0: the two real roots)" 'X^2×(ABS(X-1)-SQRT(2))+2×(ABS(X-1)-SQRT(2))=0'
r W02 "CPLX on: a line 1.29.0 answers less fully (1.28.0: NO SOLUTION)" '(X^2+1)÷(ABS(EXP(X))-1)=0'
r P01 "CPLX on: CAS 067, a root below 0 over a divisor with LN (1.29.0: NO SOLUTION)" '(X+3)÷(LN(X)-2)=0'
r P02 "CPLX on: CAS 067, ABS(u)=0 (1.29.0: NO SOLUTION)" 'ABS(X^2+X+1)=0'
r P03 "CPLX on: CAS 067, a sum with SQRT and ABS (1.29.0: SOLVED: X=0; X=2)" 'SQRT(X)×ABS(X)+X^2×SQRT(X)-6×SQRT(X)=0'
r P04 "CPLX on: CAS 067, a row for X=-0i1 and X=0i1 (1.29.0: EVERY X; X≠-1; X≠1)" 'X÷(X^4-1)=X÷(X^4-1)'
r P05 "CPLX on: CAS 067, the 1.29.0 repin's K05 (1.29.0: PARTIAL, DEGREE 2 LEFT)" '(X^2+2)÷(SQRT(ABS(X)-SQRT(2)-2)+X)=0'
r Q01 "CPLX on: CAS 066, a family and K INTEGER (1.30.0: SOLVED: X=LN(2))" 'EXP(X)=2'
r Q02 "CPLX on: CAS 066, a base power below 0 (1.30.0: NO SOLUTION)" '2^X=-8'
r Q03 "CPLX on: CAS 066, a complex EXP(X) (1.30.0: NO SOLUTION)" 'EXP(2×X)-2×EXP(X)+5=0'
r Q04 "CPLX on: CAS 066, EXP of a LN in a root (1.30.0: SOLVED: X=3)" 'SQRT(EXP(2×LN(X)))=3'
r Q05 "CPLX on: CAS 066, two X past π counted left (1.30.0: SOLVED)" '(X^2+40)×SQRT(EXP(X))=0'
unset SK_CPLX
r V01 "without CPLX: CAS 069, the answer 1.31.0 lost (1.31.0: NO SOLUTION)" 'X÷(ABS(X)+1)=1÷2'
export SK_CPLX=455355555
r V02 "CPLX on: CAS 069, 1.31.0's false X=0 and X=2 (1.31.0: SOLVED: X=0; X=1; X=2)" '4÷(2÷(ABS(X-1)+1)+2)=1'
v() { echo "== $1 | $2 | $4"; SK_K=$3 $R/stackkeys_cplx cas s "$4" X | grep -E "^stored|^cplx|^K:|the CAS key|down, EVAL|^report|^row under|^after|^X after"; }
v V03 "CPLX on: unit 115, EVAL with K = 0.5" 0.5 'EXP(X)=2'
v V04 "CPLX on: unit 115, EVAL with K = 1" 1 'EXP(X)=2'
unset SK_CPLX
r T01 "without CPLX: CAS 070, no real root (1.32.0: SOLVED: X=SQRT(-π); X=-SQRT(-π))" 'X^2=-π'
echo "== T02 | without CPLX: CAS 070, the minus outside, then EVAL (1.32.0: SOLVED: X=(-π)^(1÷3)) | X^3=-π"
SK_EVAL=1 $R/stackkeys_cplx cas s 'X^3=-π' X | grep -E "^stored|the CAS key|down, EVAL|^report|^row under|^after|^X after"
r T03 "without CPLX: CAS 070, no real root and a condition (1.32.0: SOLVED, two X)" 'Y×X^4+π×Y=0'
export SK_CPLX=455355555
r T04 "CPLX on: CAS 070, T01's line, unmoved" 'X^2=-π'
