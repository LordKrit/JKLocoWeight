# The skeletons that are not the shared one: the weight mode's clips for them, and ext_data/md_loco_more.bin, which tells the game where they are.
#   more.py make <folder with models/players/...> <_humanoid folder with pal_f9.gla> <out folder>      (once, by the author)
import struct, sys, os, array, numpy as np
def quat(R):                                                                       # rotation matrices -> w x y z
    w = np.sqrt(np.maximum(0, 1 + R[..., 0, 0] + R[..., 1, 1] + R[..., 2, 2])) / 2; x = np.sqrt(np.maximum(0, 1 + R[..., 0, 0] - R[..., 1, 1] - R[..., 2, 2])) / 2
    y = np.sqrt(np.maximum(0, 1 - R[..., 0, 0] + R[..., 1, 1] - R[..., 2, 2])) / 2; z = np.sqrt(np.maximum(0, 1 - R[..., 0, 0] - R[..., 1, 1] + R[..., 2, 2])) / 2
    x = np.copysign(x, R[..., 2, 1] - R[..., 1, 2]); y = np.copysign(y, R[..., 0, 2] - R[..., 2, 0]); z = np.copysign(z, R[..., 1, 0] - R[..., 0, 1]); q = np.stack([w, x, y, z], -1)
    return q / np.linalg.norm(q, axis=-1, keepdims=True)
def frameof(x, up):                                                                # a frame with its first axis along x and the second near `up`
    a = x / np.linalg.norm(x, axis=-1, keepdims=True); c = np.cross(a, up); c /= np.linalg.norm(c, axis=-1, keepdims=True); return np.stack([a, np.cross(c, a), c], -1)
def sbd(S, M, first, n, stand):
    """the steps of the shared skeleton on the super battle droid's legs: same feet, his own hips, knees forward"""
    from gl import joints
    J, R = joints(M, first, n); J0, R0 = joints(M, stand, 1); k = lambda g, b: g.n.index(b); P = S.p; leg = lambda g, s: np.linalg.norm(g.p[k(g, s + 'femurYZ')] - g.p[k(g, s + 'tibia')]) + np.linalg.norm(g.p[k(g, s + 'tibia')] - g.p[k(g, s + 'talus')])
    size = leg(S, 'l') / leg(M, 'l'); W = {b: (np.tile(np.eye(3), (n, 1, 1)), np.zeros((n, 3))) for b in ('model_root',)}; fl = -24.0; W['model_root'][1][:, 2] = fl
    sj = lambda b: J[:, k(M, b)]; sr = lambda b: R[:, k(M, b)]
    def put(b, rot, at): W[b] = (rot, at - np.einsum('nij,j->ni', rot, P[k(S, b)]))
    hip = sj('pelvis'); H = np.stack([hip[:, 0] * .8, hip[:, 1], (hip[:, 2] - fl - 4.3) * size + 2.3 + fl], -1)            # ankle heights: 4.3 and 2.3
    Rp = sr('pelvis'); put('pelvis', Rp, H)
    at = lambda b, p: np.einsum('nij,j->ni', W[b][0], P[k(S, p)]) + W[b][1]
    for s, sg in (('l', 1), ('r', -1)):
        put('pelvis_%s_hip' % s, Rp, at('pelvis', 'pelvis_%s_hip' % s)); A = sj(s + 'talus'); hp = at('pelvis', s + 'femurYZ')
        T = np.stack([A[:, 0] * .6 + sg * 3.4, A[:, 1] * size, np.maximum(2.3, (A[:, 2] - fl - 4.3) * size + 2.3) + fl], -1)
        l1 = np.linalg.norm(P[k(S, s + 'tibia')] - P[k(S, s + 'femurYZ')]); l2 = np.linalg.norm(P[k(S, s + 'talus')] - P[k(S, s + 'tibia')]); d = T - hp; L = np.linalg.norm(d, axis=1); over = np.maximum(0, L - (l1 + l2) * .995)
        W.setdefault('low', np.zeros(n)); W['low'] = np.maximum(W['low'], over); W['T' + s] = T
    H[:, 2] -= W['low']; put('pelvis', Rp, H)                                      # a leg too short: the hips come down
    for s, sg in (('l', 1), ('r', -1)):
        put('pelvis_%s_hip' % s, Rp, at('pelvis', 'pelvis_%s_hip' % s)); hp = at('pelvis', s + 'femurYZ'); T = W['T' + s]; d = T - hp; L = np.minimum(np.linalg.norm(d, axis=1), (l1 + l2) * .999)
        # the knee goes where the foot points
        lev = sr(s + 'talus') @ flat(M, HUMAN, s).T; ft = lev @ flat(S, 2840, s)
        fwd = np.einsum('nij,j->ni', lev, np.array([0, -1.0, 0])); u = d / np.linalg.norm(d, axis=1, keepdims=True); pole = fwd * .5 + np.array([0, -1.0, 0]) + np.einsum('nij,j->ni', Rp, np.array([0, -1.0, 0])) * .5
        pole -= u * np.sum(pole * u, 1, keepdims=True); pole /= np.linalg.norm(pole, axis=1, keepdims=True)
        c = np.clip((l1 * l1 + L * L - l2 * l2) / (2 * l1 * L), -1, 1); knee = hp + u * (l1 * c)[:, None] + pole * (l1 * np.sqrt(1 - c * c))[:, None]
        for b, a0, a1, p0, p1 in ((s + 'femurYZ', hp, knee, P[k(S, s + 'femurYZ')], P[k(S, s + 'tibia')]), (s + 'tibia', knee, hp + u * L[:, None], P[k(S, s + 'tibia')], P[k(S, s + 'talus')])):
            put(b, frameof(a1 - a0, pole) @ frameof((p1 - p0)[None], np.array([[0, -1.0, 0]]))[0].T, a0)
        put(s + 'talus', ft, at(s + 'tibia', s + 'talus')); W[s + 'tarsal'] = W[s + 'talus']
    loc = np.zeros((n, S.nb, 7)); q, t = S.loc(2840, 1)
    for b, name in enumerate(S.n):
        if name not in W: loc[:, b, :4] = q[0, b]; loc[:, b, 4:] = t[0, b]; continue     # above the hips and the rest: as he stands, his own animations have it
        r, o = W[name]; p = S.par[b]
        if p >= 0:
            a, e = W[S.n[p]]; o = np.einsum('nji,nj->ni', a, o - e); r = np.einsum('nji,njk->nik', a, r)
        loc[:, b, :4] = quat(r); loc[:, b, 4:] = o
    return loc, size
