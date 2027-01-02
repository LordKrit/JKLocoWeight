# Weight mode 4 for Movie Duels Build 18.     weight4.py check | source | install | undo      (started by the .bat files)
# Everything that is replaced goes to GameData\backup-before-weight-4 first. Undo puts it back.
import os, sys, json, shutil, zipfile, subprocess, glob
import clipsw, skel, film4
HERE = os.path.dirname(os.path.abspath(__file__)); J = os.path.join
GD = os.environ.get('GD') or r'D:\Steam\steamapps\common\Jedi Academy\GameData'
SRC = os.environ.get('SRC18') or J(os.path.dirname(HERE), 'src_build18.zip')
BK, STATE, DLL = J(GD, 'backup-before-weight-4'), J(HERE, 'state.json'), 'StudioCore.dll'
PACK, PATCH, SKEL = J('MD', 'zzz_zz_dooku_clips.pk3'), J('MD', 'zzz_zz_dooku_clips_weight.pk3'), J('MD', 'zzz_zz_weight_skeletons.pk3')      # PATCH: the small one of 1 January, now in the clips pack
FILM, FDIR = J('MD_FilmDuels', 'zzz_zz_zz_zz_zz_film_duels_weight.pk3'), J(GD, 'MD_FilmDuels')
KNOWN = 14145024                                                                    # StudioCore.dll of 1 January, 01:10 (Build 18, weight mode 3, lightning catch)
class Stop(Exception): pass
lines = []
def say(s=''): print('  ' + s, flush=True); lines.append(s)
def runs():
    try: return 'movieduels-' in subprocess.run(['tasklist'], capture_output=True, text=True).stdout.lower()
    except Exception: return False
def closed():
    if runs(): raise Stop('Movie Duels is running. Close the game and the launcher and start this again')
def adds():
    for r, _, f in os.walk(J(HERE, 'add')):
        for x in f: p = J(r, x); yield os.path.relpath(p, J(HERE, 'add')).replace('\\', '/'), p
def size(rel): p = J(GD, rel); return os.path.getsize(p) if os.path.isfile(p) else None
def load(): return json.load(open(STATE)) if os.path.isfile(STATE) else {}
def save(s):
    with open(STATE + '.part', 'w') as f: json.dump(s, f, indent=1)
    os.replace(STATE + '.part', STATE)
def check():
    for f in (DLL, PACK):
        if size(f) is None: raise Stop('%s was not found in %s' % (f, GD))
    if not os.path.isfile(SRC): raise Stop('src_build18.zip is not in the folder above this one')
    s, n = load(), size(DLL)
    if n not in (KNOWN, s.get('dll')): raise Stop('StudioCore.dll is not the one this was made from (%d instead of %d bytes), something newer could get lost. Tell Claude: weight 4, other StudioCore %d' % (n, KNOWN, n))
    base = json.load(open(J(HERE, 'install', 'base.json')))
    with zipfile.ZipFile(SRC) as z: have = {i.filename.replace('\\', '/'): i.CRC for i in z.infolist()}
    for n, c in base.items():
        if have.get(n) != c: raise Stop('src_build18.zip is not the one this was made for (%s is different). Tell Claude: weight 4, other source' % n)
    closed(); clipsw.data()
    G, was = clipsw.scan(J(GD, PACK)); say('clips pack: ' + ', '.join('%s %d frames' % (k.split('/')[-1], v) for k, v in G.items()) + (', with an earlier weight mode' if was else ''))
    if len(G) < 3 or len(set(G.values())) != 1: raise Stop('the clips pack is not as expected. Tell Claude: weight 4, clips pack')
    for p in glob.glob(J(glob.escape(J(GD, 'MD')), '*.pk3')):                       # a later pack with full skeletons of its own would hide ours
        n = os.path.basename(p)
        if n.upper() <= os.path.basename(PACK).upper(): continue
        try: g, _ = clipsw.scan(p)
        except Exception: continue
        if g: raise Stop('%s has full skeletons of its own and comes after the clips pack. Tell Claude: weight 4, %s' % (n, n))
    film = sum(os.path.getsize(p) for p in glob.glob(J(glob.escape(FDIR), '*.pk3')) if os.path.basename(p) != os.path.basename(FILM)) if os.path.isdir(FDIR) else 0
    need = size(PACK) * 2.4 + 2e8 + (7.5e8 if film else 0); free = shutil.disk_usage(GD).free; say('%.1f GB free on the drive of the game, %.1f GB needed' % (free / 1e9, need / 1e9))
    if free < need: raise Stop('not enough room on the drive of the game')
