# usage: python3 fit-pages.py CASIM_056_PROTOTYPE 056-classes.py N
# EIGENVECTORS' pages (casim's CAS 056 prototype, work/056-proto.diff off 929f272, `casim steps matrix`), N matrices of each
# class and size of casim's work/056-classes.py, real and --complex, at 16,384 B; each vector page laid out as the
# blueprint's §10 proposes, inside the step pager's area, 380 x 182 px (TB_W, TB_TOP 22 to TB_BOT 204, screen.c):
#   line 1, the eigenvalue by tbook: 7s, or 17s with a fraction, +2s with a root (the radical's bar);
#   line 2, "(MULT k)  g VECTORS" as text at scale 2, 14 px;
#   then the vectors side by side, each a column as §4's grid (a row 17s with a fraction in any vector's entry at it,
#   +2s with a root, else 7s; rows 3s apart; brackets 2s over each end), 2 cells apart;
#   6 px between the three parts. Fit at s=2 throughout; else line 1 at 2 and the vectors at 1; else all at 1; else neither.
import json,re,sys,collections,random,subprocess
C=sys.argv[1]; g={}; exec(open(sys.argv[2]).read(),g); CLASSES,text=g['CLASSES'],g['text']; N=int(sys.argv[3])
def split_top(s,ch):
    out,d,cur=[],0,''
    for c in s:
        if c in '([': d+=1
        if c in ')]': d-=1
        if c==ch and d==0: out.append(cur); cur=''
        else: cur+=c
    out.append(cur); return out
def term(e):  # (cells, height in units of s)
    neg=e.startswith('-'); e=e[1:] if neg else e
    root='SQRT(' in e; e=e.replace('SQRT(','√(').replace('×','').replace('(','').replace(')','')
    p=split_top(e,'÷')
    w=(max(len(p[0]),len(p[1])) if len(p)==2 else len(e))+neg
    return w,(17 if len(p)==2 else 7)+(2 if root else 0)
def layout(page,s1,s2):
    m=re.match(r'^X=(.*?)(?: \(MULT (\d+)\))?, (\d+) VECTORS?: (.*)$',page)
    lam,vecs=m.group(1),m.group(4)
    cols=[ [r for r in v[2:-2].split('],[')] for v in split_top(vecs.replace(', [[',',[['),',') if v.startswith('[[')]
    lw,lh=term(lam); w1=(lw+2)*6*s1; h1=lh*s1
    n=len(cols[0]); rowh=[max(term(c[i])[1] for c in cols) for i in range(n)]
    colw=[max(term(e)[0] for e in c)+2 for c in cols]
    w3=(sum(colw)+2*(len(cols)-1))*6*s2; h3=sum(rowh)*s2+3*s2*(n-1)+4*s2
    return max(w1,w3,10*12), h1+6+14+6+h3
res=collections.Counter(); worst=[]
for name,gen,ns in CLASSES:
    for n in ns:
        r=random.Random(sum(map(ord,name))*10+n)
        for cx in (False,True):
            for _ in range(N):
                t=text(gen(n,r))
                p=subprocess.run([C]+(['--complex'] if cx else [])+['--arena','16384','steps','matrix','EIGENVECTORS('+t+')','X','RAD'],capture_output=True,text=True)
                if p.returncode: continue
                for l in p.stdout.splitlines()[1:]:
                    page=l.split(': ',1)[1]
                    if not page.startswith('X='): continue
                    for k,(s1,s2) in (('2/2',(2,2)),('2/1',(2,1)),('1/1',(1,1))):
                        w,h=layout(page,s1,s2)
                        if w<=380 and h<=182: res[k]+=1; break
                    else:
                        res['neither']+=1; worst.append(page)
                    res['pages']+=1
print("# vector pages:",res['pages'],"| all at scale 2:",res['2/2'],"| eigenvalue at 2, vectors at 1:",res['2/1'],"| all at 1:",res['1/1'],"| neither:",res['neither'])
for p in worst[:5]: print("neither:",p)
