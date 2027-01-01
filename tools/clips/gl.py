import struct,mmap,numpy as np,zipfile,re
class G:
    def __init__(s,p='/tmp/g/pal_f9.gla'):
        f=open(p,'rb');s.d=np.memmap(p,np.uint8,'r');h=bytes(s.d[:100]);s.nf,s.of=struct.unpack_from('<2i',h,76);s.nb,s.op=struct.unpack_from('<2i',h,84)
        s.n=[];s.par=[];s.p=[];s.bind=[]
        for k in range(s.nb):
            o=100+struct.unpack_from('<i',bytes(s.d[100+k*4:104+k*4]))[0];b=bytes(s.d[o:o+168]);s.n.append(b[:64].split(b'\0')[0].decode());s.par.append(struct.unpack_from('<i',b,68)[0]);m=np.array(struct.unpack_from('<12f',b,72)).reshape(3,4);s.bind.append(m);s.p.append(m[:,3])
        s.p=np.array(s.p)
    def loc(s,a,n):   # quats wxyz n,nb,4 ; t
        i=np.asarray(s.d[s.of+a*s.nb*3:s.of+(a+n)*s.nb*3]).reshape(n,s.nb,3).astype(np.int64);i=i[...,0]|i[...,1]<<8|i[...,2]<<16
        u,inv=np.unique(i,return_inverse=True);c=np.stack([np.frombuffer(bytes(s.d[s.op+k*14:s.op+k*14+14]),'<u2') for k in u]).astype(float)[inv.reshape(i.shape)]
        q=c[...,:4]/16383-2;q/=np.linalg.norm(q,axis=-1,keepdims=True);return q,c[...,4:]/64-512
def mat(q):
    w,x,y,z=np.moveaxis(q,-1,0);return np.stack([1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y),2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x),2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)],-1).reshape(q.shape[:-1]+(3,3))
def world(g,a,n):
    q,t=g.loc(a,n);M=mat(q);R=np.zeros_like(M);T=np.zeros_like(t);done=set()
    def go(k):
        if k in done:return
        p=g.par[k]
        if p<0:R[:,k]=M[:,k];T[:,k]=t[:,k]
        else:
            go(p);R[:,k]=R[:,p]@M[:,k];T[:,k]=np.einsum('nij,nj->ni',R[:,p],t[:,k])+T[:,p]
        done.add(k)
    for k in range(g.nb):go(k)
    return R,T
def joints(g,a,n):
    R,T=world(g,a,n);return np.einsum('nkij,kj->nki',R,g.p)+T,R
def rv(R):
    c=np.clip((np.trace(R,axis1=-2,axis2=-1)-1)/2,-1,1);a=np.arccos(c);v=np.stack([R[...,2,1]-R[...,1,2],R[...,0,2]-R[...,2,0],R[...,1,0]-R[...,0,1]],-1);return v*(a/np.maximum(2*np.sin(a),1e-6))[...,None]*57.2958
def cfg(p='/home/claude/b18/clips_new.pk3'):
    t=zipfile.ZipFile(p).read('models/players/_humanoid/animation.cfg').decode('latin1');r={}
    for l in t.splitlines():
        w=l.split('//')[0].split()
        if len(w)>=5 and w[0].isupper():r[w[0]]=(int(w[1]),int(w[2]),int(w[3]),float(w[4]))
    return r
def loco(p='/tmp/g/md_loco.bin',base=386198):
    d=open(p,'rb').read();o=4;i=lambda k:struct.unpack_from('<i',d,k)[0];ns=i(12);nc=i(16);o=20;r={}
    for _ in range(ns):
        s=d[o:o+16].split(b'\0')[0].decode();o+=16
        for _ in range(nc):
            c=d[o:o+16].split(b'\0')[0].decode();o+=16;lp,f,n=struct.unpack_from('<3i',d,o);m=struct.unpack_from('<4i',d,o+12);o+=28;r[s,c]=(base+f,n,m);o+=40*n
    return r
