import sys
src=open('strip.py').read().split("if __name__")[0];exec(src)
def go(items,out,side=True):
    fig,axs=plt.subplots(len(items),1,figsize=(27,3.0*len(items)),squeeze=False)
    for a,n in zip(axs[:,0],items):
        J,c,q=load(n);n_=16;s=np.hypot(*(np.diff(J[:,1,:2],axis=0)*60).T);e=np.where(s>40)[0].max() if (s>40).any() else len(J)//2;ix=np.r_[np.linspace(5,max(6,e-60),6),np.linspace(max(7,e-50),min(len(J)-1,e+90),10)].astype(int)
        for k,i in enumerate(ix):
            draw(a,J,q,i,c,dx=k*70+J[i,1,1]);a.text(k*70-10,-34,'%d'%i,fontsize=8);g=J[i,32]-J[i,34];g/=np.linalg.norm(g);h=J[i,32:36].mean(0);a.plot([-h[1]+k*70+J[i,1,1],-h[1]-g[1]*40+k*70+J[i,1,1]],[h[2],h[2]+g[2]*40],'g',lw=1)
        a.axhline(-24,color='.7',lw=.7);a.set_aspect('equal');a.set_title(n,fontsize=9);a.axis('off')
    plt.tight_layout();plt.savefig(out,dpi=62)
go(sys.argv[2:],sys.argv[1])
