# The expected answers of repin-v1-32-0-soroban.txt, checked without casim: the typed line is evaluated in doubles, each typed
# divisor tested by itself (within 1E-9 of 0: no value; within 1E-6 when an X is accepted, as beside such a point the line
# can come near 0 without having a value there). (1) every printed X solves its line; (2) a search finds no X that isn't printed: on the reals
# (-60 to 60: sign changes and touching minima) without CPLX, in the complex plane (|Re|,|Im| <= 12) with it, where the line has no
# family. The search knows nothing of conjugates. A line that is CAN'T DECIDE or PARTIAL: what the search finds is printed.
import ast,json,re,sys,math,cmath
def py(e):
    e=e.replace('×','*').replace('÷','/').replace('^','**').replace('0i1','1j')
    return re.sub(r'(?<![\w.])(\d+)(?![\w.]|j)',r'\1.0',e)
class NoVal(Exception): pass
def env(real):
    def r(z):
        z=complex(z)
        return z
    def SQRT(z):
        z=r(z)
        if real and z.real<0: raise NoVal
        return cmath.sqrt(z)
    def LN(z):
        z=r(z)
        if z==0 or (real and z.real<=0): raise NoVal
        return cmath.log(z)
    return dict(SQRT=SQRT,LN=LN,LOG=lambda z:LN(z)/math.log(10),EXP=lambda z:cmath.exp(z),ABS=lambda z:complex(abs(z)),__builtins__={})
class Div(ast.NodeTransformer):
    def visit_BinOp(self,n):
        self.generic_visit(n); k={ast.Div:'DIV',ast.Pow:'POW'}.get(type(n.op))
        return ast.copy_location(ast.Call(ast.Name(k,ast.Load()),[n.left,n.right],[]),n) if k else n
EPS=[1e-9]
def DIV(a,b):
    if abs(b)<EPS[0]: raise NoVal
    return a/b
def POW(a,b):
    if complex(b).real<0 and abs(a)<EPS[0]: raise NoVal
    return a**b
def comp(e): return compile(ast.fix_missing_locations(Div().visit(ast.parse(py(e),mode='eval'))),'e','eval')
def fn(eq,real):
    l,q=eq.split('='); L,Q=comp(l),comp(q); E=env(real); E.update(DIV=DIV,POW=POW)
    def f(x):
        E['X']=complex(x)
        try: v=eval(L,E)-eval(Q,E)
        except (NoVal,ZeroDivisionError,OverflowError): return None
        if real and abs(v.imag)>1e-9*max(1,abs(v.real)): return None        # a power of a number below 0
        return v
    return f
def val(t): return complex(eval(py(t),env(False)))
def near(z,Z,e=1e-4): return any(abs(z-w)<e for w in Z)
def solves(f,z):                                       # 0 there, and with a value: the quotient's size near z stays small as well
    EPS[0]=1e-6; v=f(z); EPS[0]=1e-9
    if v is None or abs(v)>1e-7: return False
    for h in (1e-6,-1e-6,1e-6j,-1e-6j):
        w=f(z+h)
        if w is not None and abs(w)>0.05: return False
    return True
def polish(f,z,s):                                     # compass search on |f|
    b=f(z); 
    if b is None: return z,9e9
    b=abs(b); n=0
    while s>1e-13 and abs(z)<30 and n<3000:
        n+=1
        for d in (1,-1,1j,-1j,1+1j,1-1j,-1+1j,-1-1j):
            w=f(z+d*s)
            if w is not None and abs(w)<b: z,b=z+d*s,abs(w); break
        else: s/=2
    return z,b
def rsearch(f):
    N=48000; a=-60; h=120/N; g=[a+(j+.37)*h for j in range(N)]; v=[f(x) for x in g]; Z=[]
    for j in range(1,N-1):
        p,q,s=v[j-1],v[j],v[j+1]
        if q is None: continue
        c=[]
        if s is not None and q.real*s.real<=0:
            lo,hi=g[j],g[j+1]
            for _ in range(80):
                m=(lo+hi)/2; w=f(m)
                if w is None: break
                if w.real*q.real>0: lo=m
                else: hi=m
            c.append((lo+hi)/2)
        if p is None or s is None or (abs(q)<=abs(p) and abs(q)<=abs(s)):      # a minimum, or beside a gap
            lo,hi=g[j-1],g[j+1]
            for _ in range(90):
                m1,m2=lo+(hi-lo)*.4,hi-(hi-lo)*.4; w1,w2=f(m1),f(m2)
                w1=9e9 if w1 is None else abs(w1); w2=9e9 if w2 is None else abs(w2)
                if w1<w2: hi=m2
                elif w2<w1: lo=m1
                else: lo,hi=(m1,hi) if f(m2) is not None else (lo,m2)
            c+=[lo,(lo+hi)/2,hi]
        c+=[round(x*2)/2 for x in c]                                             # an end point such as X=1 itself
        for x in c:
            if solves(f,x) and not near(x,Z): Z.append(x)
    return Z
def csearch(f):
    Z=[]; n=80; step=24/n; G={}
    for a in range(-1,n+2):
        for b in range(-1,n+2):
            z=complex(-12+a*step+.013,-12+b*step+.017); w=f(z); G[a,b]=(z,9e9 if w is None else abs(w))
    for (a,b),(z,m) in G.items():
        if m<9e8 and all(m<=G.get((a+i,b+j),(0,9e9))[1] for i in(-1,0,1) for j in(-1,0,1)):
            for st in (step,step/7):
                y,r=polish(f,z,st)
                for y in (y,complex(round(y.real*2)/2,round(y.imag*2)/2)):
                    if solves(f,y) and not near(y,Z): Z.append(y)
    for a in range(-24,25):                                                    # the half-integers and the real axis, for branch cuts
        for b in range(-24,25):
            y=complex(a/2,b/2)
            if solves(f,y) and not near(y,Z): Z.append(y)
    for x in rsearch(f):
        if not near(x,Z): Z.append(complex(x))
    return Z
if __name__=='__main__':
    bad=0; L=json.load(open('eqs.json'))
    if len(sys.argv)>1:                              # the control: 1.31.0's texts, as predicted, where they are SOLVED or NO SOLUTION
        old=dict(l.rstrip('\n').split(': ',1) for l in open('oldpin-pred.txt'))
        L=[(i,cx,eq,old[i]) for i,cx,eq,new in L if i in old and (old[i].startswith('SOLVED') or old[i]=='NO SOLUTION')]
    for i,cx,eq,new in L:
        f=fn(eq,not cx); P=[val(t[2:]) for t in re.split(r'[;:] ',new) if t.startswith('X=')]
        ok=all(solves(f,z) for z in P); Z=(csearch if cx else rsearch)(f)
        extra=[z for z in Z if not near(z,P)]
        whole=new.startswith('SOLVED') or new=='NO SOLUTION'
        if whole: ok=ok and not extra
        bad+=not ok
        s=lambda z:f'{z.real:.6g}' if abs(z.imag if isinstance(z,complex) else 0)<1e-9 else f'{z:.6g}'
        print(f"{i} {'CPLX' if cx else '    '} {new:44} printed {len(P)} solve it: {all(solves(f,z) for z in P)}; found besides: {', '.join(s(complex(z)) for z in extra) or 'none'}  {'ok' if ok else 'BAD'}",flush=True)
    print('bad:',bad)
