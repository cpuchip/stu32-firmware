#!/usr/bin/env python3
# Every loaded .text/.literal section in two linker maps (named sections, and libraries' unnamed .literal pools), outside
# the given objects (casim.c.obj, whose source the pin changes): which moved in size, and of those, which moved in their
# "size before relaxing" too (the map prints none when a section wasn't shrunk: then the size itself). A section whose
# size before relaxing is the same in both maps moved by the linker's relaxation alone (relax.py's rule, over the whole
# map rather than D68's listed rows). Usage: relax-all.py OLDMAP NEWMAP EXCLUDE...
import re, sys
def secs(path):
    out, L = {}, open(path, errors='replace').read().split('\n')
    for i, l in enumerate(L):
        m = re.match(r'^ (\.(?:text|literal)(?:\.\S+)?)(\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+\S+)?\s*$', l)
        if not m: continue
        j = i if m.group(2) else i + 1
        if j >= len(L): continue
        mm = re.match(r'^\s*(?:\.\S+)?\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+)\s*$', L[j])
        if not mm or int(mm.group(1), 16) == 0: continue
        obj = re.sub(r'^.*/', '', mm.group(3))
        size = int(mm.group(2), 16)
        b = re.match(r'^\s+(0x[0-9a-f]+) \(size before relaxing\)', L[j + 1]) if j + 1 < len(L) else None
        key = (m.group(1), obj)
        k2, n = key, 1
        while k2 in out: n += 1; k2 = (key[0], key[1] + f'#{n}')
        out[k2] = (size, int(b.group(1), 16) if b else size)
    return out
o, n = secs(sys.argv[1]), secs(sys.argv[2])
ex = sys.argv[3:]
keep = lambda k: not any(e in k[1] for e in ex)
both = [k for k in o if k in n and keep(k)]
moved = [k for k in both if o[k][0] != n[k][0]]
real = [k for k in moved if o[k][1] != n[k][1]]
print(f"sections in both maps outside {ex}: {len(both)}; size moved {len(moved)}; size before relaxing moved {len(real)}")
print(f"only in old: {sum(1 for k in o if k not in n and keep(k))}; only in new: {sum(1 for k in n if k not in o and keep(k))}")
for k in real: print("  NOT relaxation:", k, o[k], n[k])
