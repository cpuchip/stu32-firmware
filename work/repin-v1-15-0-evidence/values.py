# The Casimir 1.15.0 repin: every R, C, D and K value in tests/repin-v1-15-0-soroban.txt checked apart, in Python
# floats, from the file's own text (the typed EQ: and the expected %EQ / %CASREP). No casim code; the calculator's text
# is turned into Python by to_py() below. Run from the repo root:
#   python3 work/repin-v1-15-0-evidence/values.py [--perturb]
# --perturb scales every printed value by 1+1E-8 (a derivative by 1+1E-5, a condition's threshold by 1+1E-6), and each
# row must then read MISMATCH (the control: the check can fail).
import cmath, math, re, sys

PERTURB = "--perturb" in sys.argv
TOL = 1e-12
FILE = "tests/repin-v1-15-0-soroban.txt"


def to_py(t):
    t = t.replace("×", "*").replace("÷", "/").replace("^", "**").replace("π", "pi").replace("0i1", "1j")
    t = re.sub(r"\bSQRT\(", "sqrt(", t)
    for f in ("SIN", "COS", "ATAN", "ABS"):
        t = re.sub(rf"\b{f}\(", f.lower() + "(", t)
    return t


def ev(t, **v):
    env = {"pi": math.pi, "sqrt": cmath.sqrt if v.pop("_c", False) else math.sqrt, "sin": math.sin, "cos": math.cos,
           "atan": math.atan, "abs": abs}
    env.update(v)
    return eval(to_py(t), {"__builtins__": {}}, env)


def deg(f):
    return lambda x: f(x * math.pi / 180)


