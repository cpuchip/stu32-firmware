# The Casimir 1.16.0 repin: every S line's set in tests/repin-v1-16-0-soroban.txt checked apart, in Python floats, from
# the file's own text (the typed EQ: and the expected %CASREP). No casim code. At 4,001 points from -5 to 5, plus each
# endpoint and 1E-9 to either side of it, the typed relation's truth must equal the printed set's (any one row holds).
# At an irrational endpoint (a SQRT in its text) a float can't decide a strict comparison (X^2 at SQRT(2)÷2 is
# 0.5000000000000001), so there the typed sides must agree to 1E-12 (the endpoint is a root) and the relation holds
# exactly when it is ≤ or ≥; the rows are still read in floats, which compare the same float exactly.
# Run from the repo root:  python3 work/repin-v1-16-0-evidence/sets.py [--perturb]
# --perturb moves every printed endpoint by 1E-6 and swaps NO SOLUTION with EVERY X; each row must then read MISMATCH.
import math, re, sys

PERTURB = "--perturb" in sys.argv
FILE = "tests/repin-v1-16-0-soroban.txt"


def to_py(t):
    t = t.replace("×", "*").replace("÷", "/").replace("^", "**").replace("≤", "<=").replace("≥", ">=")
    return re.sub(r"\bSQRT\(", "sqrt(", t)


def ev(t, x):
    return eval(to_py(t), {"__builtins__": {}}, {"sqrt": math.sqrt, "X": x})


def chained(t, x):                  # "1<X<2" is 1<X and X<2, as Python reads a chain
    return bool(ev(t, x))


def ends(rows):                      # (value, irrational) for each endpoint
    out = []
    for r in rows:
        for side in re.split(r"<=|>=|<|>|=", to_py(r)):
            if "X" not in side:
                out.append((eval(side, {"__builtins__": {}}, {"sqrt": math.sqrt}), "sqrt" in side))
    return out


def at_root(typed, x):              # the typed relation at one of its roots: its sides must agree; True for ≤ and ≥
    l, op, r = re.split(r"(<=|>=|<|>)", to_py(typed))
    g = {"__builtins__": {}}
    v = {"sqrt": math.sqrt, "X": x}
    if abs(eval(l, g, v) - eval(r, g, v)) > 1e-12:
        return None
    return op in ("<=", ">=")


results = []
for ln in open(FILE, encoding="utf-8"):
    m = re.match(r"^(S\d\d) \| .*? \| .*?EQ:(\S+) .*\| (.*)$", ln.rstrip("\n"))
    if not m or "%CASREP=" not in m.group(3):
        continue
    i, typed, rep = m.group(1), m.group(2), re.search(r"%CASREP=(\S+)", m.group(3)).group(1).replace("_", " ")
    if PERTURB and rep in ("NO SOLUTION", "EVERY X"):
        rep = "EVERY X" if rep == "NO SOLUTION" else "NO SOLUTION"
    rows = rep.split(": ", 1)[1].split("; ") if rep.startswith("SOLVED: ") else []
    if PERTURB and rows:            # every number in each row moved up by 1E-6
        rows = [re.sub(r"(SQRT\(\d+\)÷\d+|\d+(?:\.\d+)?)", r"(\1+0.000001)", r) for r in rows]
    pts = [(-5 + k * 0.0025, False) for k in range(4001)]
    for e, irr in ends(rows if not PERTURB else rep.split(": ", 1)[1].split("; ") if rows else []):
        pts += [(e, irr), (e - 1e-9, False), (e + 1e-9, False)]
    bad = 0
    for x, irr in pts:
        want = at_root(typed, x) if irr else chained(typed, x)
        got = True if rep == "EVERY X" else False if rep == "NO SOLUTION" else any(chained(r, x) for r in rows)
        bad += want != got
    results.append((i, bad == 0))
    print(f"{i} {'ok' if bad == 0 else 'MISMATCH'}  {typed} : {rep}  ({len(pts)} points, {bad} differ)")
print(f"rows {len(results)}, mismatches {sum(not ok for _, ok in results)}")
if PERTURB:
    print("control: rows not MISMATCH:", " ".join(i for i, ok in results if ok) or "none")
