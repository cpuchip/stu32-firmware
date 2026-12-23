# one-line mutants of cas_int_fails and its call: each must turn 115 red. Run in a copy of the unit's tree.
import subprocess,sys,os
p='core/calc.c'; s=open(p).read()
M=[('answer-unread','    int v[27];\n    if (row[0] < \'A\' || row[0] > \'Z\' || strcmp(row + 1, " INTEGER") != 0) return false;\n','    int v[27];\n    if (row[0] < \'A\' || row[0] > \'Z\' || strcmp(row + 1, " INTEGER") != 0) return false;\n    if (row[0]) return c->var[row[0] - \'A\'].kind != AB_REAL || !abn_is_integer(&c->var[row[0] - \'A\'].re);\n'),
   ('any-letter','if (v[i] == row[0] - \'A\') return','if (true) return'),   # no line reaches it: see the record
   ('only-K','if (row[0] < \'A\' || row[0] > \'Z\' ||','if (row[0] != \'K\' ||'),
   ('kind-unread','c->var[v[i]].kind != AB_REAL || ',''),
   ('whole-unread',' || !abn_is_integer(&c->var[v[i]].re)',''),
   ('complex-passes','c->var[v[i]].kind != AB_REAL ||','(c->var[v[i]].kind == AB_VECTOR || c->var[v[i]].kind == AB_EXPR) ||'),
   ('negative-fails','!abn_is_integer(&c->var[v[i]].re);','!abn_is_integer(&c->var[v[i]].re) || abn_is_negative(&c->var[v[i]].re);'),
   ('letter-K-store','c->var[v[i]].kind != AB_REAL || !abn_is_integer(&c->var[v[i]].re)','c->var[10].kind != AB_REAL || !abn_is_integer(&c->var[10].re)'),
   ('substring','    int v[27];\n    if (row[0] <','    int v[27];\n    if (row[0] >= \'A\' && row[0] <= \'Z\' && strcmp(row + 1, " INTEGER") == 0 && strchr(ans, row[0])) return c->var[row[0] - \'A\'].kind != AB_REAL || !abn_is_integer(&c->var[row[0] - \'A\'].re);\n    if (row[0] <'),
   ('call-dropped','cas_int_fails(c, cond, eq + 1)','(false && cas_int_fails(c, cond, eq + 1))')]
try:
    for n,a,b in M:
        assert s.count(a)==1,(n,s.count(a))
        open(p,'w').write(s.replace(a,b))
        if len(sys.argv)>1: continue
        if os.path.exists('build/vectors'): os.remove('build/vectors')     # never a stale one
        r=subprocess.run('CASIM_REPO=$CASIM_REPO make -s build/vectors',shell=True,capture_output=True,text=True)
        if r.returncode or not os.path.exists('build/vectors'): print(n,'DID NOT BUILD:',r.stderr[-300:],flush=True); continue
        o=subprocess.run(['./build/vectors','tests/115-soroban.txt'],capture_output=True,text=True).stdout
        print(n,'build rc',r.returncode,'|',o.strip().splitlines()[-1],'| red:',sorted({l.split()[1] if l.startswith('FAIL') else l.split()[0] for l in o.splitlines()[:-1] if l.strip()})[:14],flush=True)
finally: open(p,'w').write(s)
