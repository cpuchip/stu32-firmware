import re,sys,statistics as st
def load(f):
    d={}
    for l in open(f,encoding='utf-8',errors='replace'):
        m=re.match(r'stepbench: (.{20}) op (-?\d+) steps (-?\d+) (\d+) open (\d+) us page max (\d+) us all (\d+) us stack-free (\d+)',l)
        if m: d.setdefault(m[1].strip(),[]).append((int(m[2]),int(m[3]),int(m[4]),int(m[7]),int(m[8])))
    return d
o,n=load(sys.argv[1]),load(sys.argv[2])
rs=[]
print(f"{'case':22}{'old us':>11}{'new us':>11}{'new/old':>9}  same answer  spread old/new  stack-free min old/new")
for k in o:
    a=[x[3] for x in o[k]]; b=[x[3] for x in n[k]]
    ma,mb=st.median(a),st.median(b); r=mb/ma; rs.append(r)
    same=all(x[:3]==o[k][0][:3] for x in o[k]+n[k])
    sp=lambda v:(max(v)-min(v))/st.median(v)*100
    print(f"{k:22}{ma:>11,.0f}{mb:>11,.0f}{r:>9.3f}  {str(same):11}  {sp(a):.1f}%/{sp(b):.1f}%  {min(x[4] for x in o[k])}/{min(x[4] for x in n[k])}")
print(f"cases {len(rs)} passes {len(o[k])}/{len(n[k])}: median {st.median(rs):.3f} min {min(rs):.3f} max {max(rs):.3f}")