def simpson(f, a, b, n=200000):
    h = (b - a) / n
    s = f(a) + f(b) + 4 * sum(f(a + (2 * i - 1) * h) for i in range(1, n // 2 + 1)) + 2 * sum(f(a + 2 * i * h) for i in range(1, n // 2))
    return s * h / 3


def close(a, b, tol=TOL):
    return abs(a - b) <= tol * max(1.0, abs(a), abs(b))


rows = {}
for ln in open(FILE, encoding="utf-8"):
    m = re.match(r"^([A-Z]\d\d) \| (.*?) \| (.*?) \| (.*)$", ln.rstrip("\n"))
    if m:
        rows[m.group(1)] = (m.group(3), m.group(4))


def typed(i):
    return re.search(r"EQ:(\S+)", rows[i][0]).group(1)


def expect(i, key="EQ"):
    return re.search(rf"%{key}=(\S+)", rows[i][1]).group(1)


def pf(x, by=1e-8):             # the perturbed printed value
    return x * (1 + by) if PERTURB else x


results = []


def report(i, ok, detail):
    results.append((i, ok))
    print(f"{i} {'ok' if ok else 'MISMATCH'}  {detail}")


# SIMP: the typed text and the printed one are the same number (R19 at X = 0.3, 1.7, 5)
for i in [f"R{k:02d}" for k in range(1, 20)] + ["K01", "K02", "K03", "K07", "K08", "K09"]:
    a = typed(i)
    b = expect(i)
    xs = [0.3, 1.7, 5.0] if "X" in a else [None]
    worst = 0.0
    ok = True
    for x in xs:
        va = ev(a, X=x) if x is not None else ev(a)
        vb = pf(ev(b, X=x) if x is not None else ev(b))
        worst = max(worst, abs(va - vb) / max(1, abs(va)))
        ok &= close(va, vb)
    report(i, ok, f"{a} = {b}  (worst rel {worst:.1E})")

# K04, K05: a negative radicand keeps its rule (no real value; nothing to compare); K06 UNDEFINED. Stated, not checked.

# C01: d/dX of the printed antiderivative against the typed integrand, 41 points from -2.5 to 2.5
F = expect("C01")
f = typed("C01")
h = 1e-5
worst = 0.0
for k in range(41):
    x = -2.5 + k * 0.125
    d = (ev(F, X=x + h) - ev(F, X=x - h)) / (2 * h)
    worst = max(worst, abs(pf(d, 1e-5) - ev(f, X=x)) / max(1, abs(ev(f, X=x))))
report("C01", worst < 1e-7, f"F' against f at 41 points, worst rel {worst:.1E}")

# C02: SIN(X)^3 from 0 to π÷6 (RAD); C03: COS(X)^3 from 30 to 60 in DEG (X in degrees)
v = simpson(lambda x: ev(typed("C02"), X=x), 0, math.pi / 6)
report("C02", close(v, pf(ev(expect("C02"))), 1e-10), f"Simpson {v!r} against {ev(expect('C02'))!r}")
v = simpson(lambda x: math.cos(x * math.pi / 180) ** 3, 30, 60)
report("C03", close(v, pf(ev(expect("C03"))), 1e-10), f"Simpson (degrees) {v!r} against {ev(expect('C03'))!r}")
# D01: 0.5×(...) from SQRT(2) to π
v = simpson(lambda x: ev(typed("D01"), X=x), math.sqrt(2), math.pi)
report("D01", close(v, pf(ev(expect("D01"))), 1e-10), f"Simpson {v!r} against {ev(expect('D01'))!r}")
# K12, K15, K16: the answers that stand on both pins
v = simpson(lambda x: ev(typed("K12"), X=x, K=1.37), math.pi / 2, -math.pi / 2)
report("K12", close(v, pf(ev(expect("K12"), K=1.37)), 1e-10), f"Simpson (K=1.37) {v!r}")
v = simpson(lambda x: ev(typed("K15"), X=x), math.pi / 2, -math.pi / 2)
report("K15", close(v, pf(ev(expect("K15"))), 1e-10), f"Simpson {v!r}")
v = simpson(lambda x: ev(typed("K16"), X=x, K=1.37), -1, 1)
report("K16", close(v, pf(ev(expect("K16"), K=1.37)), 1e-10), f"Simpson (K=1.37) {v!r}")

# C04: both roots substituted at B = ±5, ±7.3, ±2×SQRT(6); the condition's threshold against SQRT(24) (the discriminant's zero)
rep = expect("C04", "CASREP")
parts = rep.split(":_", 1)[1].split(";_")
ok = True
worst = 0.0
for B in (5.0, -5.0, 7.3, -7.3, 2 * math.sqrt(6) + 1e-9):
    for r in parts[:2]:
        x = pf(ev(r.split("=", 1)[1], B=B))
        res = 2 * x * x + B * x + 3
        worst = max(worst, abs(res))
        ok &= abs(res) < 1e-6 if B == 2 * math.sqrt(6) + 1e-9 else abs(res) < 1e-12 * max(1, B * B)
thr = ev(parts[2].split("≥", 1)[1]) * ((1 + 1e-6) if PERTURB else 1)
ok &= close(thr, math.sqrt(24))
report("C04", ok, f"roots substituted, worst residual {worst:.1E}; threshold {thr!r} against SQRT(24)")

# C05: the real root cubed is 1/2; C06: all three roots cubed are 1/2
r = pf(ev(expect("C05", "CASREP").split("X=", 1)[1]))
report("C05", close(r ** 3, 0.5), f"root {r!r}, cubed {r ** 3!r}")
rep = expect("C06", "CASREP")
roots = [pf(complex(ev(p.split("=", 1)[1], _c=True))) for p in rep.split(":_", 1)[1].split(";_")]
cubes = [z ** 3 for z in roots]
report("C06", all(abs(c - 0.5) < 1e-12 for c in cubes) and len({round(z.imag, 9) for z in roots}) == 3,
       f"3 roots, cubes {[f'{c.real:.15f}{c.imag:+.1E}j' for c in cubes]}")

# C07: d/dX of X÷SQRT(2), by central difference
d = (ev(typed("C07"), X=1 + h) - ev(typed("C07"), X=1 - h)) / (2 * h)
report("C07", close(pf(d, 1e-5), ev(expect("C07")), 1e-9), f"difference {d!r} against {ev(expect('C07'))!r}")

# C08 and K11: the Σ's row and value. The ratio is 1/(2X^2), so the sum converges for ABS(X) > 1/SQRT(2);
# the value against direct summation (2,000 terms) at X = 0.8, 1.3, -2.
thr = ev(expect("C08").split(">", 1)[1]) * ((1 + 1e-6) if PERTURB else 1)
report("C08", close(thr, 1 / math.sqrt(2)), f"threshold {thr!r} against 1/SQRT(2)")
ok = True
for x in (0.8, 1.3, -2.0):
    direct = sum(((0.5) * x ** -2) ** (k + 1) for k in range(2000))
    ok &= close(direct, pf(ev(expect("K11"), X=x)), 1e-12)
report("K11", ok, "against 2,000 terms at X = 0.8, 1.3, -2")

bad = [i for i, ok in results if not ok]
print(f"rows {len(results)}, mismatches {len(bad)}" + (f": {' '.join(bad)}" if bad else ""))
if PERTURB:
    print("control: rows not MISMATCH:", " ".join(i for i, ok in results if ok) or "none")
