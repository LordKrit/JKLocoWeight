# Weight mode for Movie Duels Build 18.     weight.py check | source | install | undo      (started by the .bat files)
# Everything that is replaced goes to GameData\backup-before-weight-mode first. Undo puts it back.
import os, sys, json, shutil, zipfile, subprocess, glob
import clipsw
HERE = os.path.dirname(os.path.abspath(__file__)); J = os.path.join
GD = os.environ.get('GD') or r'D:\Steam\steamapps\common\Jedi Academy\GameData'
SRC = os.environ.get('SRC18') or J(os.path.dirname(HERE), 'src_build18.zip')
BK, STATE, PACK, DLL = J(GD, 'backup-before-weight-mode'), J(HERE, 'state.json'), J('MD', 'zzz_zz_dooku_clips.pk3'), 'StudioCore.dll'
KNOWN = 11469824                                                                    # StudioCore.dll of 31 December, 14:28 (Build 18 with the Director lights)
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
def load(): return json.load(open(STATE)) if os.path.isfile(STATE) else {}
def save(s):
    with open(STATE + '.part', 'w') as f: json.dump(s, f, indent=1)
    os.replace(STATE + '.part', STATE)
def check():
    for f in (DLL, PACK):
        if not os.path.isfile(J(GD, f)): raise Stop('%s was not found in %s' % (f, GD))
    if not os.path.isfile(SRC): raise Stop('src_build18.zip is not in the folder above this one')
    s, n = load(), os.path.getsize(J(GD, DLL))
    if n not in (KNOWN, s.get('dll')): raise Stop('StudioCore.dll is not the one this was made from (%d instead of %d bytes), something newer could get lost. Tell Claude: weight mode, other StudioCore %d' % (n, KNOWN, n))
    base = json.load(open(J(HERE, 'install', 'base.json')))
    with zipfile.ZipFile(SRC) as z: have = {i.filename.replace('\\', '/'): i.CRC for i in z.infolist()}
    for n, c in base.items():
        if have.get(n) != c: raise Stop('src_build18.zip is not the one this was made for (%s is different). Tell Claude: weight mode, other source' % n)
    closed(); clipsw.data()
    G, was = clipsw.scan(J(GD, PACK)); say('clips pack: ' + ', '.join('%s %d frames' % (k.split('/')[-1], v) for k, v in G.items()) + (', with an earlier weight mode' if was else ''))
    if len(G) < 3 or len(set(G.values())) != 1: raise Stop('the clips pack is not as expected. Tell Claude: weight mode, clips pack')
    for p in glob.glob(J(glob.escape(J(GD, 'MD')), '*.pk3')):                       # a later pack with full skeletons of its own would hide ours
        n = os.path.basename(p)
        if n.upper() <= os.path.basename(PACK).upper(): continue
        try: g, _ = clipsw.scan(p)
        except Exception: continue
        if g: raise Stop('%s has full skeletons of its own and comes after the clips pack. Tell Claude: weight mode, %s' % (n, n))
    need = os.path.getsize(J(GD, PACK)) * 2.3; free = shutil.disk_usage(GD).free; say('%.1f GB free on the drive of the game, %.1f GB needed' % (free / 1e9, need / 1e9))
    if free < need: raise Stop('not enough room on the drive of the game')
def source():
    for n, p in adds(): d = J(HERE, 'src', *n.split('/')); os.makedirs(os.path.dirname(d), exist_ok=True); shutil.copyfile(p, d)
    say('source: %d files of the weight mode put in' % sum(1 for _ in adds()))
def keep(rel):
    d = J(BK, rel); os.makedirs(os.path.dirname(d), exist_ok=True)
    if os.path.isfile(d): say('backup: %s is there already' % rel); return          # the one from before the weight mode
    shutil.copy2(J(GD, rel), d + '.part')
    if os.path.getsize(d + '.part') != os.path.getsize(J(GD, rel)): raise Stop('%s could not be backed up' % rel)
    os.replace(d + '.part', d); say('backup: ' + rel)
def put(src, rel):
    try:
        if os.path.isfile(J(GD, rel)): os.chmod(J(GD, rel), 0o666)                  # a write-protected file can't be replaced in Windows
        os.replace(src, J(GD, rel))
    except PermissionError: raise Stop('%s is in use. Close the game and the launcher and start this again' % rel)
def install():
    closed(); new = J(HERE, 'out', DLL)
    if not os.path.isfile(new) or os.path.getsize(new) < 5e6: raise Stop('out\\%s is missing' % DLL)
    s = load(); keep(DLL); keep(PACK)
    if s.get('dll') and s.get('dll') == os.path.getsize(J(GD, DLL)): shutil.copy2(J(GD, DLL), J(BK, 'StudioCore before this update.dll')); say('backup: the StudioCore.dll of the last version as well')
    s['on'] = True; save(s)
    tmp = J(BK, 'new.pk3'); say('clips pack (a minute or two)...'); clipsw.pack(J(GD, PACK), tmp, clipsw.data(), say); put(tmp, PACK)
    s['pack'] = os.path.getsize(J(GD, PACK)); save(s)
    shutil.copy2(new, J(GD, DLL + '.new')); put(J(GD, DLL + '.new'), DLL); s['dll'] = os.path.getsize(J(GD, DLL)); save(s); say('the weight mode is in the game')
def undo():
    closed()
    s = load()
    if not s.get('on'): raise Stop('the weight mode is not installed from here')
    for rel, k in ((DLL, 'dll'), (PACK, 'pack')):                                   # something installed later must not be thrown away
        b = J(BK, rel); n = os.path.getsize(J(GD, rel)) if os.path.isfile(J(GD, rel)) else None
        if n and k in s and n != s[k] and not (os.path.isfile(b) and n == os.path.getsize(b)): raise Stop('%s was changed again after the weight mode. Undo that one first, or tell Claude: weight mode undo' % rel)
    for rel in (DLL, PACK):
        b = J(BK, rel)
        if os.path.isfile(b): shutil.copy2(b, J(GD, rel + '.new')); put(J(GD, rel + '.new'), rel); say('back: ' + rel)
    save({}); say('the game is as it was before. The copies stay in ' + BK)
if __name__ == '__main__':
    code = 0; mode = sys.argv[1] if len(sys.argv) > 1 else 'check'
    try: {'check': check, 'source': source, 'install': install, 'undo': undo}[mode]()
    except (Stop, clipsw.Bad) as e: say(); say('STOPPED: %s' % e); code = 1
    except OSError as e: say(); say('STOPPED: %s%s' % (e, '. The drive is full' if e.errno == 28 or getattr(e, 'winerror', 0) == 112 else '')); code = 1
    except Exception:
        import traceback
        say(traceback.format_exc()); say('STOPPED: an error in the script. Tell Claude: weight mode stopped'); code = 1
    with open(J(HERE, 'log.txt'), 'a', encoding='utf-8') as f: f.write('---- %s\n' % mode + '\n'.join(lines) + '\n')
    sys.exit(code)