def flat(g, frame, s):
    """the foot bone of a skeleton when the foot lies flat and looks forward: in the base pose it does not (the shared one is rolled 17 degrees there)"""
    from gl import joints
    q = joints(g, frame, 1)[1][0, g.n.index(s + 'talus')]; f = q @ np.array([1.0, 0, 0]); a = -np.arctan2(f[1], f[0]); c, n = np.cos(a), np.sin(a); return np.array([[c, -n, 0], [n, c, 0], [0, 0, 1]]) @ q
HUMAN = 14552                                                                      # BOTH_STAND1 of the shared skeleton
def gri(S, M, first, n, stand):
    """the same for Grievous with four arms: his skeleton was made with straight legs, the shared one with legs apart. The turns alone, one to one, put his knees and feet inward"""
    from gl import joints
    J, R = joints(M, first, n); k = lambda g, b: g.n.index(b); P = S.p; L_ = lambda g, a, b: np.linalg.norm(g.p[k(g, a)] - g.p[k(g, b)]); W = {'model_root': (np.tile(np.eye(3), (n, 1, 1)), np.zeros((n, 3)))}; fl = -24.0; W['model_root'][1][:, 2] = fl
    sj = lambda b: J[:, k(M, b)]; sr = lambda b: R[:, k(M, b)]; h0, h1 = 4.2, 7.3                                       # how high the ankles are over the floor: 4.2 and his 7.3
    size = (L_(S, 'lfemurYZ', 'ltibia') + L_(S, 'ltibia', 'ltalus')) / (L_(M, 'lfemurYZ', 'ltibia') + L_(M, 'ltibia', 'ltalus'))
    def put(b, rot, at): W[b] = (rot, at - np.einsum('nij,j->ni', rot, P[k(S, b)]))
    hip = sj('pelvis'); H = np.stack([hip[:, 0], hip[:, 1], (hip[:, 2] - fl - h0) * size + h1 + fl], -1); Rp = sr('pelvis'); put('pelvis', Rp, H); at = lambda b, p: np.einsum('nij,j->ni', W[b][0], P[k(S, p)]) + W[b][1]; drop = np.zeros(n); T = {}; F = {}
    for s, sg in (('l', 1), ('r', -1)):
        lev = sr(s + 'talus') @ flat(M, HUMAN, s).T; F[s] = lev @ flat(S, stand, s); ball = lambda y, h: np.einsum('nij,j->ni', lev, np.array([0, y, -h]))      # the foot itself, without the base pose of its skeleton
        b = sj(s + 'talus') + ball(-6.0, h0); b[:, 0] += sg * .6; b[:, 2] = np.maximum(b[:, 2] - fl, 0) * size + fl; T[s] = b - ball(-6.0, h1)                       # the ball of his foot goes where the other one's is
        low = np.minimum(ball(-6.0, h1)[:, 2], ball(2.0, h1)[:, 2]) + T[s][:, 2] - fl; T[s][:, 2] += np.maximum(0, -low); d = T[s] - at('pelvis', s + 'femurYZ'); drop = np.maximum(drop, np.linalg.norm(d, axis=1) - (L_(S, s + 'femurYZ', s + 'tibia') + L_(S, s + 'tibia', s + 'talus')) * .992)
    H[:, 2] -= np.maximum(0, drop); put('pelvis', Rp, H)
    for s in 'lr':
        l1, l2 = L_(S, s + 'femurYZ', s + 'tibia'), L_(S, s + 'tibia', s + 'talus'); hp = at('pelvis', s + 'femurYZ'); d = T[s] - hp; D = np.minimum(np.linalg.norm(d, axis=1), (l1 + l2) * .999); u = d / np.linalg.norm(d, axis=1, keepdims=True)
        ft = F[s]; side = np.einsum('nij,j->ni', sr(s + 'talus'), np.array([1.0, 0, 0])); fwd = np.stack([side[:, 1], -side[:, 0], np.zeros(n)], -1)
        v = sj(s + 'talus') - sj(s + 'femurYZ'); v /= np.linalg.norm(v, axis=1, keepdims=True); q = sj(s + 'tibia') - sj(s + 'femurYZ'); q = q - v * np.sum(q * v, 1, keepdims=True); pole = q * .5 + fwd; pole -= u * np.sum(pole * u, 1, keepdims=True); pole /= np.linalg.norm(pole, axis=1, keepdims=True)
        c = np.clip((l1 * l1 + D * D - l2 * l2) / (2 * l1 * D), -1, 1); knee = hp + u * (l1 * c)[:, None] + pole * (l1 * np.sqrt(1 - c * c))[:, None]
        for b, a0, a1, e in ((s + 'femurYZ', hp, knee, s + 'tibia'), (s + 'tibia', knee, hp + u * D[:, None], s + 'talus')):
            put(b, frameof(a1 - a0, pole) @ frameof((P[k(S, e)] - P[k(S, b)])[None], np.array([[0, -1.0, 0]]))[0].T, a0)
        W[s + 'femurX'] = W[s + 'femurYZ']; put(s + 'talus', ft, at(s + 'tibia', s + 'talus'))
        if s + 'tarsal' in S.n: W[s + 'tarsal'] = W[s + 'talus']
    return local(S, W, n, stand)
