import sys;sys.path.insert(0,'.');from strip import *
N=['root','pel','mot','lf','lfx','lt','la','rf','rfx','rt','ra','l1','l2','tho','cer','cra']+['.']*8+['rcl','rh','rhx','rr','rrx','rha']+['.']*7+['lcl','lh','lhx','lr','lrx','lha']+['.']*10
def qa(n):
    J,c,q=load(n);out=[]
    for s,b in((0,6),(1,10)):
        B=feet(q,J,b,(0,-4.6,-3.2));d=np.hypot(*np.diff(B[:,:2],axis=0).T);on=(c[1:,s]>0)&(c[:-1,s]>0);d=d*on;k=np.where(d>.12)[0];out.append('LR'[s]+' slide '+' '.join('%d:%.2f'%(i,d[i]) for i in k[:14]))
        kn=[3,5,6] if s==0 else [7,9,10];u,v=J[:,kn[1]]-J[:,kn[0]],J[:,kn[2]]-J[:,kn[1]];a=np.degrees(np.arccos(((u*v).sum(1)/np.linalg.norm(u,axis=1)/np.linalg.norm(v,axis=1)).clip(-1,1)));out.append('knee %.0f..%.0f'%(a.min(),a.max()))
    # jerk of joints relative to the hips
    P=J-J[:,1:2];A=np.linalg.norm(np.diff(P,2,axis=0),axis=2);r=[]
    for b in(5,6,9,10,13,15,27,29,40,42):
        i=A[:,b].argmax();r.append((A[i,b],N[b],i+1))
    r.sort(reverse=True);out.append('jumps '+' '.join('%s@%d %.1f'%(x[1],x[2],x[0]) for x in r[:5]));z=J[:,1,2];out.append('hip acc z %.2f@%d'%(np.abs(np.diff(z,2)).max(),np.abs(np.diff(z,2)).argmax()));return n+'\n   '+'\n   '.join(out)
for a in sys.argv[1:]:print(qa(a))
