import numpy as np,sys
from info_loco import load
from strip import bind
def joints(b,g):
    FS=53*56+8;a=np.frombuffer(b,'u1',g['N']*FS,g['off']).reshape(g['N'],FS);d=a[:,:53*56].copy().view('f8').reshape(g['N'],53,7);q,t=d[...,:4],d[...,4:];w,v=q[...,:1],q[...,1:];p=np.broadcast_to(bind,v.shape);u=2*np.cross(v,p);return p+w*u+np.cross(v,u)+t,a[:,53*56:53*56+2]
if __name__=='__main__':
    K=[1,5,6,9,10,13,15,27,29,40,42];N=['pelvis','lknee','lfoot','rknee','rfoot','chest','head','relb','rhand','lelb','lhand']
    for w in sys.argv[1:]:
        G,T,b=load('game/%s.loco'%w)
        for g in G:
            J,c=joints(b,g);J=J[:,K];
            if g['loop']:J=np.concatenate([J,J[:3]])
            v=np.diff(J,axis=0)*30;a=np.abs(np.linalg.norm(np.diff(v,axis=0),axis=2));i=np.unravel_index(a.argmax(),a.shape)
            if a.max()>260:print('%-7s %-7s n %3d  %4.0f at %d %s'%(w,g['n'],g['N'],a.max(),i[0]+1,N[i[1]]), 'contacts',c[max(0,i[0]-1):i[0]+4].tolist())
