# The pack that brings the weight mode into the Film Duels: their three skeletons with captured steps in the pauses and the clips of the weight mode and of the
# lightning catch behind their frames.      film4.py <MD_FilmDuels> <out.pk3>
# The film packs themselves are only read. Only standard Python.
import os, sys, glob, struct, zlib, zipfile, array
import clipsw
FRAMES, NAMES = 580528, ('_humanoid', 'pal_f9', 'plag_face9'); DIR = 'models/players/_humanoid/'
def find(md, out):
    """{file: (pack, name in it)}: the last pack has the say"""
    r = {}
    for p in sorted(glob.glob(os.path.join(glob.escape(md), '*.pk3')), key=lambda p: os.path.basename(p).lower()):
        if os.path.basename(p).lower() in (os.path.basename(out).lower(), 'zzz_zz_zz_zz_zz_film_duels_weight.pk3'): continue     # (ours, of an earlier start)
        with zipfile.ZipFile(p) as z:
            for i in z.infolist():
                n = i.filename.replace('\\', '/').lower()
                if n.startswith(DIR) and (n.endswith('.gla') or n.endswith('animation.cfg')): r[n[len(DIR):]] = (p, i.filename)
    return r
def steps():
    d = zlib.decompress(open(os.path.join(clipsw.HERE, 'install', 'film_steps.bin'), 'rb').read()); n = struct.unpack_from('<i', d, 4)[0]; o = 8; r = []
    for _ in range(n):
        a, k = struct.unpack_from('<2i', d, o); o += 8; v = array.array('H'); v.frombytes(d[o:o + 2 * k * 53 * 14]); o += 2 * k * 53 * 14; r.append((a, k, v[:k * 53 * 7], v[k * 53 * 7:]))
    return r
FACE = ('ceyebrow', 'jaw', 'lblip2', 'leye', 'rblip2', 'ltlip2', 'rtlip2', 'reye', 'face')
def patch(d, S, bones):
    """captured steps into the frames they were made from. (new file, stretches replaced, stretches that are others here)"""
    n, of, nb, op, oe, have = clipsw.head(d); col = [have.index(b) for b in bones]; ids = {}; new = []; k0 = (oe - op) // 14; h = bytearray(d); done = other = 0; use = [b for b in range(53) if bones[b] not in FACE]
    pool = memoryview(d)[op:oe]
    def fits(a, k, old):
        for i in (0, k // 2, k - 1):
            for b in use:
                o = of + ((a + i) * nb + col[b]) * 3; q = int.from_bytes(d[o:o + 3], 'little'); v = struct.unpack_from('<7H', pool, q * 14); w = old[(i * 53 + b) * 7:(i * 53 + b) * 7 + 7]
                s = 1 if v[0] >= 32766 else -1                                     # a turn and its opposite number are the same turn
                if any(abs((v[j] - 32766) * s + 32766 - w[j]) > 24 for j in range(4)) or any(abs(v[j] - w[j]) > 24 for j in range(4, 7)): return False
        return True
    first, size = 342606, 16435
    for a, k, old, now in S:
        same = fits(a, k, old)
        if not same:                                                               # a form that is only a copy of another one in this skeleton
            for a2, k2, o2, n2 in S:
                if k2 == k and (a2 - first) % size == (a - first) % size and a2 != a and fits(a, k, o2): same, old, now = True, o2, n2; break
        if not same: other += 1; continue
        for i in range(k):
            for b in use:
                p = i * 53 + b; w = now[p * 7:p * 7 + 7]
                if w == old[p * 7:p * 7 + 7]: continue
                w = w.tobytes(); x = ids.get(w)
                if x is None: x = ids[w] = k0 + len(new); new.append(w)
                o = of + ((a + i) * nb + col[b]) * 3; h[o:o + 3] = x.to_bytes(3, 'little')
        done += 1
    h += b''.join(new); struct.pack_into('<i', h, 96, oe + 14 * len(new)); return bytes(h), done, other
def pad(d, to):
    n, of, nb, op, oe, _ = clipsw.head(d); h = bytearray(d[:of]); h += d[of:of + n * nb * 3]; h += d[of + (n - 1) * nb * 3:of + n * nb * 3] * (to - n); h += bytes(-len(h) % 4)
    struct.pack_into('<i', h, 76, to); struct.pack_into('<i', h, 88, len(h)); struct.pack_into('<i', h, 96, len(h) + oe - op); return bytes(h) + d[op:oe]
def pack(md, dst, say=print):
    F = find(md, dst); tmp = dst + '.part'; D = clipsw.data(); S = steps(); bones = D[0]; base = FRAMES
    for n in NAMES:
        if n + '.gla' not in F: raise clipsw.Bad(n + '.gla is not in the film packs')
    if 'animation.cfg' not in F: raise clipsw.Bad('animation.cfg is not in the film packs')
    try:
        with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as Z:
            for n in NAMES:
                p, name = F[n + '.gla']
                with zipfile.ZipFile(p) as z: d = z.read(name)
                have = clipsw.head(d)[0]
                if have > FRAMES: raise clipsw.Bad('%s has %d frames, not %d' % (n, have, FRAMES))
                if have < FRAMES: d = pad(d, FRAMES)                               # an older one: our frames have to lie at the same place in all three
                d, a, b = patch(d, S, bones); d, k = clipsw.extend(d, D, base); Z.writestr(DIR + n + '.gla', d); say('      %s: captured steps in %d pauses%s, %d -> %d frames' % (n, a, ' (%d are others here and stay)' % b if b else '', FRAMES, k)); del d
            p, name = F['animation.cfg']
            with zipfile.ZipFile(p) as z: Z.writestr(DIR + 'animation.cfg', clipsw.cfg(z.read(name), base + D[5]))
            Z.writestr('ext_data/md_catch.txt', '%d %d\n' % (base + D[5], D[1] - D[5])); Z.writestr('ext_data/md_loco_more.bin', zlib.decompress(open(os.path.join(clipsw.HERE, 'install', 'film_more.bin'), 'rb').read()))
        with zipfile.ZipFile(tmp) as Z:
            if Z.testzip(): raise clipsw.Bad('the new pack is damaged')
        os.replace(tmp, dst)
    finally:
        if os.path.exists(tmp): os.remove(tmp)
if __name__ == '__main__': pack(sys.argv[1], sys.argv[2])
