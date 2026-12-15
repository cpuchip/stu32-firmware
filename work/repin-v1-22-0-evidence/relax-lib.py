#!/usr/bin/env python3
# relax.py reads named sections (.text.f, .literal.f); D68 also lists unnamed .literal pools of toolchain libraries
# ("object not in the build tree": libc, libgcc). For each such line, read the pool's size and its "size before relaxing"
# (when the map gives none, the pool was not shrunk: the size itself) for that object in the two maps. Relaxation alone
# moves a pool when its size before relaxing is the same in both. Usage: relax-lib.py D68_OUTPUT BOARD OLDMAP NEWMAP
import re, sys

def pools(path):
    out, L = {}, open(path, errors='replace').read().split('\n')
    for i, l in enumerate(L):
        m = re.match(r'^ \.literal\s+0x[0-9a-f]+\s+(0x[0-9a-f]+)\s+\S*/(lib\w+\.a\([^)]+\))\s*$', l)
        if not m: continue
        size = int(m.group(1), 16)
        n = re.match(r'^\s+(0x[0-9a-f]+) \(size before relaxing\)', L[i + 1]) if i + 1 < len(L) else None
        out[m.group(2)] = (size, int(n.group(1), 16) if n else size)
    return out

d68, board, old, new = sys.argv[1:5]
text = open(d68, errors='replace').read()
part = text.split(f'### {board}:')[1].split('\n### ')[0]
a, b = pools(old), pools(new)
n = bad = 0
for m in re.finditer(r'^- \.literal \S*/(lib\w+\.a\([^)]+\)): (\d+) -> (\d+) .*object not in the build tree', part, re.M):
    k = m.group(1); n += 1
    (sa, ra), (sb, rb) = a[k], b[k]
    assert (sa, sb) == (int(m.group(2)), int(m.group(3))), (k, sa, sb, m.groups())
    ok = ra == rb; bad += not ok
    print(f".literal {k}: relaxed {sa} -> {sb}, before relaxing {ra} -> {rb}: {'relaxation' if ok else 'NOT relaxation'}")
print(f"{board}: {n} library .literal pools, {n - bad} relaxation only, {bad} not")
