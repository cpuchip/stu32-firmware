#!/usr/bin/env python3
"""T371 (work/matrix-screen.md §12): the matrix screen's answers worked again apart from casim, in Python's fractions.

Each case is the text an STU equation holds and the answer worked here by definition: the product entry by entry, the
determinant by cofactors, the inverse by the adjugate, LINSOLVE by the inverse and then checked by substitution back,
RANK and RREF by Gauss-Jordan in fractions, DOT, CROSS and PROJ by their formulas, NORM by the square root's square
factors pulled out. Printed in casim's forms (docs/language.md's matrix at 21de0a5): entries as integers or p÷q,
INVERSE's and LINSOLVE's answer as integers over one positive number (no ÷1), a root as k×SQRT(m).

    python3 oracle.py           the test lines (tests/matrix-screen-soroban.txt's M lines), one per case
    python3 oracle.py --check FILE   each M line's expectation in FILE is this oracle's answer for its text, and each
                                     eigenvector the file expects is one: A×v = λ×v exactly, v not 0 (step 8, §12)
    python3 oracle.py --eigen FILE   the eigenvector check alone (tests/107-soroban.txt, abacus #24544)
"""
import re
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


class Q:
    """a + b×u, u² = D (D 33 for SQRT(33), -1 for i): the field the eigenvectors' entries live in, exactly"""
    def __init__(self, a, b=0, d=None):
        self.a, self.b, self.d = F(a), F(b), d

    def _q(self, o):
        return o if isinstance(o, Q) else Q(o, 0, self.d)

    def _dd(self, o):
        return self.d if self.d is not None else o.d

    def __add__(self, o):
        o = self._q(o)
        return Q(self.a + o.a, self.b + o.b, self._dd(o))
    __radd__ = __add__

    def __neg__(self):
        return Q(-self.a, -self.b, self.d)

    def __sub__(self, o):
        return self + -self._q(o)

    def __rsub__(self, o):
        return self._q(o) - self

    def __mul__(self, o):
        o = self._q(o)
        d = self._dd(o)
        if self.b and o.b and d is None:
            raise ValueError("u² unknown")
        return Q(self.a * o.a + (self.b * o.b * d if self.b and o.b else 0), self.a * o.b + self.b * o.a, d)
    __rmul__ = __mul__

    def __truediv__(self, o):
        o = self._q(o)
        d = self._dd(o)
        conj = Q(o.a, -o.b, d)
        n = (o * conj).a
        r = self * conj
        return Q(r.a / n, r.b / n, d)

    def __rtruediv__(self, o):
        return self._q(o) / self

    def zero(self):
        return self.a == 0 and self.b == 0

    def __eq__(self, o):
        return (self - o).zero()


def entry(t):
    """one entry of casim's vector text, in Q: integers, p÷q, SQRT(m) (one m a vector), aib (a + b×i)"""
    import re
    m = re.fullmatch(r"(-?\d+)i(-?\d+)", t)
    if m:
        return Q(int(m.group(1)), int(m.group(2)), -1)
    t = t.replace("\u00d7", "*")
    roots = set(re.findall(r"SQRT\((\d+)\)", t))
    assert len(roots) <= 1, t
    d = int(roots.pop()) if roots else None
    if d is not None and re.search(r"SQRT\(\d+\)\*0i1", t):    # (#24544: SQRT(k)×0i1 is √-k, u² = -k)
        assert not re.search(r"SQRT\(\d+\)(?!\*0i1)", t), t
        t, d = re.sub(r"SQRT\(\d+\)\*0i1", "R", t), -d
    e = re.sub(r"SQRT\(\d+\)", "R", t).replace("\u00f7", "/")
    assert re.fullmatch(r"[-+*/()R0-9]*", e), t
    e = re.sub(r"\d+", lambda m: f"F({m.group(0)})", e)
    x = eval(e, {"F": F, "R": Q(0, 1, d)})
    return x if isinstance(x, Q) else Q(x, 0, d)


