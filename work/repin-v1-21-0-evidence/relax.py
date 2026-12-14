#!/usr/bin/env python3
# For each loaded .text or .literal section D68 (.literal added at 1.20.0: the stand-in's libbid literal pools) lists as "object identical" (moved outside the changed sources), read its size and
# its "size before relaxing" from the two builds' linker maps. Relaxation alone moves a section when its size before
# relaxing is the same in both. Usage: relax.py D68_OUTPUT BOARD OLDMAP NEWMAP
import re, sys

def sections(path):
    out, lines = {}, open(path, errors='replace').read().split('\n')
    for i, l in enumerate(lines):
        m = re.match(r'^ (\.(?:text|literal)\.\S+)\s*$', l) or re.match(r'^ (\.(?:text|literal)\.\S+)\s+0x', l)
        if not m: continue
        rest = l[len(m.group(0)) - 2:] if l.strip() != m.group(1) else lines[i + 1]
        k = 0 if l.strip() != m.group(1) else 1
        mm = re.search(r'0x[0-9a-f]+\s+(0x[0-9a-f]+)\s+(\S+\((\S+)\))', lines[i + k])
        if not mm: continue
        size, obj = int(mm.group(1), 16), mm.group(3)
        nxt = lines[i + k + 1]
        bm = re.match(r'^\s+(0x[0-9a-f]+) \(size before relaxing\)', nxt)
        out[(m.group(1), obj)] = (size, int(bm.group(1), 16) if bm else size)
    return out

d68, board, old, new = sys.argv[1:5]
text = open(d68).read()
block = text.split('### ' + board + ':')[1].split('\n### ')[0]
want = re.findall(r'^- (\.(?:text|literal)\.\S+) \S*\((\S+)\): ([\d,]+) -> ([\d,]+) \(([+-][\d,]+)\): object identical', block, re.M)
o, n = sections(old), sections(new)
bad = 0
for sec, obj, a, b, d in want:
    so, sn = o.get((sec, obj)), n.get((sec, obj))
    if not so or not sn:
        print(f'{sec} ({obj}): not found in a map'); bad += 1; continue
    same = so[1] == sn[1]
    bad += not same
    print(f'{sec} ({obj}): relaxed {so[0]} -> {sn[0]}, before relaxing {so[1]} -> {sn[1]}: {"relaxation" if same else "NOT relaxation"}')
print(f'{board}: {len(want)} .text and .literal sections, {len(want) - bad} relaxation only, {bad} not')
