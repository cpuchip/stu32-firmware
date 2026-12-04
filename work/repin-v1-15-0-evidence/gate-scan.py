# CAS 049 at the calculator's arena: (X^n+X^(n-1)+...+X+1)÷K from π÷2 to -π÷2 through casim's CLI at 16,384 B with
# the calculator's 192 B line (--cap 192), on both pins, for n from 18 while the typed text fits 191 bytes; then each
# such line's status across arenas from 1,024 B (the window where 1.14.0's gate turned NO_ROOM into BAD_ARG).
#   python3 gate-scan.py OLD_CLI NEW_CLI
# Each CLI is casim's cli/casim_cli.c and src/ at its pin (git archive), built with the firmware's flags (-DAB_CASIM,
# core/ for abn.h) against the firmware's build/abn_intel.o and build/intel/libbid.a.
import subprocess, sys
OLD, NEW = sys.argv[1], sys.argv[2]
def run(cli, arena, e, lo="π÷2", hi="-π÷2"):
    r = subprocess.run([cli, "--cap", "192", "--arena", str(arena), "defint", e, "X", lo, hi, "RAD"], capture_output=True, text=True, timeout=120)
    return r.stdout.strip().split("\n")[0]
def mono(n): return "+".join(f"X^{k}" if k > 1 else ("X" if k == 1 else "1") for k in range(n, -1, -1))
def tag(s): return s if s in ("BAD_ARG", "NO_ROOM", "TOO_LONG", "UNDECIDED", "NOT_INTEGRABLE", "DECIMAL_FORM") else "answer"
print("n  bytes  1.14.0 at 16,384  1.15.0 at 16,384")
for n in range(18, 40):
    e = f"({mono(n)})÷K"
    if len(e.encode()) > 191: break
    print(f"{n:2d} {len(e.encode()):5d}  {tag(run(OLD, 16384, e)):17s} {tag(run(NEW, 16384, e))}")
print("\nthe window: 1.14.0/1.15.0 by arena, from 1,024 B in 1,024 B steps, up to the first answer (or 32,768 B)")
for n in (2, 10, 20, 27, 30, 31):
    e = f"({mono(n)})÷K"
    row, a = [], 1024
    while a <= 32768:
        o, w = tag(run(OLD, a, e)), tag(run(NEW, a, e))
        row.append(f"{a}:{o}/{w}")
        if o == "answer" or o == "TOO_LONG" and a >= 4096: break
        a += 1024
    print(f"n={n}: " + " ".join(row[-5:]))
print("\nthe same lines with no letter (no condition held), at 16,384 B on 1.15.0:")
for n in (27, 30):
    print(f"n={n}: {tag(run(NEW, 16384, mono(n)))}")
