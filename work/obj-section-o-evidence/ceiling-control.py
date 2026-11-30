import sys, os, importlib.util
def load(p, n):
    s = importlib.util.spec_from_file_location(n, p); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
R = sys.argv[3]
obj = '/project/build/intel-esp32s3/libbid.a(bid128_add.o)'
A = os.path.join(R, 'build/res/0eb2f7d/device/standin/build-res'); B = os.path.join(R, 'build/res/1807d79/device/standin/build-res')
print('the copy: the repo root (.git, build/intel-esp32s3/libbid.a present); worktrees build/res/0eb2f7d (.git file, libbid.a present) and build/res/1807d79 (.git file, libbid.a deleted)')
for label, p in (('b2840c5', sys.argv[1]), ('fixed', sys.argv[2])):
    o = load(p, 'o' + label.replace('5', ''))
    print(f'{label}: 1807d79 alone vs itself:', o.verdict(B, B, '.literal.__bid128_add', obj))
    print(f'{label}: 0eb2f7d vs 1807d79:', o.verdict(A, B, '.literal.__bid128_add', obj))
    print(f'{label}: 0eb2f7d vs itself (archive present):', o.verdict(A, A, '.literal.__bid128_add', obj))