def column(t):
    """[[a],[b],...] in Q, split at the top level's commas"""
    assert t.startswith("[[") and t.endswith("]]"), t
    return [entry(x) for x in t[2:-2].split("],[")]


def eigen_ok(a, v):
    """A×v = λ×v exactly for one λ, and v not 0; λ as Q, or None"""
    av = [sum((Q(x) * y for x, y in zip(r, v)), Q(0)) for r in a]
    k = next((i for i, x in enumerate(v) if not x.zero()), None)
    if k is None:
        return None
    lam = av[k] / v[k]
    return lam if all(p == lam * x for p, x in zip(av, v)) else None


def eigen_lines(path):
    """each line that opens EIGVC's pages and expects a vector (%EIGVEC=k:v, or X after ENTER): its A, its vector"""
    out = []
    for l in open(path).read().split("\n"):
        f = l.split(" | ")
        if len(f) != 4 or ("MATEIGVC" not in f[2] and "EIGENVECTORS(" not in f[2]):
            continue
        a = f[2].split("EQ:", 1)[1].split()[0]
        vs = [ex.split(":", 1)[1] for ex in f[3].split() if ex.startswith("%EIGVEC=") and ex != "%EIGVEC=-"]
        vs += [ex[len("%XEXPR="):] for ex in f[3].split() if ex.startswith("%XEXPR=[[") and "ENTER" in f[2].split()
               and not any("," in r for r in ex[len("%XEXPR=[["):-2].split("],["))]   # (X a column: ENTER copied a
                                                # vector; V11's X is A, nothing copied)
        if vs:                                  # (the refusals' lines expect no vector, and their A isn't one)
            a = re.search(r"\[\[.*?\]\]", a).group(0)   # (the matrix, however wrapped: EIGENVECTORS(...), (...);
                                                # #24569)
            rows = [[int(x) for x in r.split(",")] for r in a[2:-2].split("],[")]
            out += [(f[0], rows, v) for v in vs]
    return out


def line(cid, what, name, a, b):
    t = text(name, a, b)
    return f"{cid} | {what} (oracle.py) | STU EQ:{t} CASSIMP | %EQ={answer(name, a, b)} %ERRMSG=none %EQN=2"


def main():
    if len(sys.argv) > 2 and sys.argv[1] == "--eigen":
        eig = eigen_lines(sys.argv[2])
        ebad = [cid for cid, a, v in eig if eigen_ok(a, column(v)) is None]
        print(f"oracle --eigen: {len(eig) - len(ebad)}/{len(eig)} expected eigenvectors are A's (A×v = λ×v, v not 0)" +
              (": not " + " ".join(ebad) if ebad else ""))
        return 1 if ebad or not eig else 0
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        want = {c[0]: line(*c) for c in CASES}
        want.update({c[0]: stack_line(*c) for c in STACK})
        want.update({c[0]: menu_line(*c) for c in MENU})
        got = {l.split(" | ")[0]: l for l in open(sys.argv[2]).read().split("\n") if l.split(" | ")[0] in want}
        bad = [k for k in want if got.get(k) != want[k]]
        print(f"oracle --check: {len(want) - len(bad)}/{len(want)} M, K and G lines are the oracle's" +
              (": differ " + " ".join(bad) if bad else ""))
        eig = eigen_lines(sys.argv[2])
        ebad = [cid for cid, a, v in eig if eigen_ok(a, column(v)) is None]
        print(f"oracle --check: {len(eig) - len(ebad)}/{len(eig)} expected eigenvectors are A's (A×v = λ×v, v not 0)" +
              (": not " + " ".join(ebad) if ebad else ""))
        return 1 if bad or ebad or not eig else 0
    for c in CASES:
        print(line(*c))
    for c in STACK:
        print(stack_line(*c))
    for c in MENU:
        print(menu_line(*c))
    return 0


if __name__ == "__main__":
    sys.exit(main())
