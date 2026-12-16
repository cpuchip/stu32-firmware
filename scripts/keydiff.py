#!/usr/bin/env python3
"""Unit 112 (T393, abacus #24776): the same random keys on two builds, diffed.

    python3 scripts/keydiff.py OLD [NEW] [--runs N] [--keys K] [--seed S] [--work DIR]

OLD and NEW are commits (NEW omitted: the working tree). Each is checked out as a worktree under DIR (its build/casim
copied in), tests/keytrace.c from the working tree is built against its core, and both traces run. The output: how
many runs differ, and the first differing line of each, grouped by the key that first differed (op:arg), with a count
and one example. A change meant to move behaviour shows up there; anything else that moved is a regression to read.
"""
import argparse, collections, os, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def build(tree, out):
    subprocess.run(['make', '-s', 'build/load_fuzz'], cwd=tree, capture_output=True)    # (its objects: the engine, casim)
    cmd = subprocess.run(['make', '-n', '-B', 'build/load_fuzz'], cwd=tree, capture_output=True, text=True).stdout
    line = next(l for l in cmd.splitlines() if '-o build/load_fuzz ' in l)
    line = line.replace('-o build/load_fuzz', '-o ' + out).replace('tests/load_fuzz.c', os.path.join(ROOT, 'tests/keytrace.c'))
    r = subprocess.run(line, cwd=tree, shell=True, capture_output=True, text=True)
    if r.returncode:
        sys.exit('keydiff: build failed in %s\n%s' % (tree, r.stderr[-2000:]))


def tree_for(rev, work):
    if rev is None:
        return ROOT
    d = os.path.join(work, 'kd-' + rev)
    if not os.path.isdir(d):
        subprocess.run(['git', 'worktree', 'add', '-q', '--detach', d, rev], cwd=ROOT, check=True)
        os.makedirs(os.path.join(d, 'build'), exist_ok=True)
        for sub in ('casim', 'games'):
            src = os.path.join(ROOT, 'build', sub)
            if os.path.isdir(src) and not os.path.isdir(os.path.join(d, 'build', sub)):
                shutil.copytree(src, os.path.join(d, 'build', sub))
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('old')
    ap.add_argument('new', nargs='?')
    ap.add_argument('--runs', type=int, default=36000)
    ap.add_argument('--keys', type=int, default=40)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--work', default=os.environ.get('TMPDIR', '/tmp'))
    a = ap.parse_args()
    traces = []
    for rev in (a.old, a.new):
        t = tree_for(rev, a.work)
        exe = os.path.join(a.work, 'keytrace-' + (rev or 'worktree'))
        build(t, exe)
        out = subprocess.run([exe, str(a.runs), str(a.keys), str(a.seed)], capture_output=True, text=True).stdout
        traces.append(out.splitlines())
    first = {}
    for lo, ln in zip(*traces):
        r = lo.split(' ', 1)[0]
        if lo != ln and r not in first:
            first[r] = (lo, ln)
    groups = collections.defaultdict(list)
    for r, (lo, ln) in first.items():
        groups[lo.split()[3]].append((lo, ln))
    print('keydiff %s..%s: %d runs of %d keys (seed %d), %d differ' %
          (a.old, a.new or 'worktree', a.runs, a.keys, a.seed, len(first)))
    for k, v in sorted(groups.items(), key=lambda kv: -len(kv[1])):
        print('  first at key %s: %d runs; e.g.\n    old %s\n    new %s' % (k, len(v), v[0][0], v[0][1]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
