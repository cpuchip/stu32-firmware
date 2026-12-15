# usage: python3 stress.py CASIM_CLI UNUSED OUT.json  (casim's CLI at 929f272; 2,520 matrix calls, seed 371)
import random,subprocess,sys,collections
random.seed(371)
CAS=sys.argv[1]
def mat(n,m,r): return '['+','.join('['+','.join(str(random.randint(-r,r)) for _ in range(m))+']' for _ in range(n))+']'
calls=[]
for n in (2,3,4):
    for r in (9,99):
        for _ in range(60):
            A,B=mat(n,n,r),mat(n,n,r); b=mat(n,1,r)
            calls += [f"INVERSE({A})", f"{A}×{B}", f"RREF({A})", f"LINSOLVE({A},{b})", f"{A}÷7", f"EIGENVALUES({A})", f"DET({A})"]
out=collections.Counter(); res=[]
for t in calls:
    p=subprocess.run([CAS,'matrix',t,'RAD'],capture_output=True,text=True)
    a=p.stdout.strip(); res.append((t,a))
import json; json.dump(res,open(sys.argv[3],'w'))
print(len(res))
