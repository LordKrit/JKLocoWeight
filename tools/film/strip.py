import numpy as np,sys,matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt,subprocess,re
FS=53*7*8+2;FS=(FS+7)//8*8
bind=np.array([[float(x) for x in re.findall(r'bind\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)',l)[0]] for l in subprocess.run(['./info','x/models/players/_humanoid/pal_f9.gla'],capture_output=True,text=True).stdout.split('\n')[1:54]])
def load(n):
    b=open(n,'rb').read();k=int.from_bytes(b[:4],'little');a=np.frombuffer(b,'u1',k*FS,4).reshape(k,FS);d=a[:,:53*56].copy().view('f8').reshape(k,53,7);c=a[:,53*56:53*56+2]
    q,t=d[...,:4],d[...,4:];w,v=q[...,:1],q[...,1:];p=np.broadcast_to(bind,v.shape);u=2*np.cross(v,p);return p+w*u+np.cross(v,u)+t,c,q
CH=[((1,11,12,13,14,15,52),'k'),((3,5,6),'r'),((7,9,10),'b'),((13,38,40,42,45),'r'),((13,25,27,29,32),'b'),((3,1,7),'k')]
def feet(q,J,b,o):
    w,v=q[:,b,:1],q[:,b,1:];p=np.broadcast_to(np.array(o,float),v.shape);u=2*np.cross(v,p);return p+w*u+np.cross(v,u)+J[:,b]
def draw(ax,J,q,i,c,dx=0,side=True,dy=0):
    X=-J[i,:,1] if side else -J[i,:,0]
    for ch,col in CH:ax.plot(X[list(ch)]+dx,J[i][list(ch),2]+dy,col,lw=1.6)
    for s,b in((0,6),(1,10)):
        P=[feet(q[i:i+1],J[i:i+1],b,o)[0] for o in((0,2.0,-3.9),(0,-4.6,-3.9),(0,-7.0,-3.6))];xx=[(-p[1] if side else -p[0])+dx for p in P];ax.plot(xx,[p[2]+dy for p in P],'rb'[s],lw=3 if c[i,s] else 1.2)
    h=(-J[i,15,1] if side else -J[i,15,0])+dx;ax.add_patch(plt.Circle((h,J[i,15,2]+4+dy),3.6,fill=False,color='k'))
if __name__=='__main__':
    names=sys.argv[2:];n=14;fig,axs=plt.subplots(len(names),1,figsize=(26,3.1*len(names)),squeeze=False)
    for a,nm in zip(axs[:,0],names):
        J,c,q=load(nm);ix=np.linspace(0,len(J)-1,n).astype(int)
        for k,i in enumerate(ix):draw(a,J,q,i,c,dx=k*62+J[i,1,1]);a.text(k*62-10,-34,'%d'%i,fontsize=8)
        a.axhline(-24,color='.7',lw=.7);a.set_aspect('equal');a.set_title(nm,fontsize=9);a.axis('off')
    plt.tight_layout();plt.savefig(sys.argv[1],dpi=65)