def source():
    for n, p in adds(): d = J(HERE, 'src', *n.split('/')); os.makedirs(os.path.dirname(d), exist_ok=True); shutil.copyfile(p, d)
    say('source: %d files put in' % sum(1 for _ in adds()))
def keep(rel):
    if size(rel) is None: return
    d = J(BK, rel); os.makedirs(os.path.dirname(d), exist_ok=True)
    if os.path.isfile(d): say('backup: %s is there already' % rel); return          # the one from before version 4
    shutil.copy2(J(GD, rel), d + '.part')
    if os.path.getsize(d + '.part') != size(rel): raise Stop('%s could not be backed up' % rel)
    os.replace(d + '.part', d); say('backup: ' + rel)
def put(src, rel):
    try:
        if os.path.isfile(J(GD, rel)): os.chmod(J(GD, rel), 0o666)                  # a write-protected file can't be replaced in Windows
        os.replace(src, J(GD, rel))
    except PermissionError: raise Stop('%s is in use. Close the game and the launcher and start this again' % rel)
def gone(rel):
    if size(rel) is None: return
    try: os.chmod(J(GD, rel), 0o666); os.remove(J(GD, rel))
    except PermissionError: raise Stop('%s is in use. Close the game and the launcher and start this again' % rel)
def install():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); keep(DLL); keep(PACK); keep(PATCH); s['on'] = True; save(s); os.makedirs(BK, exist_ok=True)
    # everything is made first, then put in
    a, b, c = J(BK, 'new_clips.pk3'), J(BK, 'new_skeletons.pk3'), J(BK, 'new_film.pk3')
    say('clips pack (a minute or two)...'); clipsw.pack(J(GD, PACK), a, clipsw.data(), say)
    say('other skeletons...'); done = skel.pack(J(GD, 'MD'), b, say); say('      with the steps of the weight mode: ' + (', '.join(done) or 'none found'))
    film = False
    if glob.glob(J(glob.escape(FDIR), '*film_duels*.pk3')):
        say('Film Duels (a minute or two)...')
        try: film4.pack(FDIR, c, say); film = True
        except clipsw.Bad as e: say('      left as they are: %s. Tell Claude: weight 4, film duels' % e)
    else: say('Film Duels are not installed, nothing to do for them')
    put(a, PACK); s['pack'] = size(PACK); save(s); gone(PATCH)
    if done: put(b, SKEL); s['skel'] = size(SKEL)
    if film: put(c, FILM); s['film'] = size(FILM)
    save(s); shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('weight mode 4 is in the game' + (' and in the Film Duels' if film else ''))
def undo():
    if os.path.isfile(J(JBK, DLL)): raise Stop('"4 Jumps and belt.bat" came later: start "Undo jumps and belt.bat" first')
    closed(); s = load()
    if not s.get('on'): raise Stop('weight mode 4 is not installed from here')
    for rel, k in ((DLL, 'dll'), (PACK, 'pack')):                                   # something installed later must not be thrown away
        b = J(BK, rel); n = size(rel)
        if n and k in s and n != s[k] and not (os.path.isfile(b) and n == os.path.getsize(b)): raise Stop('%s was changed again after weight mode 4. Undo that one first, or tell Claude: weight 4 undo' % rel)
    for rel in (DLL, PACK, PATCH):
        b = J(BK, rel)
        if os.path.isfile(b): shutil.copy2(b, J(GD, rel + '.new')); put(J(GD, rel + '.new'), rel); say('back: ' + rel)
    for rel, k in ((SKEL, 'skel'), (FILM, 'film')):
        if k in s and size(rel) is not None: gone(rel); say('taken out: ' + rel)
    save({}); say('the game is as it was before, with weight mode 3. The copies stay in ' + BK)
