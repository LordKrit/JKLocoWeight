# Puts the frames of the weight mode and of the lightning catch behind the frames of a clips pack: all its full skeletons, ext_data/md_loco.bin, which tells the
# game where they are, and for the catch its names in animation.cfg.        clipsw.py <pack.pk3> <out.pk3>
# What an earlier version put there is taken off first. Every other frame keeps its number. Only standard Python.
import zipfile, struct, array, zlib, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); DAT = 'ext_data/md_loco.bin'; BIG = 294106
CDAT = 'ext_data/md_catch.txt'; CFG = 'models/players/_humanoid/animation.cfg'
#        name in the game              first, frames, loops, a second
CLIPS = (('BOTH_FORCEABSORBSTART',       0, 14, -1, 30),     # palms up, it hits him
         ('BOTH_FORCEABSORBIDLE',       14, 60,  0, 30),     # holds it off
         ('BOTH_FORCEBARRIER',          74, 16, -1, 30),     # pulls it together
         ('BOTH_FORCEBARRIERIDLE',      90, 48,  0, 30),     # one ball before his chest
         ('BOTH_FORCEBARRIERRELEASE',  138, 40, -1, 30),     # throws it back (at frame 6)
         ('BOTH_FORCEREPULSE',         184, 26, -1, 20))     # Yoda's own Force Repulse (opens at frame 5)
class Bad(Exception): pass
def frames(f):
    d = zlib.decompress(open(os.path.join(HERE, 'install', f), 'rb').read()); nb, n, k = struct.unpack_from('<3i', d); o = 12
    names = [d[o + 64 * i:o + 64 * i + 64].split(b'\0')[0].decode('latin1').lower() for i in range(nb)]; o += 64 * nb
    pool = d[o:o + 14 * k]; o += 14 * k; a = array.array('I'); a.frombytes(d[o:])
    if len(a) != n * nb or max(a) >= k: raise Bad(f + ' is damaged')
    return names, n, pool, a
def data(catch=True):
    """bones, frames, poses, which pose a bone has in a frame, the table of the weight mode, frames of the weight mode"""
    names, n, pool, a = frames('frames_weight.bin')
    t = open(os.path.join(HERE, 'install', 'md_loco.bin'), 'rb').read()
    if t[:4] != b'MDL4' or struct.unpack_from('<i', t, 8)[0] != n: raise Bad('md_loco.bin does not belong to frames_weight.bin')
    w = n
    if catch:
        m, k, p, b = frames('frames_catch.bin')
        if m != names or k != max(c[1] + c[2] for c in CLIPS): raise Bad('frames_catch.bin does not fit')
        o = len(pool) // 14; a.extend(array.array('I', [x + o for x in b])); pool += p; n += k
    return names, n, pool, a, t, w
def u24(a):
    b = a.tobytes(); t = bytearray(len(a) * 3)
    for k in range(3): t[k::3] = b[k::4]
    return bytes(t)
def head(d):
    if d[:4] != b'2LGA': raise Bad('no skeleton file')
    n, of, nb, op, os_, oe = struct.unpack_from('<6i', d, 76); names = []
    for i in range(nb):
        o = 100 + struct.unpack_from('<i', d, 100 + 4 * i)[0]; names.append(d[o:o + 64].split(b'\0')[0].decode('latin1').lower())
    if not (of + n * nb * 3 <= op <= oe == len(d)): raise Bad('a skeleton file is laid out in a way this program does not know')
    return n, of, nb, op, oe, names
