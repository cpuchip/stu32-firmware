# independent check of the A, B, C lines: (1) each printed X, K from -3 to 3, in the typed line (principal branch);
# (2) the number of zeros in a box by the argument principle (no casim, no Newton) against the printed X's in the box
import cmath,math,re
from cmath import exp,log,sqrt,pi
LN=log; SQ=sqrt; i=1j; L2=math.log(2); L10=math.log(10); s2=math.sqrt(2); s3=math.sqrt(3)
lg=lambda z:log(z)/L10; al=lambda z:exp(z*L10)
F={
'A01':(lambda x:exp(x)-1,[lambda k:2*k*pi*i]),
'A02':(lambda x:exp(x)-2,[lambda k:L2+2*k*pi*i]),
'A03':(lambda x:exp(x)+2,[lambda k:L2+(pi+2*k*pi)*i]),
'A04':(lambda x:exp(x)+1,[lambda k:(pi+2*k*pi)*i]),
'A05':(lambda x:exp(2*x+1)-3,[lambda k:math.log(3)/2-.5+k*pi*i]),
'A06':(lambda x:exp(x*L2)-8,[lambda k:3+2*k*pi/L2*i]),
'A07':(lambda x:al(x)-100,[lambda k:2+2*k*pi/L10*i]),
'A08':(lambda x:exp(x*L2)+8,[lambda k:3+(2*k*pi/L2+pi/L2)*i]),
'A09':(lambda x:exp(-x*L2)-8,[lambda k:-3+2*k*pi/L2*i]),
'A10':(lambda x:exp(-x)+1,[lambda k:(pi+2*k*pi)*i]),
'A11':(lambda x:exp(pi*x)+1,[lambda k:(2*k+1)*i]),
'A13':(lambda x:exp(2*x)-3*exp(x)+2,[lambda k:2*k*pi*i,lambda k:L2+2*k*pi*i]),
'A14':(lambda x:exp(2*x)-2*exp(x)+5,[lambda k:LN(1-2*i)+2*k*pi*i,lambda k:LN(1+2*i)+2*k*pi*i]),
'A15':(lambda x:exp(-2*x)-2*exp(-x)+5,[lambda k:-LN(1+2*i)+2*k*pi*i,lambda k:-LN(1-2*i)+2*k*pi*i]),
'A16':(lambda x:al(2*x)-2*al(x)+3,[lambda k:LN(1-s2*i)/L10+2*k*pi/L10*i,lambda k:LN(1+s2*i)/L10+2*k*pi/L10*i]),
'A17':(lambda x:exp(x)**2+2*exp(x)+3,[lambda k:LN(-1-s2*i)+2*k*pi*i,lambda k:LN(-1+s2*i)+2*k*pi*i]),
'A18':(lambda x:(exp(x)-2)*(x-1),[lambda k:L2+2*k*pi*i,lambda k:1]),
'A19':(lambda x:(exp(x)-1)*x,[lambda k:2*k*pi*i]),
'A20':(lambda x:(exp(x)-1)*(exp(2*x)+1),[lambda k:2*k*pi*i,lambda k:(pi/2+k*pi)*i]),
'A21':(lambda x:(exp(2*x)-1)*(exp(3*x)-1),[lambda k:2*k*pi/3*i,lambda k:k*pi*i]),
'A22':(lambda x:(exp(x*L2)-1)*(exp(x)-1),[lambda k:2*k*pi*i,lambda k:2*k*pi/L2*i]),
'A24':(lambda x:(exp(x)-2)*(x**4-10*x*x+1),[lambda k:L2+2*k*pi*i]+[(lambda v:lambda k:v)(v) for v in(-s2-s3,s2-s3,-s2+s3,s2+s3)]),
'K09x(1.26.0)':(lambda x:exp(2*x)+exp(x)+1,[lambda k:(-2*pi/3+2*k*pi)*i,lambda k:(2*pi/3+2*k*pi)*i]),
'1.29.0 A01':(lambda x:(exp(x)+1)*(x*x+1),[lambda k:(pi+2*k*pi)*i,lambda k:i,lambda k:-i]),
'1.29.0 A03':(lambda x:(exp(x)-2)*(x*x+1),[lambda k:L2+2*k*pi*i,lambda k:i,lambda k:-i]),
'1.29.0 A04':(lambda x:(exp(x*L2)-4)*(x*x+x+1),[lambda k:2+2*k*pi/L2*i,lambda k:(-1-s3*i)/2,lambda k:(-1+s3*i)/2]),
'1.29.0 A05':(lambda x:(al(x)-10)*(x*x+4),[lambda k:1+2*k*pi/L10*i,lambda k:2*i,lambda k:-2*i]),
'1.29.0 A11':(lambda x:x*x*exp(2*x)+x*x+exp(2*x)+1,[lambda k:(pi/2+k*pi)*i,lambda k:i,lambda k:-i]),
'1.29.0 A12':(lambda x:x*x*exp(2*x)+x*x*exp(x)+x*x+exp(2*x)+exp(x)+1,[lambda k:(-2*pi/3+2*k*pi)*i,lambda k:(2*pi/3+2*k*pi)*i,lambda k:i,lambda k:-i]),
'1.29.0 A13':(lambda x:x*x*exp(x*L2)+exp(x*L2)-4*x*x-4,[lambda k:2+2*k*pi/L2*i,lambda k:i,lambda k:-i]),
'1.29.0 A07 rows':(lambda x:(exp(x)-1)*(x**3-2),[lambda k:2*k*pi*i,lambda k:2**(1/3),lambda k:2**(1/3)*(-1+s3*i)/2,lambda k:2**(1/3)*(-1-s3*i)/2]),
}
def count(f,a,b,c,d,n=40000):   # zeros with multiplicity in the box, by the change of arg f round it
    P=[complex(a,c),complex(b,c),complex(b,d),complex(a,d),complex(a,c)]; t=0; worst=0
    for p,q in zip(P,P[1:]):
        w=f(p)
        for j in range(1,n+1):
            v=f(p+(q-p)*j/n); s=cmath.phase(v/w); worst=max(worst,abs(s)); t+=s; w=v
    return t/(2*pi),worst
