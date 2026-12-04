# The 1.15.0 file with every R, C, D and G expectation replaced by the 1.14.0 form its note names (or the typed text,
# for "as typed"); run on the old pin's build, it must read all green.
import re, sys
def old_form(note):
    k = note.find("(1.14.0: ")
    if k < 0: return None
    j = k + len("(1.14.0: "); d = 1; t = j
    while d:
        d += {"(": 1, ")": -1}.get(note[t], 0); t += 1
    return note[j:t - 1]
out = []
for l in open(sys.argv[1], encoding="utf-8").read().splitlines():
    m = re.match(r"^([RCDG]\d\d) \| (.*) \| (.*?) \| (.*)$", l)
    if not m: out.append(l); continue
    i, note, keys, exp = m.groups()
    typed = re.search(r"EQ:(\S+)", keys).group(1)
    old = old_form(note)
    if old is None or old.endswith(" as typed") or old == "as typed": old = typed if (old is None or "as typed" in old) else old
    if i.startswith("G"): new = "ERR %ERRMSG=BOUND_NOT_REAL"
    elif i == "D01": new = "ERR %ERRMSG=RESULT_TOO_LONG"
    elif i == "C08": new = f"%EQ={old} %NOTE=WHERE"
    elif i == "C04": new = "%CASREP=" + exp.split("=", 1)[1].replace("ABS(B)≥2×SQRT(6)", old)
    elif i == "C05": new = "%CASREP=SOLVED,_2_CPLX:_" + old
    elif i == "C06": new = "%CASREP=" + exp.split("=", 1)[1].replace("2^(2÷3)÷2", "1÷2^(1÷3)")
    else: new = f"%EQ={old}"
    out.append(f"{i} | {note} | {keys} | {new}")
sys.stdout.write("\n".join(out) + "\n")