def extend(d, D, keep):
    """keep: frames of the pack that stay (the weight mode of an earlier version behind them is taken off)"""
    names, cnt, pool, a = D[:4]; n, of, nb, op, oe, have = head(d); snb = len(names)
    miss = [x for x in names if x not in have]
    if miss: raise Bad('bones are missing: ' + ', '.join(miss[:4]))
    body = d[of:of + keep * nb * 3]
    if keep < n:                                                                   # poses of the earlier version go as well
        ix = array.array('I', bytes(4 * keep * nb)); b = bytearray(ix.tobytes())
        for k in range(3): b[k::4] = body[k::3]
        ix = array.array('I'); ix.frombytes(bytes(b)); old = max(ix) + 1; oe = op + 14 * old
    old = (oe - op) // 14; last = [int.from_bytes(body[(keep - 1) * nb * 3 + 3 * b:(keep - 1) * nb * 3 + 3 * b + 3], 'little') for b in range(nb)]
    if old + len(pool) // 14 >= 1 << 24: raise Bad('no room for more poses')
    ix = array.array('I', bytes(4 * cnt * nb))
    for b, name in enumerate(have):
        if name == 'robe_cuff' and name not in names: name = 'rradiusx'
        if name in names: s = names.index(name); ix[b::nb] = array.array('I', [x + old for x in a[s::snb]])
        else: ix[b::nb] = array.array('I', [last[b]]) * cnt
    h = bytearray(d[:of]); h += body; h += u24(ix); h += bytes(-len(h) % 4); no = len(h)
    struct.pack_into('<i', h, 76, keep + cnt); struct.pack_into('<i', h, 88, no); struct.pack_into('<i', h, 96, no + oe - op + len(pool))
    return b''.join((h, d[op:oe], pool)), keep + cnt
def scan(p):
    """(full skeletons {name: frames}, first frame of a weight mode that is in it already or None)"""
    r = {}; was = None
    with zipfile.ZipFile(p) as z:
        for i in z.infolist():
            n = i.filename.replace('\\', '/').lower()
            if n == DAT: was = struct.unpack_from('<i', z.read(i), 4)[0]
            if n.startswith('models/players/_humanoid/') and n.endswith('.gla'):
                with z.open(i) as f: h = f.read(100)
                k = struct.unpack_from('<i', h, 76)[0]
                if h[:4] == b'2LGA' and k >= BIG: r[i.filename] = k
    return r, was
def cfg(d, first):
    """animation.cfg with the names of the catch, pointing at our frames"""
    nl = b'\r\n' if b'\r\n' in d else b'\n'; mine = {c[0].encode() for c in CLIPS}; L = [x for x in d.split(nl) if (x.split() or [b''])[0] not in mine and b'lightning catch' not in x]
    while L and not L[-1].strip(): L.pop()
    L.append(b'// lightning catch'); L += [('%s\t%d\t%d\t%d\t%d' % (n, first + f, k, lp, fps)).encode() for n, f, k, lp, fps in CLIPS]
    return nl.join(L) + nl
def pack(src, dst, D, say=print):
    G, was = scan(src); tmp = dst + '.part'
    if len(G) < 3: raise Bad('not all three skeletons are in the pack: ' + ', '.join(G))
    if len(set(G.values())) != 1: raise Bad('the skeletons do not have the same length')
    keep = was or next(iter(G.values())); catch = D[1] > D[5]
    try:
        with zipfile.ZipFile(src) as A, zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as Z:
            for i in A.infolist():
                n = i.filename
                if i.is_dir() or n.replace('\\', '/').lower() in (DAT, CDAT): continue
                if n in G:
                    d, k = extend(A.read(i), D, keep); x = zipfile.ZipInfo(n, i.date_time); x.compress_type = zipfile.ZIP_DEFLATED; Z.writestr(x, d, compresslevel=6)
                    say('      %s: %d -> %d frames' % (n.split('/')[-1], G[n], k)); del d
                elif catch and n.replace('\\', '/').lower() == CFG: x = zipfile.ZipInfo(n, i.date_time); x.compress_type = zipfile.ZIP_DEFLATED; Z.writestr(x, cfg(A.read(i), keep + D[5]))
                else:
                    x = zipfile.ZipInfo(n, i.date_time); x.compress_type = i.compress_type; x.external_attr = i.external_attr; Z.writestr(x, A.read(i))
            t = bytearray(D[4]); struct.pack_into('<i', t, 4, keep); Z.writestr(DAT, bytes(t))
            if catch: Z.writestr(CDAT, '%d %d\n' % (keep + D[5], D[1] - D[5]))
        with zipfile.ZipFile(tmp) as Z:
            b = Z.testzip()
            if b: raise Bad('the new pack is damaged: ' + b)
        os.replace(tmp, dst)
    finally:
        if os.path.exists(tmp): os.remove(tmp)
    return keep
if __name__ == '__main__': print(pack(sys.argv[1], sys.argv[2], data()))
