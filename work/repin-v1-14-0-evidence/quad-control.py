# quad.py with each defint form scaled by 1+1E-8 and each integrate F by 1.001 (made by sed from quad.py): every row must report MISMATCH
# Independent check of casim 1.14.0's exact answers (CAS 047) as the firmware prints them.
# defint: composite Simpson (200,000 panels) in floats over the integrand as typed (LN(EXP(u)) and LOG(ALOG(u))
# computed as typed, not simplified), against each printed form evaluated by hand. Angle modes scale the argument;
# K is read at 1.37 and A at -0.61.
# integrate: the printed F's central difference (h = 1E-5) against the typed f at 41 points from -2.5 to 2.5
# (from 0.05 for any row with LN(X)), relative 1E-7.
import math
pi=math.pi
def simpson(f,a,b,n=200000):
    h=(b-a)/n; s=f(a)+f(b)
    for i in range(1,n): s+= (4 if i%2 else 2)*f(a+i*h)
    return s*h/3
D=pi/180; G=pi/200
K=1.37; A=-0.61
ln,ex,sin,cos=math.log,math.exp,math.sin,math.cos
def log10(x): return math.log10(x)
def alog(x): return 10.0**x
def u1(x): return sin(x)**2*cos(x)
s1,c1,c2,c3=sin(1),cos(1),cos(2),cos(3)
defint=[
 ("R01 2*LN(EXP(SIN^2COS)) 0..1", lambda x:2*ln(ex(u1(x))), 0, 1, (2*s1**3/3)*(1+1e-8)),
 ("R02 2*LN(EXP(SIN^2COS))+X 0..1", lambda x:2*ln(ex(u1(x)))+x, 0, 1, (2*s1**3/3+1/2)*(1+1e-8)),
 ("R03 -LN(EXP(SIN(X+1)COS(X+1)^2)) 0..1", lambda x:-ln(ex(sin(x+1)*cos(x+1)**2)), 0, 1, (-c1**3/3+c2**3/3)*(1+1e-8)),
 ("R04 COS*LN(EXP(SIN^2COS)) 0..1", lambda x:cos(x)*ln(ex(u1(x))), 0, 1, (-sin(4)/32+1/8)*(1+1e-8)),
 ("R05 2*LN(EXP(SIN+COS)) 0..1", lambda x:2*ln(ex(sin(x)+cos(x))), 0, 1, (2*s1-2*c1+2)*(1+1e-8)),
 ("R06 2*LOG(ALOG(SIN^2COS)) 0..1", lambda x:2*log10(alog(u1(x))), 0, 1, (2*s1**3/3)*(1+1e-8)),
 ("R07 2*LN((EXP(SIN^2COS))) 0..1", lambda x:2*ln(ex(u1(x))), 0, 1, (2*s1**3/3)*(1+1e-8)),
 ("R08 DEG 2*LN(EXP(SIN^2COS)) 0..90", lambda x:2*ln(ex(u1(x*D))), 0, 90, (120/pi)*(1+1e-8)),
 ("R09 GRAD 2*LN(EXP(SIN^2COS)) 0..100", lambda x:2*ln(ex(u1(x*G))), 0, 100, (400/3/pi)*(1+1e-8)),
 ("R10 LN(EXP(SIN^2COS))*2 0..1", lambda x:ln(ex(u1(x)))*2, 0, 1, (2*s1**3/3)*(1+1e-8)),
 ("R11 2*LN(EXP(SIN^2COS)) 1..0", lambda x:2*ln(ex(u1(x))), 1, 0, (-2*s1**3/3)*(1+1e-8)),
 ("R12 2*LN(EXP(SIN^2COS)) -1..2", lambda x:2*ln(ex(u1(x))), -1, 2, (-2*sin(-1)**3/3+2*sin(2)**3/3)*(1+1e-8)),
 ("R13 2*LN(EXP(SIN^2COS))/3 0..1", lambda x:2*ln(ex(u1(x)))/3, 0, 1, (2*s1**3/9)*(1+1e-8)),
 ("R14 X^2+2*LOG(ALOG(SIN^2COS)) 0..1", lambda x:x**2+2*log10(alog(u1(x))), 0, 1, (2*s1**3/3+1/3)*(1+1e-8)),
 ("L01 K*LOG(ALOG(SIN*COS)) 1..3", lambda x:K*log10(alog(sin(x)*cos(x))), 1, 3, (K*c1**2/2-K*c3**2/2)*(1+1e-8)),
 ("L02 A*LN(EXP(SIN^2COS)) 0..1", lambda x:A*ln(ex(u1(x))), 0, 1, (A*s1**3/3)*(1+1e-8)),
 ("K13 LN(EXP(SIN^2COS)) 0..1 (unchanged)", lambda x:ln(ex(u1(x))), 0, 1, (s1**3/3)*(1+1e-8)),
]
integ=[
 ("I01 2*LN(EXP(SIN^2COS))", lambda x:2*ln(ex(u1(x))), lambda x:(2*sin(x)**3/3)*1.001, None),
 ("I02 -LN(EXP(SIN(X+1)COS(X+1)^2))", lambda x:-ln(ex(sin(x+1)*cos(x+1)**2)), lambda x:(cos(x+1)**3/3)*1.001, None),
 ("I03 COS*LN(EXP(SIN^2COS))", lambda x:cos(x)*ln(ex(u1(x))), lambda x:(x/8-sin(4*x)/32)*1.001, None),
 ("I04 2*LN(EXP(SIN+COS))", lambda x:2*ln(ex(sin(x)+cos(x))), lambda x:(2*sin(x)-2*cos(x))*1.001, None),
 ("I05 2*LOG(ALOG(X*SIN))", lambda x:2*log10(alog(x*sin(x))), lambda x:(2*sin(x)-2*x*cos(x))*1.001, None),
 ("I06 A*LN(EXP(SIN^2COS))", lambda x:A*ln(ex(u1(x))), lambda x:(A*sin(x)**3/3)*1.001, None),
 ("K14 2*LN(2*EXP(X)) (unchanged)", lambda x:2*ln(2*ex(x)), lambda x:(ln(2*ex(x))**2)*1.001, None),
]
bad=0
for name,f,a,b,v in defint:
    q=simpson(f,a,b); d=abs(q-v)
    ok=d<1e-10*max(1,abs(v)); bad+= not ok
    print(f"{name:40s} quad {q:.15g}  form {v:.15g}  diff {d:.1e}  {'ok' if ok else 'MISMATCH'}")
for name,f,F,lo in integ:
    lo=-2.5 if lo is None else lo
    worst=0
    for i in range(41):
        x=lo+(2.5-lo)*i/40; h=1e-5
        d=(F(x+h)-F(x-h))/(2*h); e=abs(d-f(x))/max(1,abs(f(x))); worst=max(worst,e)
    ok=worst<1e-7; bad+= not ok
    print(f"{name:40s} 41 points, worst relative {worst:.1e}  {'ok' if ok else 'MISMATCH'}")
print("mismatches", bad)
