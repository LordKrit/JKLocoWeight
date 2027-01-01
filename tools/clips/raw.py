# raw.py out.jpg model cell views rows: clip:first:step:count
import sys,subprocess
from PIL import Image
out,model,cell,views=sys.argv[1:5]
r=[]
for x in sys.argv[5:]:
    c,a,s,n=x.split(':');r.append(f'c {c} {a} {s} {n}')
subprocess.run(['./skin','x/models/players/_humanoid/pal_f9.gla',f'glm/{model}.glm','/tmp/sh/v.ppm',cell,views],input='\n'.join(r)+'\n',text=True,check=True)
Image.open('/tmp/sh/v.ppm').save(out,quality=85)
