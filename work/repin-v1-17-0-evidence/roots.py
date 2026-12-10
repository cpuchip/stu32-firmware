#!/usr/bin/env python3
"""The 1.17.0 repin's roots checked apart (soroban). From a vector file's own text, with no casim code: each line that
types an equation (EQ:) and solves it (CASSOLVE:X) with an expected %CASREP is read; the polynomial's roots are found
numerically (Durand-Kerner, from the typed text evaluated in Python complex floats), and compared with the roots the
report prints: with CASCPLX every root once (a MULT n row n times), without it the real roots, in ascending order, and
"SOLVED, n CPLX" counting the rest; NO REAL ROOTS when none is real. PARTIAL and refusals aren't judged (listed SKIP).
A line whose relation is <, >, ≤ or ≥ is judged at the printed set's ends and between them, as sets.py did at 1.16.0.
--perturb: the control; the first sign in each printed root is turned (+ for -, or - prefixed), and every judged line
must then read MISMATCH. A NO REAL ROOTS line has no root to turn, so it's judged as it stands; its control is a
planted line (roots-plant.txt: a polynomial with real roots, reported NO REAL ROOTS), which must read MISMATCH."""
import cmath, re, sys

def py(t):
    t = t.replace("_", " ").replace("×", "*").replace("÷", "/").replace("^", "**").replace("SQRT(", "sqrt(")
    return t.replace("0i1", "1j")

def fn(text):
    e = py(text)
    if "=" in e:
        l, r = e.split("=", 1)
        e = f"({l})-({r})"
    return lambda X: eval(e, {"sqrt": cmath.sqrt}, {"X": X})

def coeffs(p, n=16):
    w = [cmath.exp(2j * cmath.pi * j / n) for j in range(n)]
    v = [p(2 * x) for x in w]               # radius 2 keeps the DFT well conditioned for these degrees
    c = [sum(v[j] * w[j] ** (-k) for j in range(n)) / n / 2 ** k for k in range(n)]
    deg = max(k for k in range(n) if abs(c[k]) > 1e-9)
    return [x.real for x in c[:deg + 1]]

def roots(c):
    n = len(c) - 1
    a = c[-1]
    p = lambda z: sum(ck * z ** k for k, ck in enumerate(c))
    z = [(0.4 + 0.9j) ** k for k in range(n)]
    for _ in range(2000):
        z = [zi - p(zi) / (a * prod(zi - zj for j, zj in enumerate(z) if j != i)) for i, zi in enumerate(z)]
    return z

def prod(xs):
    r = 1
    for x in xs: r *= x
    return r

def turned(r):
    m = re.search(r"[+-]", r)
    return r[:m.start()] + ("+" if r[m.start()] == "-" else "-") + r[m.end():] if m and m.start() > 0 else \
        (r[1:] if r.startswith("-") else "-" + r)

def match(want, got):
    got = list(got)
    for w in want:
        k = min(range(len(got)), key=lambda i: abs(got[i] - w), default=None)
        if k is None or abs(got[k] - w) > 1e-7 * max(1, abs(w)): return False
        got.pop(k)
    return not got

def judge(eq, cplx, rep, perturb):
    rel = re.search(r"(<=|>=|≤|≥|<|>)", eq)
    if rep.startswith("PARTIAL") or not rep.startswith(("SOLVED", "NO_REAL", "NO_SOL", "EVERY")):
        return "SKIP", rep
    if rel:
        return judge_set(eq, rel.group(1), rep, perturb)
    p = fn(eq)
    z = roots(coeffs(p))
    real = sorted(x.real for x in z if abs(x.imag) < 1e-7)
    if rep.startswith("NO_REAL"):
        return ("OK" if not real else "MISMATCH"), f"{len(z)} roots, {len(real)} real" + (" (not turned)" if perturb else "")
    head, _, body = rep.partition(":_")
    rows = body.split(";_")
    if perturb: rows = [r[:2] + turned(r[2:]) for r in rows]
    vals = []
    for r in rows:
        m = re.fullmatch(r"X=(.*?)(?:_\(MULT_(\d+)\))?", r)
        v = complex(eval(py(m.group(1)), {"sqrt": cmath.sqrt}))
        vals += [v] * int(m.group(2) or 1)
    if cplx:
        ok = match(vals, z)
    else:
        n = int(re.search(r"(\d+)_CPLX", head).group(1)) if "CPLX" in head else 0
        ok = all(abs(v.imag) < 1e-12 for v in vals) and match(vals, real) and n == len(z) - len(real) and \
            [v.real for v in vals] == sorted(v.real for v in vals)
    return ("OK" if ok else "MISMATCH"), f"{len(vals)} printed, {len(z)} roots ({len(real)} real)"

def judge_set(eq, op, rep, perturb):
    l, r = re.split(r"<=|>=|≤|≥|<|>", eq)
    p = fn(f"{l}={r}")
    holds = {"<": lambda v: v < 0, ">": lambda v: v > 0, "≤": lambda v: v <= 0, "≥": lambda v: v >= 0}[op]
    _, _, body = rep.partition(":_")
    pieces = body.split(";_")
    if perturb: pieces = [turned(x) for x in pieces]
    ins = []
    for x in pieces:
        m = re.fullmatch(r"(.*?)<X<(.*)", x)
        lo, hi = (complex(eval(py(g), {"sqrt": cmath.sqrt})).real for g in m.groups())
        ins.append((lo, hi))
    ends = sorted(e for pr in ins for e in pr)
    pts = [-6 + k * 0.003 for k in range(4001)] + [e + d for e in ends for d in (-1e-9, 1e-9)]
    bad = sum(holds(p(t).real) != any(lo < t < hi for lo, hi in ins) for t in pts if all(abs(t - e) > 1e-12 for e in ends))
    bad += sum(abs(p(e).real) > 1e-9 for e in ends)
    return ("OK" if not bad else "MISMATCH"), f"{len(pts)} points, {len(ends)} ends, {bad} disagree"

def main():
    perturb = "--perturb" in sys.argv
    files = [a for a in sys.argv[1:] if not a.startswith("--")]
    tally = {}
    for f in files:
        for line in open(f, encoding="utf-8"):
            if line.startswith("#") or "|" not in line: continue
            vid, _, keys, exp = [s.strip() for s in line.split("|")]
            m = re.search(r"EQ:(\S+) CASSOLVE:X$", keys)
            e = re.search(r"%CASREP=(\S+)", exp)
            if not m or not e: continue
            v, why = judge(m.group(1), "CASCPLX" in keys, e.group(1), perturb)
            tally[v] = tally.get(v, 0) + 1
            print(f"{vid} {v}: {m.group(1)} {'CPLX ' if 'CASCPLX' in keys else ''}-> {why}")
    print(", ".join(f"{k} {n}" for k, n in sorted(tally.items())))

main()
