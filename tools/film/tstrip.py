import sys
exec(open('strip.py').read().split("if __name__")[0])
its=sys.argv[2:];fig,axs=plt.subplots(len(its),1,figsize=(27,3.3*len(its)),squeeze=False)
for a,n in zip(axs[:,0],its):
    J,c,q=load(n);ix=np.linspace(int(len(J)*.12),int(len(J)*.8),17).astype(int)
    for k,i in enumerate(ix):
        # seen from his side: model -y to the right
        draw(a,J,q,i,c,dx=k*66+J[i,1,1]);a.text(k*66-10,-34,'%d'%i,fontsize=8);g=J[i,32]-J[i,34];g/=np.linalg.norm(g);h=J[i,32:36].mean(0);o=k*66+J[i,1,1];a.plot([-h[1]+o,-h[1]-g[1]*40+o],[h[2],h[2]+g[2]*40],'g',lw=1)
        f=feet(q[i:i+1],J[i:i+1],15,(0,-5,0))[0]-J[i,15];a.plot([-J[i,15,1]+o,-J[i,15,1]-f[1]*1.6+o],[J[i,15,2]+4]*2,'m',lw=2)
    a.axhline(-24,color='.7',lw=.7);a.set_aspect('equal');a.set_title(n,fontsize=9);a.axis('off')
plt.tight_layout();plt.savefig(sys.argv[1],dpi=62)
