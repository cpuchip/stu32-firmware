# usage: python3 measure.py stress.json  (statuses, and each matrix answer's width in cells as the textbook display would set it:
# a÷b stacked to the wider part, SQRT(k) as √(k), × dropped, 2-cell gaps between columns, 2 for the brackets, ÷d as a prefactor)
import json,re,sys,collections
res=json.load(open(sys.argv[1]))
def split_top(s,ch):
    out,d,cur=[],0,''
    for c in s:
        if c in '([': d+=1
        if c in ')]': d-=1
        if c==ch and d==0: out.append(cur); cur=''
        else: cur+=c
    out.append(cur); return out
def cells(e):
    neg=e.startswith('-'); e=e[1:] if neg else e
    e=e.replace('SQRT(','√(').replace('×','')
    parts=split_top(e,'÷')
    return (max(len(parts[0]),len(parts[1])) if len(parts)==2 else len(e))+neg
kinds=collections.Counter(); widths=collections.defaultdict(list); lens=[]
for t,a in res:
    op=t.split('(')[0] if t[0].isalpha() else ('×' if '×' in t else '÷7')
    n=t.count('],[')+1 if op!='LINSOLVE' else None
    if a.startswith('[['):
        m=re.match(r'^(\[\[.*\]\])(?:÷(\d+))?$',a); body,div=m.group(1),m.group(2)
        rr=[split_top(r,',') for r in body[2:-2].split('],[')]
        ncol=max(len(r) for r in rr)
        colw=[max(cells(r[j]) for r in rr) for j in range(ncol)]
        w=sum(colw)+2*(ncol-1)+2+((len(div)+1) if div else 0)
        widths[(op,len(rr))].append(w); lens.append(len(a)); kinds[(op,'matrix')]+=1
    else:
        kinds[(op,a.split(':')[0].split(',')[0][:20])]+=1
for k,v in sorted(kinds.items()): print(k,v)
print("matrix answers",sum(len(v) for v in widths.values()),"longest text",max(lens))
for k,v in sorted(widths.items()):
    v.sort(); print(k,"n",len(v),"<=31:",sum(x<=31 for x in v),"<=62:",sum(x<=62 for x in v),"max",v[-1],"median",v[len(v)//2])
