#!/usr/bin/env python3
"""T371 (work/matrix-screen.md §12): the matrix screen's answers worked again apart from casim, in Python's fractions.

Each case is the text an STU equation holds and the answer worked here by definition: the product entry by entry, the
determinant by cofactors, the inverse by the adjugate, LINSOLVE by the inverse and then checked by substitution back,
RANK and RREF by Gauss-Jordan in fractions, DOT, CROSS and PROJ by their formulas, NORM by the square root's square
factors pulled out. Printed in casim's forms (docs/language.md's matrix at 21de0a5): entries as integers or p÷q,
INVERSE's and LINSOLVE's answer as integers over one positive number (no ÷1), a root as k×SQRT(m).

    python3 oracle.py           the test lines (tests/matrix-screen-soroban.txt's M lines), one per case
    python3 oracle.py --check FILE   each M line's expectation in FILE is this oracle's answer for its text
"""
import sys
from fractions import Fraction as F
from math import gcd, isqrt


def lcm(a, b):
    return a * b // gcd(a, b)


def num(x):
    x = F(x)
    return str(x.numerator) if x.denominator == 1 else f"{x.numerator}÷{x.denominator}"


def mat(m):
    return "[[" + "],[".join(",".join(num(e) for e in r) for r in m) + "]]"


def over_one(m):
    """INVERSE's and LINSOLVE's form: integers over the lcm of the denominators."""
    d = 1
    for r in m:
        for e in r:
            d = lcm(d, F(e).denominator)
    ints = [[int(F(e) * d) for e in r] for r in m]
    return mat(ints) + ("" if d == 1 else f"÷{d}")


def det(m):
    n = len(m)
    if n == 1:
        return F(m[0][0])
    return sum((-1) ** j * F(m[0][j]) * det([r[:j] + r[j + 1:] for r in m[1:]]) for j in range(n))


def transpose(m):
    return [list(c) for c in zip(*m)]


def inverse(m):
    n, d = len(m), det(m)
    if d == 0:
        return None
    if n == 1:
        return [[1 / F(m[0][0])]]
    cof = [[(-1) ** (i + j) * det([r[:j] + r[j + 1:] for k, r in enumerate(m) if k != i]) for j in range(n)]
           for i in range(n)]
    return [[cof[j][i] / d for j in range(n)] for i in range(n)]


def mul(a, b):
    return [[sum(F(a[i][k]) * F(b[k][j]) for k in range(len(b))) for j in range(len(b[0]))] for i in range(len(a))]


def rref(m):
    a = [[F(e) for e in r] for r in m]
    rows, cols, piv = len(a), len(a[0]), 0
    for c in range(cols):
        p = next((r for r in range(piv, rows) if a[r][c] != 0), None)
        if p is None:
            continue
        a[piv], a[p] = a[p], a[piv]
        a[piv] = [e / a[piv][c] for e in a[piv]]
        for r in range(rows):
            if r != piv and a[r][c] != 0:
                f = a[r][c]
                a[r] = [x - f * y for x, y in zip(a[r], a[piv])]
        piv += 1
    return a, piv


def flat(v):
    return [F(e) for r in v for e in r]


def root(n):
    """sqrt(n), n a nonnegative integer: k×SQRT(m) with m square-free."""
    k, m = 1, n
    for p in range(2, isqrt(n) + 1):
        while m % (p * p) == 0:
            m //= p * p
            k *= p
    if m == 1:
        return str(k)
    return f"SQRT({m})" if k == 1 else f"{k}×SQRT({m})"


def answer(name, a, b=None):
    if name == "DET":
        return num(det(a))
    if name == "TRANSPOSE":
        return mat(transpose(a))
    if name == "INVERSE":
        inv = inverse(a)
        assert mul(a, inv) == [[F(int(i == j)) for j in range(len(a))] for i in range(len(a))]
        return over_one(inv)
    if name == "RANK":
        return str(rref(a)[1])
    if name == "RREF":
        return mat(rref(a)[0])
    if name == "LINSOLVE":
        x = mul(inverse(a), b)
        assert mul(a, x) == [[F(e) for e in r] for r in b]       # substituted back
        return over_one(x)
    if name == "DOT":
        return num(sum(p * q for p, q in zip(flat(a), flat(b))))
    if name == "CROSS":
        u, v = flat(a), flat(b)
        w = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
        return mat([w] if len(a) == 1 else [[e] for e in w])
    if name == "PROJ":
        u, v = flat(a), flat(b)
        k = sum(p * q for p, q in zip(u, v)) / sum(q * q for q in v)
        w = [k * e for e in v]
        return mat([w] if len(b) == 1 else [[e] for e in w])
    if name == "NORM":
        s = sum(e * e for e in flat(a))
        assert s.denominator == 1
        return root(int(s))
    if name == "×":
        return mat(mul(a, b))
    if name == "+":
        return mat([[F(x) + F(y) for x, y in zip(r, s)] for r, s in zip(a, b)])
    if name == "-":
        return mat([[F(x) - F(y) for x, y in zip(r, s)] for r, s in zip(a, b)])
    raise ValueError(name)


