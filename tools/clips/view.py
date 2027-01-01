# view.py out.jpg model cell views rows...   row = gla:ANIM | set.clip (game dir given by DIR) ; count by COLS
import sys,os,subprocess
from PIL import Image
from gl import *
from loco2clip import conv
C=cfg();D=os.environ.get('DIR','game2');K=int(os.environ.get('COLS','8'))
def rows(a):
    r=[]
    for x in a:
        if x.startswith('gla:'):
            f,n,_,_=C[x[4:]];r.append(f'g {f} {max(1,n//K)} {min(K,n)}')
        else:
            s,c=x.split('.');o=f'/tmp/sh/{s}_{c}.clip';n=conv(f'{D}/{s}.loco',c,o)['N'];r.append(f'c {o} 0 {max(1,-(-n//K))} {K}')
    return r
out,model,cell,views=sys.argv[1:5]
subprocess.run(['./skin','x/models/players/_humanoid/pal_f9.gla',f'glm/{model}.glm','/tmp/sh/v.ppm',cell,views],input='\n'.join(rows(sys.argv[5:]))+'\n',text=True,check=True)
Image.open('/tmp/sh/v.ppm').save(out,quality=88)
