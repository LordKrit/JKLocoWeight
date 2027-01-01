# one clip of a .loco as a .clip for skin:  loco2clip.py file.loco name out.clip
import sys,struct
from info_loco import load
def conv(f,name,out):
    G,T,b=load(f)
    for g in G:
        if g['n']==name:
            open(out,'wb').write(struct.pack('<i',g['N'])+b[g['off']:g['off']+(53*56+8)*g['N']]);return g
    raise SystemExit('no '+name)
if __name__=='__main__':print(conv(*sys.argv[1:4])['N'])
