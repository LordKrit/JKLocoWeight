# mesh.py out.jpg model ent step cell views cols [t0 t1] : what the game showed, on the real model
import sys,re,struct,subprocess,math,numpy as np
sys.path.insert(0,'/home/claude/loco/w');from PIL import Image,ImageDraw
from gl import G
out,model,ent,step,cell,views,cols=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5]),sys.argv[6],int(sys.argv[7]);t0,t1=(int(sys.argv[8]),int(sys.argv[9])) if len(sys.argv)>9 else (0,1<<30)
g=G('/home/claude/loco/w/x/models/players/_humanoid/pal_f9.gla');ix={n:i for i,n in enumerate(g.n)};NB=53
F=[];cur=None
for l in open('/tmp/game.out',errors='replace'):
    if l.startswith('@@'):
        w=l.split();cur=None
        if int(w[2])==ent and t0<=int(w[1])<=t1:cur=dict(t=int(w[1]),n=w[3]+' '+w[4]+' '+w[5][5:],o=(float(w[6]),float(w[7])),b={});F.append(cur)
    elif l.startswith('@b') and cur is not None:
        w=l.split();cur['b'][w[1]]=np.array(list(map(float,w[2:14]))).reshape(3,4)
F=F[::step];C=np.array([[0,1,0],[-1,0,0],[0,0,1.]])
def quat(R):
    U,_,V=np.linalg.svd(R);R=U@V;w=math.sqrt(max(0,1+R[0,0]+R[1,1]+R[2,2]))/2
    if w>.05:return [w,(R[2,1]-R[1,2])/4/w,(R[0,2]-R[2,0])/4/w,(R[1,0]-R[0,1])/4/w]
    i=int(np.argmax(np.diag(R)));j,k=(i+1)%3,(i+2)%3;s=math.sqrt(max(1e-9,1+R[i,i]-R[j,j]-R[k,k]))*2;q=[0]*4;q[0]=(R[k,j]-R[j,k])/s;q[1+i]=s/4;q[1+j]=(R[j,i]+R[i,j])/s;q[1+k]=(R[k,i]+R[i,k])/s;return q
buf=struct.pack('<i',len(F));bad=[]
for f in F:
    W=[None]*NB
    for n,m in f['b'].items():
        if n not in ix or ix[n]>=NB:continue
        i=ix[n];bb=g.bind[i].copy();bb[:,:3]/=np.linalg.norm(bb[:,:3],axis=0);B=np.vstack([bb,[0,0,0,1]]);M=np.vstack([C@m,[0,0,0,1]])@np.linalg.inv(B);W[i]=(quat(M[:3,:3]),M[:3,3])
    for i in range(NB):
        if W[i] is None:W[i]=W[15] if (16<=i<24 or i==52) else W[g.par[i]] or ([1,0,0,0],[0,0,0])
    for q,t in W:buf+=struct.pack('<7d',*q,*t)
    buf+=b'\1\1'+b'\0'*6
open('/tmp/sh/m.clip','wb').write(buf)
rows=-(-len(F)//cols);inp=''.join('c /tmp/sh/m.clip %d 1 %d\n'%(r*cols,min(cols,len(F)-r*cols)) for r in range(rows))
subprocess.run(['./skin','x/models/players/_humanoid/pal_f9.gla',f'glm/{model}.glm','/tmp/sh/v.ppm',str(cell),views],input=inp,text=True,check=True,cwd='/home/claude/loco/w')
im=Image.open('/tmp/sh/v.ppm');d=ImageDraw.Draw(im)
for i,f in enumerate(F):d.text((i%cols*cell+2,i//cols*len(views)*cell+1),f['n'][:30],fill=(255,220,120))
im.save(out,quality=88);print(len(F),im.size)