def local(S, W, n, stand):
    loc = np.zeros((n, S.nb, 7)); q, t = S.loc(stand, 1)
    for b, name in enumerate(S.n):
        if name not in W: loc[:, b, :4] = q[0, b]; loc[:, b, 4:] = t[0, b]; continue     # above the hips and the rest: as he stands, his own animations have it
        r, o = W[name]; p = S.par[b]
        if p >= 0:
            a, e = W[S.n[p]]; o = np.einsum('nji,nj->ni', a, o - e); r = np.einsum('nji,njk->nik', a, r)
        loc[:, b, :4] = quat(r); loc[:, b, 4:] = o
    return loc
def gaits(g, cfg):
    from gl import joints
    r = {}
    for l in open(cfg, errors='ignore'):
        w = l.split('//')[0].split()
        if len(w) < 5 or not w[0].startswith('BOTH_') or not any(x in w[0] for x in ('RUN', 'WALK', 'SPRINT', 'STRAFE')): continue
        f, k = int(w[1]), int(w[2])
        if 8 <= k <= 70 and 0 <= f and f + k <= g.nf: r[f] = max(r.get(f, 0), k)
    o = struct.pack('<i', len(r))
    for f, k in sorted(r.items()):
        J, _ = joints(g, f, k); v = np.stack([-J[:, :, 1], J[:, :, 0], J[:, :, 2] + 24], -1)[:, [g.n.index('ltalus'), g.n.index('rtalus')]]
        o += struct.pack('<2i', f, k) + np.clip(np.rint(v * 64), -32000, 32000).astype('<i2').tobytes()
    return o, len(r)
def entry(gla, base, name, flags, size, g): return gla.encode().ljust(64, b'\0') + struct.pack('<i', base) + name.encode().ljust(16, b'\0') + struct.pack('<if', flags, size) + g
SAME = struct.pack('<i', -1)                                                       # the steps of the shared animations
LEGS, NOROLL = 1, 2
def table(loco):
    """{set: (first frame, frames)} of md_loco.bin"""
    n, ns, nc = struct.unpack_from('<3i', loco, 8); o = 20; r = {}
    for _ in range(ns):
        s = loco[o:o + 16].split(b'\0')[0].decode(); o += 16; a, b = 1 << 30, 0
        for _ in range(nc):
            _, f, k = struct.unpack_from('<3i', loco, o + 16); o += 16 + 12 + 16 + k * 40; a = min(a, f); b = max(b, f + k)
        r[s] = (a, b - a)
    return r
def pack7(v):
    q = np.clip(np.rint((v[..., :4] * np.where(v[..., :1] < 0, -1, 1) + 2) * 16383), 0, 65535); t = np.clip(np.rint((v[..., 4:] + 512) * 64), 0, 65535); return np.concatenate([q, t], -1).astype('<u2')