# ---- only the game file again (2 New legs.bat): the clips stay as they are
LBK = J(GD, 'backup-before-new-legs')
def legs_check():
    if size(DLL) is None: raise Stop('%s was not found in %s' % (DLL, GD))
    if not os.path.isfile(SRC): raise Stop('src_build18.zip is not in the folder above this one')
    s, n = load(), size(DLL)
    if not s.get('on') or n != s.get('dll'): raise Stop('StudioCore.dll is not the one of weight mode 4 (%d instead of %s bytes), something newer could get lost. Tell Claude: legs, other StudioCore %d' % (n, s.get('dll'), n))
    base = json.load(open(J(HERE, 'install', 'base.json')))
    with zipfile.ZipFile(SRC) as z: have = {i.filename.replace('\\', '/'): i.CRC for i in z.infolist()}
    for k, c in base.items():
        if have.get(k) != c: raise Stop('src_build18.zip is not the one this was made for (%s is different). Tell Claude: legs, other source' % k)
    closed(); say('weight mode 4 is installed, the source is right')
def legs():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); d = J(LBK, DLL)
    if not os.path.isfile(d): os.makedirs(LBK, exist_ok=True); shutil.copy2(J(GD, DLL), d + '.part'); os.replace(d + '.part', d); say('backup: backup-before-new-legs\\' + DLL)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('the new legs are in the game')
def legs_undo():
    closed(); s = load(); d = J(LBK, DLL)
    if not os.path.isfile(d): raise Stop('there is no copy in ' + LBK)
    if os.path.isfile(J(SBK, DLL)): raise Stop('the straight legs came after the new legs: start "Undo straight legs.bat" first')
    if size(DLL) != s.get('dll'): raise Stop('StudioCore.dll was changed again after the new legs. Undo that one first')
    shutil.copy2(d, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); os.remove(d); say('the legs are as before')
# ---- straight legs (3 Straight legs.bat): new clips and the game file. What was there is moved to a folder of its own, not copied
SBK = J(GD, 'backup-before-straight-legs')
OURS = ((DLL, 'dll'), (PACK, 'pack'), (SKEL, 'skel'), (FILM, 'film'))
def straight_check():
    for f in (DLL, PACK):
        if size(f) is None: raise Stop('%s was not found in %s' % (f, GD))
    if not os.path.isfile(SRC): raise Stop('src_build18.zip is not in the folder above this one')
    s = load()
    if not s.get('on'): raise Stop('weight mode 4 is not installed from here. Start "1 Install weight mode 4.bat", it has the straight legs in it')
    for rel, k in OURS:
        if k in s and size(rel) != s[k]: raise Stop('%s is not the one of weight mode 4 (%s instead of %s bytes), something newer could get lost. Tell Claude: straight legs, other %s %s' % (rel, size(rel), s[k], k, size(rel)))
    base = json.load(open(J(HERE, 'install', 'base.json')))
    with zipfile.ZipFile(SRC) as z: have = {i.filename.replace('\\', '/'): i.CRC for i in z.infolist()}
    for k, c in base.items():
        if have.get(k) != c: raise Stop('src_build18.zip is not the one this was made for (%s is different). Tell Claude: straight legs, other source' % k)
    closed(); clipsw.data(); need = sum(size(r) or 0 for r, _ in OURS) * 1.1 + 1e8; free = shutil.disk_usage(GD).free; say('%.1f GB free on the drive of the game, %.1f GB needed' % (free / 1e9, need / 1e9))
    if free < need: raise Stop('not enough room on the drive of the game')
    say('weight mode 4 is installed, the source is right')
def swap(new, rel):
    """the old one goes to the backup (the first time), the new one takes its place"""
    d = J(SBK, rel); os.makedirs(os.path.dirname(d), exist_ok=True)
    if os.path.isfile(J(GD, rel)) and not os.path.isfile(d):
        try: os.replace(J(GD, rel), d)
        except PermissionError: raise Stop('%s is in use. Close the game and the launcher and start this again' % rel)
        try: put(new, rel)
        except Exception: os.replace(d, J(GD, rel)); raise
        say('backup: backup-before-straight-legs\\' + rel)
    else: put(new, rel)
