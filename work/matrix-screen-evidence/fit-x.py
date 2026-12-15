# usage: python3 fit-x.py stress.json  (each matrix answer's box as tbook would set it, against X's area on STU's stack:
# 378 px wide (NUM_X 20 to NUM_R 398) and 92 px tall (XE_TOP 112 to TB_BOT 204), screen.c. A row is 17s tall when an entry in
# it is a fraction (tbook's TB_DIV: 7s+3s+7s), else 7s; rows 3s apart (LGAP); the brackets 2s over each end; a cell 6s wide.
# Width as measure.py: 2-cell gaps, 2 for the brackets, ÷d as a stacked 1/d prefactor (its own cells).)
import json,re,sys,collections
def split_top(s,ch):
    out,d,cur=[],0,''
    for c in s:
        if c in '([': d+=1
        if c in ')]': d-=1
        if c==ch and d==0: out.append(cur); cur=''
        else: cur+=c
    out.append(cur); return out
def cell(e):
    neg=e.startswith('-'); e=e[1:] if neg else e
    e=e.replace('SQRT(','√(').replace('×','')
    p=split_top(e,'÷')
    return ((max(len(p[0]),len(p[1])) if len(p)==2 else len(e))+neg, len(p)==2)
def box(ans,s):
    m=re.match(r'^(\[\[.*\]\])(?:÷(\d+))?$',ans); body,div=m.group(1),m.group(2)
    rr=[split_top(r,',') for r in body[2:-2].split('],[')]
    nc=max(len(r) for r in rr)
    colw=[max(cell(r[j])[0] for r in rr) for j in range(nc)]
    cells=sum(colw)+2*(nc-1)+2+(len(div)+1 if div else 0)
    h=sum(17*s if any(cell(e)[1] for e in r) else 7*s for r in rr)+3*s*(len(rr)-1)+4*s
    if div: h=max(h,17*s)
    return cells*6*s,h
res=json.load(open(sys.argv[1])); c=collections.Counter(); tot=collections.Counter()
for t,a in res:
    if not a.startswith('[['): continue
    n=t.count('],[')+1 if not t.startswith('LINSOLVE') else 'b'
    k=('LINSOLVE' if t.startswith('LINSOLVE') else t.split('(')[0] if t[0].isalpha() else ('×' if '×' in t else '÷7'), a.count('],[')+1)
    tot[k]+=1
    for s in (3,2,1):
        w,h=box(a,s)
        if w<=378 and h<=92: c[(k,s)]+=1; break
    else: c[(k,'neither')]+=1
    w,h=box(a,2)
    if not (w<=378 and h<=92) and w<=380 and h<=182: c[(k,'full2')]+=1
print("# (op, rows): answers; on X (378 x 92 px, tb_fit tries 3 then 2): at scale 3; else 2; else 1; else neither;"
      " and of those not on X at 2, how many fit a full view (380 x 182 px) at scale 2")
for k in sorted(tot): print(k, tot[k], c[(k,3)], c[(k,2)], c[(k,1)], c[(k,'neither')], c[(k,'full2')])
for s in (3,2,1,'neither','full2'): print(s, sum(v for (k,t),v in c.items() if t==s))
