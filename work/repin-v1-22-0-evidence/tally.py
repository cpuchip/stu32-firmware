# the record's totals: every "a/b vectors" and every "a/b expectations" in a make test log, wherever they appear
import re, sys
t = open(sys.argv[1]).read()
v = [tuple(map(int, m)) for m in re.findall(r'(\d+)/(\d+) vectors', t)]
e = [tuple(map(int, m)) for m in re.findall(r'(\d+)/(\d+) expectations', t)]
print(f"{sum(a for a,_ in v):,}/{sum(b for _,b in v):,} vectors, {sum(a for a,_ in e):,}/{sum(b for _,b in e):,} expectations; FAIL lines {len(re.findall(r'(?m)^.*FAIL', t))}")