def text(name, a, b=None):
    if name in "×+-":
        return f"{mat(a)}{name}{mat(b)}"
    return f"{name}({mat(a)}" + (f",{mat(b)})" if b is not None else ")")


A2 = [[1, 2], [3, 4]]
A3 = [[2, -1, 0], [-1, 2, -1], [0, -1, 2]]
A4 = [[1, 2, 3, 4], [5, 6, 7, 8], [2, 6, 4, 8], [3, 1, 1, 2]]
H3 = [[F(1, 1), F(1, 2), F(1, 3)], [F(1, 2), F(1, 3), F(1, 4)], [F(1, 3), F(1, 4), F(1, 5)]]
S3 = [[1, 2, 3], [4, 5, 6], [7, 8, 9]]
CASES = [
    ("M01", "DET of a 2×2", "DET", A2, None),
    ("M02", "DET of a 3×3", "DET", A3, None),
    ("M03", "DET of a 4×4", "DET", A4, None),
    ("M04", "DET of fractions (a Hilbert 3×3)", "DET", H3, None),
    ("M05", "TRANSPOSE of a 2×3", "TRANSPOSE", [[1, 2, 3], [4, 5, 6]], None),
    ("M06", "INVERSE of a 2×2, over one number", "INVERSE", A2, None),
    ("M07", "INVERSE of a 3×3", "INVERSE", A3, None),
    ("M08", "INVERSE of a 4×4", "INVERSE", A4, None),
    ("M09", "INVERSE of fractions (the Hilbert 3×3: integers)", "INVERSE", H3, None),
    ("M10", "RANK of a singular 3×3", "RANK", S3, None),
    ("M11", "RREF of a singular 3×3", "RREF", S3, None),
    ("M12", "RREF of a 2×4", "RREF", [[2, 4, -2, 6], [1, 3, 1, 4]], None),
    ("M13", "LINSOLVE of a 3×3 system", "LINSOLVE", A3, [[1], [0], [1]]),
    ("M14", "LINSOLVE with two right sides", "LINSOLVE", A2, [[5, 1], [6, 0]]),
    ("M15", "DOT of a row and a column", "DOT", [[1, 2, 3]], [[4], [-5], [6]]),
    ("M16", "CROSS of two rows", "CROSS", [[1, 2, 3]], [[4, 5, 6]]),
    ("M17", "PROJ onto a column, shaped as it", "PROJ", [[3, 4, 0]], [[1], [1], [1]]),
    ("M18", "NORM with a square factor", "NORM", [[2, 4, 4, 6]], None),
    ("M19", "NORM that is whole", "NORM", [[3], [4]], None),
    ("M20", "a 2×3 times a 3×2", "×", [[1, 2, 3], [4, 5, 6]], [[7, 8], [9, 10], [11, 12]]),
    ("M21", "a sum of fractions", "+", [[F(1, 2), F(1, 3)]], [[F(1, 6), F(-1, 3)]]),
    ("M22", "a difference", "-", A4, [[1, 1, 1, 1]] * 4),
]


def scale(m, k):
    return [[F(e) * k for e in r] for r in m]


