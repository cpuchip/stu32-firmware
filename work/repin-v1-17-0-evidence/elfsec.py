# hash every section of two ELF32-LE objects and list the ones that differ (name, size, kind)
import hashlib, struct, sys
def secs(p):
    b = open(p, 'rb').read()
    shoff, = struct.unpack_from('<I', b, 0x20); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', b, 0x2e)
    hs = [struct.unpack_from('<IIIIIIIIII', b, shoff + i * shentsize) for i in range(shnum)]
    st = hs[shstrndx]
    name = lambda o: b[st[4] + o: b.index(b'\0', st[4] + o)].decode()
    out = {}
    for h in hs:
        n = name(h[0]); data = b'' if h[1] == 8 else b[h[4]:h[4] + h[5]]
        out.setdefault(n, []).append((h[5], h[2] & 2, hashlib.sha256(data).hexdigest()[:10]))
    return out
a, c = secs(sys.argv[1]), secs(sys.argv[2])
diff = [n for n in sorted(set(a) | set(c)) if a.get(n) != c.get(n)]
print(f"{len(a)} / {len(c)} section names; {len(diff)} differ")
for n in diff: print(n, a.get(n), '->', c.get(n))
