# Independent check of casim 1.13.0's exact defint answers (CAS 046) as the firmware prints them: composite Simpson
# (200,000 panels) in floats over the integrand as typed (LN(EXP(u)) and SQRT(K)^2 computed as typed, not simplified),
# against each printed form evaluated by hand. Angle modes scale the argument; K is read at 1.37 and A at -0.61.
import math
pi=math.pi
def simpson(f,a,b,n=200000):
    h=(b-a)/n; s=f(a)+f(b)
    for i in range(1,n): s+= (4 if i%2 else 2)*f(a+i*h)
    return s*h/3
D=pi/180; G=pi/200
K=1.37; A=-0.61
ln,ex,sin,cos,sq=math.log,math.exp,math.sin,math.cos,math.sqrt
def sc(x): return sin(x)**3*cos(x)
c1,c2,cm1,ch=cos(1),cos(2),cos(-1),cos(0.5)
cases=[
 ("R01 SIN^3COS+X 0..1", lambda x:sc(x)+x, 0, 1, -c1**2/2+c1**4/4+3/4),
 ("R02 X+SIN^3COS 0..1", lambda x:x+sc(x), 0, 1, -c1**2/2+c1**4/4+3/4),
 ("R03 X-SIN^3COS 0..1", lambda x:x-sc(x), 0, 1, c1**2/2-c1**4/4+1/4),
 ("R04 -(SIN^3COS+X) 0..1", lambda x:-(sc(x)+x), 0, 1, c1**2/2-c1**4/4-3/4),
 ("R05 SIN^3COS+X -1..2", lambda x:sc(x)+x, -1, 2, cm1**2/2-cm1**4/4-c2**2/2+c2**4/4+3/2),
 ("R06 SIN^3COS+X 2..-1", lambda x:sc(x)+x, 2, -1, -cm1**2/2+cm1**4/4+c2**2/2-c2**4/4-3/2),
 ("R07 DEG SIN^3COS+X 0..90", lambda x:sc(x*D)+x, 0, 90, 45/pi+4050),
 ("R08 GRAD SIN^3COS+X 0..100", lambda x:sc(x*G)+x, 0, 100, 50/pi+5000),
 ("R09 SIN^3COS+X 0..0.5", lambda x:sc(x)+x, 0, 0.5, -ch**2/2+ch**4/4+0.375),
 ("R10 COS^2+X^2 0..1", lambda x:cos(x)**2+x**2, 0, 1, sin(2)/4+5/6),
 ("R11 SIN^8+COS^8+X 0..1", lambda x:sin(x)**8+cos(x)**8+x, 0, 1, 7*sin(4)/64+sin(8)/512+67/64),
 ("R12 SIN^3COS+EXP(X) 0..1", lambda x:sc(x)+ex(x), 0, 1, ex(1)-c1**2/2+c1**4/4-3/4),
 ("R13 SIN^3COS+1/X 1..2", lambda x:sc(x)+1/x, 1, 2, ln(2)+c1**2/2-c1**4/4-c2**2/2+c2**4/4),
 ("R14 LN(EXP(SIN(X)))+X^2 0..1", lambda x:ln(ex(sin(x)))+x**2, 0, 1, -c1+4/3),
 ("R15 SIN^3COS+X-SIN^3COS 0..1", lambda x:sc(x)+x-sc(x), 0, 1, 1/2),
 ("R16 SIN^3COS+X+COS^4 0..1", lambda x:sc(x)+x+cos(x)**4, 0, 1, sin(2)/4+sin(4)/32-c2/8+cos(4)/32+31/32),
 ("L01 SIN^3COS+K*X 0..1", lambda x:sc(x)+K*x, 0, 1, K/2-c1**2/2+c1**4/4+1/4),
 ("L02 A*SIN^3COS+X 0..1", lambda x:A*sc(x)+x, 0, 1, A/4-A*c1**2/2+A*c1**4/4+1/2),
 ("L03 SQRT(K)^2*X+SQRT(K)*SIN^2 0..1", lambda x:sq(K)**2*x+sq(K)*sin(x)**2, 0, 1, K/2+sq(K)/2-sq(K)*sin(2)/4),
 ("K06 SIN^3COS+COS^4 0..1 (unchanged)", lambda x:sc(x)+cos(x)**4, 0, 1, sin(2)/4+sin(4)/32-c2/8+cos(4)/32+15/32),
 ("K07 SIN(X)+X 0..1 (unchanged)", lambda x:sin(x)+x, 0, 1, -c1+3/2),
]
bad=0
for name,f,a,b,v in cases:
    q=simpson(f,a,b); d=abs(q-v)
    ok=d<1e-10*max(1,abs(v))
    bad+= not ok
    print(f"{name:36s} quad {q:.15g}  form {v:.15g}  diff {d:.1e}  {'ok' if ok else 'MISMATCH'}")
print("mismatches", bad)
