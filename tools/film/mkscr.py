# script for the render test: one or more actors on the studio floor
import numpy as np,sys
OFF={l.split()[0]:(int(l.split()[1]),int(l.split()[2])) for l in open('offs.txt')}
def root(c):return np.loadtxt(c+'.root')
class Scene:
    def __init__(s,out,size=(960,540),look='three_point',map_='rmd_studio',sets=()):
        s.o=['size %d %d'%size,'set r_ext_multisample 0','set r_cubeMapping 1','set cl_renderer MovieDuels-rdsp-RendMD9','set rmd_3dSabers 1','set rmd_saberStyle 1','set r_dlightMode 1','set r_dynamicGlow 1']+['set %s'%x for x in sets]+['map '+map_,'dt 33'];s.out=out;s.n=0;s.sab=[]
    def actor(s,model,skin,saber=False):
        s.o.append('g2 %s %s 0 0 24 0 0'%(model,skin));k=s.n;s.n+=1
        if saber:s.o+=['g2p models/weapons2/saber_maul/saber_maul.glm']+['saber 0 0 0 0 0 1 38 red jka 1 0 0 0']*2;s.sab.append(k)
        return k
    # model space -> world: turned by 90 degrees, so that -y (forward) becomes +x
    def put(s,k,clip,i,at,saberon=1):
        r=root(clip) if not hasattr(s,'c') or clip not in s.c else s.c[clip]
        if not hasattr(s,'c'):s.c={}
        s.c[clip]=r;i=min(i,len(r)-1);q=r[i];w=lambda x,y,z:(-y+at[0],x+at[1],z+24)
        p=w(q[0],q[1],0);s.o.append('p %d %.3f %.3f 24 0 %d'%(k,p[0],p[1],OFF[clip][0]+i))
        if k in s.sab:
            g=np.array(w(q[2],q[3],q[4]));d=np.array([-q[6],q[5],q[7]]);n=np.array([-q[9],q[8],q[10]]);x=np.cross(n,d);x/=np.linalg.norm(x);y=np.cross(d,x);j=s.sab.index(k)
            s.o.append('pm %d %.3f %.3f %.3f '%(j,*g)+' '.join('%.5f'%v for v in(*x,*y,*d)))
            for e,sg in((0,1),(1,-1)):
                b=g+d*10.4*sg;s.o.append('sm %d %.3f %.3f %.3f %.5f %.5f %.5f %.2f'%(j*2+e,*b,*(d*sg),max(38*saberon,.1)))
        return np.array(p)
    def cam(s,e,a,fov=60):
        d=np.array(a,float)-np.array(e,float);s.o.append('cam %.3f %.3f %.3f %.4f %.4f %g'%(*e,-np.degrees(np.arctan2(d[2],np.hypot(d[0],d[1]))),np.degrees(np.arctan2(d[1],d[0])),fov))
    def frame(s,name=None):s.o.append('frames 1' if name is None else 'shot %s 1'%name)
    def save(s):open('/home/claude/rmd/hx/%s.txt'%s.out,'w').write('\n'.join(s.o)+'\n')