bad=0
for id_,(f,fam) in F.items():
    box=(-6.3,5.7,-11.37,11.61)
    X=[];res=0
    for g in fam:
        for k in range(-40,41):
            z=complex(g(k)); 
            if abs(k)<=3: res=max(res,abs(f(z)))
            if box[0]<z.real<box[1] and box[2]<z.imag<box[3]:
                X.append(z)
    D=[]
    for z in X:
        if not any(abs(z-y)<1e-9 for y in D): D.append(z)
    # multiplicity of each distinct X by a small circle's winding
    m=0
    for z in D:
        t=0;w=f(z+1e-3)
        for j in range(1,361):
            v=f(z+1e-3*exp(2j*pi*j/360)); t+=cmath.phase(v/w); w=v
        m+=round(t/(2*pi))
    n,wst=count(f,*box)
    ok=res<1e-6 and abs(n-round(n))<1e-6 and round(n)==m and wst<1
    bad+=not ok
    print(f"{id_:16} residual {res:.1e}  zeros in the box {n:7.3f}  printed {len(D)} X, {m} with multiplicity  {'ok' if ok else 'BAD'}")
# lines with branch points or refusals: single values
def show(n,v,want): 
    global bad; ok=abs(v-want)<1e-9; bad+=not ok; print(f"{n}: {v:.6g} want {want} {'ok' if ok else 'BAD'}")
show('A23 at e',(exp(math.e)-2)*(LN(math.e)-1),0); show('A23 at LN2+2πi',(exp(L2+2*pi*i)-2)*(LN(L2+2*pi*i)-1),0)
show('A26 at 1',(exp(1)+1)*LN(1),0); show('A26 at -πi',(exp(-pi*i)+1)*LN(-pi*i),0)
show('A27 at 0',(exp(0)-2)*SQ(0),0)
show('B03 divisor zeros 2,-1: exp there -1',(exp(2)-1),math.exp(2)-1)
show('B07 divisor at 2i',exp(2*pi*i)-1,0); show('B09 divisor at i',exp(2*pi*i)-1,0); print('B10 divisor at i',exp(2*pi*i*L2)-1)
show('W01 divisor at πi',exp(pi*i)+1,0)
for x in (-2,2): show(f'C01 at {x}',exp(2*LN(x)),4); show(f'C02 at {x}',al(2*lg(x)),4)
for x in (2,-1-s3*i,-1+s3*i): show('C03',exp(3*LN(x)),8)
for x in (-3,3): show('C04',SQ(exp(2*LN(x))),3)
show('C05 at 1/2',SQ(exp(2*LN(-.5))),.5)
show('C06 at 1',SQ(exp(-2*LN(1))),1)
print('C06 at i, -i', SQ(complex(round(exp(-2*LN(i)).real,12),0.0)), 'exact EXP(-+πi)=-1, SQRT = i: i solves, -i not')
for x in (-3-4*i,-3+4*i): show('C07',exp(LN(x)/2)**2-2*exp(LN(x)/2)+5,0)
show('C08 divisor at -1: EXP(2πi)=1, LN(1)',LN(1),0)
show('D01 X=-4π²',exp(SQ(-4*pi**2)),1); show('D02 X=-4',abs(SQ(-4)),2); show('D03 X=-EXP(SQRT(16-π²))',abs(LN(-math.exp(math.sqrt(16-pi**2)))),4)
show('D04 X=-e: LN(e²)',LN(math.e**2),2); show('D05 X²=πi',exp(SQ(pi*i)**2),-1)
z=2*math.sqrt(10)*i; print('E01 at 2√10i',z*z*exp(z/2)+40*SQ(exp(z)),'(not 0: false X)'); show('E02',(z*z+40)*SQ(exp(z)),0); print('E03 divisor',LN(exp(z)+1))
print('BAD:',bad)