def straight():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); os.makedirs(SBK, exist_ok=True); a, b, c, e = J(SBK, 'new_clips.pk3'), J(SBK, 'new_skeletons.pk3'), J(SBK, 'new_film.pk3'), J(SBK, 'new_' + DLL)
    say('clips pack (a minute or two)...'); clipsw.pack(J(GD, PACK), a, clipsw.data(), say); say('other skeletons...'); done = skel.pack(J(GD, 'MD'), b, say); film = False
    if 'film' in s:
        say('Film Duels (a minute or two)...'); film4.pack(FDIR, c, say); film = True
    shutil.copy2(new, e)
    todo = [(a, PACK, 'pack')] + ([(b, SKEL, 'skel')] if done else []) + ([(c, FILM, 'film')] if film else []) + [(e, DLL, 'dll')]
    for src, rel, k in todo: swap(src, rel); s[k] = size(rel); save(s)
    say('the straight legs are in the game' + (' and in the Film Duels' if film else ''))
def straight_undo():
    if os.path.isfile(J(JBK, DLL)): raise Stop('"4 Jumps and belt.bat" came after the straight legs: start "Undo jumps and belt.bat" first')
    closed(); s = load(); have = [(r, k) for r, k in OURS if os.path.isfile(J(SBK, r))]
    if not have: raise Stop('there is nothing in ' + SBK)
    for rel, k in have:
        if size(rel) not in (None, s.get(k)): raise Stop('%s was changed again after the straight legs. Undo that one first' % rel)
    for rel, k in have: put(J(SBK, rel), rel); s[k] = size(rel); save(s); say('back: ' + rel)
    say('the legs are as before')
# ---- jumps, walk without the saber, saber on the belt (4 Jumps and belt.bat): only the game file, and a small pack with Maul's belt
JBK, BELT = J(GD, 'backup-before-jumps'), J('MD', 'z_zz_zz_zz_zz_maul_belt.pk3')
def jump_check(what='jumps'):
    if size(DLL) is None: raise Stop('%s was not found in %s' % (DLL, GD))
    if not os.path.isfile(SRC): raise Stop('src_build18.zip is not in the folder above this one')
    s, n = load(), size(DLL)
    if not s.get('on'): raise Stop('weight mode 4 is not installed from here. Start "1 Install weight mode 4.bat", it has all of this in it')
    if n != s.get('dll'): raise Stop('StudioCore.dll is not the one of weight mode 4 (%d instead of %s bytes), something newer could get lost. Tell Claude: %s, other StudioCore %d' % (n, s.get('dll'), what, n))
    base = json.load(open(J(HERE, 'install', 'base.json')))
    with zipfile.ZipFile(SRC) as z: have = {i.filename.replace('\\', '/'): i.CRC for i in z.infolist()}
    for k, c in base.items():
        if have.get(k) != c: raise Stop('src_build18.zip is not the one this was made for (%s is different). Tell Claude: %s, other source' % (k, what))
    closed(); free = shutil.disk_usage(GD).free
    if free < 2e8: raise Stop('not enough room on the drive of the game')
    say('weight mode 4 is installed, the source is right')
def jump():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); d = J(JBK, DLL)
    if not os.path.isfile(d): os.makedirs(JBK, exist_ok=True); shutil.copy2(J(GD, DLL), d + '.part'); os.replace(d + '.part', d); say('backup: backup-before-jumps\\' + DLL)
    b = J(HERE, 'install', os.path.basename(BELT))
    if os.path.isfile(b): shutil.copy2(b, J(GD, BELT + '.new')); put(J(GD, BELT + '.new'), BELT); say('new: ' + BELT)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('the jumps, the walk and the belt are in the game')
def jump_undo():
    if os.path.isfile(J(WBK, DLL)): raise Stop('"5 Walks Grievous hilts.bat" came later: start "Undo walks Grievous hilts.bat" first')
    closed(); s = load(); d = J(JBK, DLL)
    if not os.path.isfile(d): raise Stop('there is no copy in ' + JBK)
    if size(DLL) not in (None, s.get('dll')): raise Stop('StudioCore.dll was changed again after this. Undo that one first')
    shutil.copy2(d, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); gone(BELT); os.remove(d); say('as before')
