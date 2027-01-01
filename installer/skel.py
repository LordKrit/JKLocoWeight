# The pack with the skeletons that are not the shared one (super battle droid, Grievous with four arms) and the weight mode's steps behind their frames.
#   skel.py <folder with the packs> <out.pk3>
import os, sys, zipfile, zlib, glob, binascii, array
import clipsw
SBD, GRI, MORE = 'models/players/_humanoid_sbd/_humanoid.gla', 'models/players/_humanoid_grievous_fa/_humanoid.gla', 'ext_data/md_loco_more.bin'
SBD_CRC, GRI_FRAMES, GRI_SET = 0x8f1dfdfe, 107067, (32769, 1814)
def find(md, name):
    """the pack that has the say about this file: the last one"""
    r = None
    for p in sorted(glob.glob(os.path.join(glob.escape(md), '*.pk3')), key=lambda p: os.path.basename(p).lower()):
        if os.path.basename(p).lower().startswith('zzz_zz_weight_skeletons'): continue
        try:
            with zipfile.ZipFile(p) as z:
                for i in z.infolist():
                    if i.filename.replace('\\', '/').lower() == name: r = (p, i.filename, i.CRC)
        except Exception: pass
    return r
def pack(md, dst, say=print, more=None):
    I = lambda f: os.path.join(clipsw.HERE, 'install', f); done = []; tmp = dst + '.part'
    try:
        with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as Z:
            s = find(md, SBD)
            if s and s[2] == SBD_CRC and os.path.isfile(I('sbd.bin')): Z.writestr(SBD, zlib.decompress(open(I('sbd.bin'), 'rb').read())); done.append('super battle droid')
            g = find(md, GRI)
            if g:
                with zipfile.ZipFile(g[0]) as z: d = z.read(g[1])
                if clipsw.head(d)[0] == GRI_FRAMES:
                    D = clipsw.data(False); nb = len(D[0]); a, n = GRI_SET; ix = D[3][a * nb:(a + n) * nb]; use = sorted(set(ix)); at = {x: i for i, x in enumerate(use)}
                    x, k = clipsw.extend(d, (D[0], n, b''.join(D[2][14 * i:14 * i + 14] for i in use), array.array('I', [at[i] for i in ix])), GRI_FRAMES); Z.writestr(GRI, x); done.append('Grievous with four arms'); say('      Grievous with four arms: %d -> %d frames' % (GRI_FRAMES, k))
            Z.writestr(MORE, open(I(more or 'md_loco_more.bin'), 'rb').read())
        if not done: return done
        with zipfile.ZipFile(tmp) as Z:
            if Z.testzip(): raise clipsw.Bad('the new pack is damaged')
        os.replace(tmp, dst); return done
    finally:
        if os.path.exists(tmp): os.remove(tmp)
if __name__ == '__main__': print(pack(sys.argv[1], sys.argv[2]))