# Step 2 (A5): the stack's keys on matrices, worked at once. (id, what, keys with {A} {B}, the answer worked here)
B2 = [[5, 6], [7, 8]]
STACK = [
    ("K01", "+ of two matrices", "{A} EQDROP {B} EQDROP +", lambda: mat([[F(x) + y for x, y in zip(r, s)] for r, s in zip(A2, B2)])),
    ("K02", "× of two matrices", "{A} EQDROP {B} EQDROP *", lambda: mat(mul(A2, B2))),
    ("K03", "a number × a matrix", "2 {A} EQDROP *", lambda: mat(scale(A2, 2))),
    ("K04", "a matrix ÷ a number", "{A} EQDROP 2 /", lambda: mat(scale(A2, F(1, 2)))),
    ("K05", "1/x is INVERSE (the 50g's INV)", "{A} EQDROP INV", lambda: over_one(inverse(A2))),
    ("K06", "x² is X×X", "{A} EQDROP SQ", lambda: mat(mul(A2, A2))),
    ("K07", "+/- is -X", "{A} EQDROP CHS", lambda: mat(scale(A2, -1))),
    ("K08", "a row × a column is a 1×1", "EQ:[[1,2]] EQDROP EQ:[[3],[4]] EQDROP *", lambda: mat(mul([[1, 2]], [[3], [4]]))),
    ("K09", "A−A is the zero matrix", "{A} EQDROP ENTER -", lambda: mat(scale(A2, 0))),
    ("K10", "a 4×4's inverse by 1/x", "EQ:" + mat(A4) + " EQDROP INV", lambda: over_one(inverse(A4))),
]


# Step 4 (§5.2): the MATRIX menu's keys, NAME(X) or NAME(Y,X) worked by the matrix call (id, what, the op's token, its
# casim name, X's matrix, Y's or None). A number answer is X=, a matrix or a root %XEXPR=
A2C = [[3], [5]]
MENU = [
    ("G01", "DET of a 2×2", "MATDET", "DET", A2, None),
    ("G02", "DET of a 4×4", "MATDET", "DET", A4, None),
    ("G03", "TRN of a 2×3", "MATTRN", "TRANSPOSE", [[1, 2, 3], [4, 5, 6]], None),
    ("G04", "INV of a 2×2, over one number", "MATINV", "INVERSE", A2, None),
    ("G05", "INV of the Hilbert 3×3", "MATINV", "INVERSE", H3, None),
    ("G06", "RANK of a singular 3×3", "MATRANK", "RANK", S3, None),
    ("G07", "RREF of a 2×4", "MATRREF", "RREF", [[2, 4, -2, 6], [1, 3, 1, 4]], None),
    ("G08", "LSOLV: Y the coefficients, X the right side", "MATLSOLVE", "LINSOLVE", A3, [[1], [0], [1]]),
    ("G09", "DOT of a row and a column", "MATDOT", "DOT", [[1, 2, 3]], [[4], [-5], [6]]),
    ("G10", "CROSS of two rows", "MATCROSS", "CROSS", [[1, 2, 3]], [[4, 5, 6]]),
    ("G11", "PROJ of Y onto X, shaped as X", "MATPROJ", "PROJ", [[3, 4, 0]], [[1], [1], [1]]),
    ("G12", "NORM with a square factor", "MATNORM", "NORM", [[2, 4, 4, 6]], None),
    ("G13", "NORM that is whole", "MATNORM", "NORM", [[3], [4]], None),
]


def menu_line(cid, what, tok, name, a, b):
    ans = answer(name, a, b)
    keys = f"EQ:{mat(a)} EQDROP" + (f" EQ:{mat(b)} EQDROP" if b is not None else "")
    exp = f"%XEXPR={ans}" if "[" in ans or "SQRT" in ans else f"X={ans} %XEXPR=none"
    return f"{cid} | {what} (oracle.py) | STU {keys} {tok} | {exp}"


def stack_line(cid, what, keys, ans):
    k = keys.replace("{A}", "EQ:" + mat(A2)).replace("{B}", "EQ:" + mat(B2))
    return f"{cid} | {what} (oracle.py) | STU {k} | %XEXPR={ans()}"


def line(cid, what, name, a, b):
    t = text(name, a, b)
    return f"{cid} | {what} (oracle.py) | STU EQ:{t} CASSIMP | %EQ={answer(name, a, b)} %ERRMSG=none %EQN=2"


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        want = {c[0]: line(*c) for c in CASES}
        want.update({c[0]: stack_line(*c) for c in STACK})
        want.update({c[0]: menu_line(*c) for c in MENU})
        got = {l.split(" | ")[0]: l for l in open(sys.argv[2]).read().split("\n") if l.split(" | ")[0] in want}
        bad = [k for k in want if got.get(k) != want[k]]
        print(f"oracle --check: {len(want) - len(bad)}/{len(want)} M, K and G lines are the oracle's" +
              (": differ " + " ".join(bad) if bad else ""))
        return 1 if bad else 0
    for c in CASES:
        print(line(*c))
    for c in STACK:
        print(stack_line(*c))
    for c in MENU:
        print(menu_line(*c))
    return 0


if __name__ == "__main__":
    sys.exit(main())
