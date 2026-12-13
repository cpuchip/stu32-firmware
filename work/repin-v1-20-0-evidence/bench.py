#!/usr/bin/env python3
"""bench.py casbench|stepbench OLD_LOG NEW_LOG: each case's median time over the passes in each console log (the stand-in's
CASBENCH; STEPBENCH on either image: the op and every steps page, "all"), the new/old ratio and each side's spread, and
whether the status, length/count and stack lines agree between the pins. The 1.20.0 repin's timing check (abacus #23202)."""
import re, statistics, sys
PATS = {"casbench": re.compile(r"casbench: (.+?)\s+(\d+) us (st -?\d+ added \d+ len \d+) stack-free (\d+)"),
        "stepbench": re.compile(r"stepbench: (.+?)\s+op (-?\d+ steps \d+ \d+) open (\d+) us page max (\d+) us all (\d+) us")}
def read(kind, path):
    d = {}
    for line in open(path, errors="replace"):
        m = PATS[kind].search(line)
        if not m: continue
        if kind == "casbench": d.setdefault(m.group(1), []).append((int(m.group(2)), m.group(3)))
        else: d.setdefault(m.group(1), []).append((int(m.group(5)), m.group(2)))
    return d
kind, old, new = sys.argv[1:4]
a, b = read(kind, old), read(kind, new)
assert a and list(a) == list(b), "the two logs list different cases"
n_a, n_b = len(next(iter(a.values()))), len(next(iter(b.values())))
print(f"| case | old us (median of {n_a}) | new us (median of {n_b}) | new/old | spread old, new | same answer shape |")
print("|---|---:|---:|---:|---:|:---:|")
ratios = []
for k in a:
    ta, tb = [x[0] for x in a[k]], [x[0] for x in b[k]]
    ma, mb = statistics.median(ta), statistics.median(tb)
    same = {x[1] for x in a[k]} == {x[1] for x in b[k]} and len({x[1] for x in a[k]}) == 1
    r = mb / ma; ratios.append(r)
    print(f"| {k} | {ma:,.0f} | {mb:,.0f} | {r:.3f} | {(max(ta)-min(ta))/ma:.1%}, {(max(tb)-min(tb))/mb:.1%} | {'yes' if same else 'NO'} |")
print(f"\n{kind}: new/old median {statistics.median(ratios):.3f}, min {min(ratios):.3f}, max {max(ratios):.3f} over {len(ratios)} cases")