# ---- Dennis's walks and jumps, Grievous, the hilts (5 Walks Grievous hilts.bat): only the game file
WBK = J(GD, 'backup-before-walks')
def walks_check(): jump_check('walks')
def walks():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); d = J(WBK, DLL)
    if not os.path.isfile(d): os.makedirs(WBK, exist_ok=True); shutil.copy2(J(GD, DLL), d + '.part'); os.replace(d + '.part', d); say('backup: backup-before-walks\\' + DLL)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('the walks, Grievous and the hilts are in the game')
def walks_undo():
    if os.path.isfile(J(FBK, DLL)): raise Stop('"6 Face9 revision.bat" came later: start "Undo Face9 revision.bat" first')
    closed(); s = load(); d = J(WBK, DLL)
    if not os.path.isfile(d): raise Stop('there is no copy in ' + WBK)
    if size(DLL) not in (None, s.get('dll')): raise Stop('StudioCore.dll was changed again after this. Undo that one first')
    shutil.copy2(d, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); os.remove(d); say('as before')
# ---- Face9 revision (6 Face9 revision.bat): only the game file
FBK = J(GD, 'backup-before-face9-revision')
def face_check(): jump_check('face9')
def face():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); d = J(FBK, DLL)
    if not os.path.isfile(d): os.makedirs(FBK, exist_ok=True); shutil.copy2(J(GD, DLL), d + '.part'); os.replace(d + '.part', d); say('backup: backup-before-face9-revision\\' + DLL)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('the Face9 revision is in the game')
def face_undo():
    if os.path.isfile(J(HBK, DLL)): raise Stop('"7 Saber on the belt.bat" came later: start "Undo saber on the belt.bat" first')
    closed(); s = load(); d = J(FBK, DLL)
    if not os.path.isfile(d): raise Stop('there is no copy in ' + FBK)
    if size(DLL) not in (None, s.get('dll')): raise Stop('StudioCore.dll was changed again after this. Undo that one first')
    shutil.copy2(d, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); os.remove(d); say('as before')
# ---- how a saber hangs on the belt (7 Saber on the belt.bat): only the game file
HBK = J(GD, 'backup-before-saber-belt')
def hilt_check(): jump_check('saber on the belt')
def hilt():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); d = J(HBK, DLL)
    if not os.path.isfile(d): os.makedirs(HBK, exist_ok=True); shutil.copy2(J(GD, DLL), d + '.part'); os.replace(d + '.part', d); say('backup: backup-before-saber-belt\\' + DLL)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); say('the saber on the belt is in the game')
def hilt_undo():
    closed(); s = load(); d = J(HBK, DLL)
    if not os.path.isfile(d): raise Stop('there is no copy in ' + HBK)
    if size(DLL) not in (None, s.get('dll')): raise Stop('StudioCore.dll was changed again after this. Undo that one first')
    shutil.copy2(d, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = size(DLL); save(s); os.remove(d); say('as before')
if __name__ == '__main__':
    code = 0; mode = sys.argv[1] if len(sys.argv) > 1 else 'check'
    try: {'check': check, 'source': source, 'install': install, 'undo': undo, 'legs_check': legs_check, 'legs': legs, 'legs_undo': legs_undo, 'straight_check': straight_check, 'straight': straight, 'straight_undo': straight_undo, 'jump_check': jump_check, 'jump': jump, 'jump_undo': jump_undo, 'walks_check': walks_check, 'walks': walks, 'walks_undo': walks_undo, 'face_check': face_check, 'face': face, 'face_undo': face_undo, 'hilt_check': hilt_check, 'hilt': hilt, 'hilt_undo': hilt_undo}[mode]()
    except (Stop, clipsw.Bad) as e: say(); say('STOPPED: %s' % e); code = 1
    except OSError as e: say(); say('STOPPED: %s%s' % (e, '. The drive is full' if e.errno == 28 or getattr(e, 'winerror', 0) == 112 else '')); code = 1
    except MemoryError: say(); say('STOPPED: not enough memory. Close other programs and start this again'); code = 1
    except Exception:
        import traceback
        say(traceback.format_exc()); say('STOPPED: an error in the script. Tell Claude: weight 4 stopped'); code = 1
    with open(J(HERE, 'log.txt'), 'a', encoding='utf-8') as f: f.write('---- %s\n' % mode + '\n'.join(lines) + '\n')
    sys.exit(code)
