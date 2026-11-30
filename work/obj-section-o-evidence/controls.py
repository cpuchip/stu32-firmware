import sys, struct, subprocess
sys.path.insert(0, 'scripts'); import obj_section as o
lib = sys.argv[1]; fake = sys.argv[2]
# 1. the reader against ar t: every member name, and each unique one read back with its ELF magic
names = subprocess.run(['ar', 't', lib], capture_output=True, text=True, check=True).stdout.split()
uniq = [n for n in names if names.count(n) == 1]
ok = sum(1 for n in uniq if (o.ar_member(lib, n) or b'')[:4] == b'\x7fELF')
print(f'ar t: {len(names)} members, {len(uniq)} unique; read back as ELF: {ok}; duplicates (None by design): {len(names) - len(uniq)}')
print('long names (>15 chars):', sum(1 for n in names if len(n) > 15))
# 2. the planted fault: one byte of .literal.__bid128_add's bytes flipped in the fake tree's copy of the archive
d = bytearray(open(fake + '/build/intel-esp32s3/libbid.a', 'rb').read())
body = o.ar_member(lib, 'bid128_add.o'); at = bytes(d).index(body)
shoff, = struct.unpack_from('<I', body, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', body, 0x2E)
sh = [struct.unpack_from('<IIIIIIIIII', body, shoff + i * shentsize) for i in range(shnum)]
st = sh[shstrndx]; strtab = body[st[4]:st[4] + st[5]]
s = next(x for x in sh if strtab[x[0]:strtab.index(b'\0', x[0])] == b'.literal.__bid128_add')
print('.literal.__bid128_add in the object:', s[5], 'B')
d[at + s[4]] ^= 0xFF
open(fake + '/build/intel-esp32s3/libbid.a', 'wb').write(d)
A = 'build/res/1807d79/device/standin/build-res'; B = fake + '/device/standin/build-res'
obj = '/project/build/intel-esp32s3/libbid.a(bid128_add.o)'
print('planted:', o.verdict(A, B, '.literal.__bid128_add', obj))
print('untouched section, same member:', o.verdict(A, B, '.text.__bid128_add', obj))
print('a toolchain path:', o.verdict(A, A, '.text', '/opt/esp/tools/xtensa-esp-elf/lib/crt1.o'))
