# D59 (tests/056-soroban.txt) at the Casimir 1.15.0 repin: the integral of
# (2X^2+3X+2)(X^4+X^3-X^2+7X+7)(X^4-X^3+X^2+X+3)(5X-1) from SQRT(2) to SQRT(3), done exactly
# in Q(SQRT(2), SQRT(3)) with Python's fractions (no casim code), against the printed answers.
from fractions import Fraction as F
def mul(p, q):
    r = [0] * (len(p) + len(q) - 1)
    for i, a in enumerate(p):
        for j, b in enumerate(q):
            r[i + j] += a * b
    return r
# coefficients, lowest power first
poly = mul(mul(mul([2, 3, 2], [7, 7, -1, 1, 1]), [3, 1, 1, -1, 1]), [-1, 5])
anti = [F(0)] + [F(c, k + 1) for k, c in enumerate(poly)]   # F(X) = sum anti[k] X^k
def at_root(a):
    """F(SQRT(a)) as (rational part, coefficient of SQRT(a))."""
    rat, rad = F(0), F(0)
    for k, c in enumerate(anti):
        if k % 2 == 0: rat += c * a ** (k // 2)
        else: rad += c * a ** (k // 2)
    return rat, rad
r3, s3 = at_root(3)
r2, s2 = at_root(2)
exact = {"1": r3 - r2, "SQRT(3)": s3, "SQRT(2)": -s2}
print("exact: rational", exact["1"], " SQRT(3)", exact["SQRT(3)"], " SQRT(2)", exact["SQRT(2)"])
new = {"1": F(120883, 40), "SQRT(3)": F(1054233, 385), "SQRT(2)": F(-3255172, 3465)}
print("1.15.0's answer -3255172×SQRT(2)÷3465+1054233×SQRT(3)÷385+120883÷40:",
      "EQUAL" if new == exact else "DIFFERENT", {k: (new[k], exact[k]) for k in new if new[k] != exact[k]})
# 1.14.0's decimal form, each a^(k+0.5) = a^k SQRT(a), the decimals as typed
def half(a, k): return F(a) ** k            # a^(k+1/2) = a^k * SQRT(a)
old = {"1": F("3022.075"),
       "SQRT(2)": 42 - 149 * half(2, 1) - F("86.2") * half(2, 2) - F(131, 7) * half(2, 3) - F(85, 9) * half(2, 4) - F(13, 11) * half(2, 5),
       "SQRT(3)": -42 + 149 * half(3, 1) + F("86.2") * half(3, 2) + F(131, 7) * half(3, 3) + F(85, 9) * half(3, 4) + F(13, 11) * half(3, 5)}
print("1.14.0's decimal form, read exactly:", "EQUAL" if old == exact else "DIFFERENT", {k: (old[k], exact[k]) for k in old if old[k] != exact[k]})
import math
print("value", float(exact["1"]) + float(exact["SQRT(3)"]) * math.sqrt(3) + float(exact["SQRT(2)"]) * math.sqrt(2))
# control: one coefficient off by one in the last digit must read DIFFERENT
bad = dict(new); bad["SQRT(3)"] = F(1054234, 385)
print("control (1054233 -> 1054234):", "EQUAL" if bad == exact else "DIFFERENT")
