# film scripts for the whole cast.   film2.py [test]
from mkscr import *
from scipy.ndimage import gaussian_filter1d as Gf
import json,sys,os
TEST=len(sys.argv)>1;W,H=(480,270) if TEST else (854,480);ST=2 if TEST else 1;LANE=-480;X0=-520;CAMS={}
sets=['rmd_film 0','rmd_characterLight 2','rmd_exposure 1.1','rmd_motionBlur 0','rmd_lensBlur 0','rmd_grain 0','rmd_saberTrail 0','rmd_saberGlow 0.5','rmd_saberLight 0.35','rmd_reflections 0','r_ssao 0']
SP='models/weapons2/saber_plasma/saber_'
# model, skin, size, hilt, blade colour, length, start of the blade on the hilt, camera distance
CAST={'obi':('obiwan_ep3','default',1,SP+'obi_wan.glm','blue',36,3,1),'ani':('anakin','default',1,SP+'anakin.glm','blue',36,3,1),'mace':('macewindu','default',1,SP+'mace.glm','purple',36,3,1),'vader':('vader_ep2','default',1.13,SP+'vader3.glm','red',36,2,1.12),
'sid1':('PL_PalpatineSidious','closed',1,'','',0,0,1),'sid3':('palpatine','sith_hood2',1,SP+'sidious.glm','red',36,2,1),'yoda':('yoda','default',.45,SP+'yoda.glm','green',23,.3,.56),'maul':('maul_tpm_f9','default',1,'staff','red',38,10.4,1),'plag':('plagueis_ep3','default',1,'','',0,0,1)}
ALL=['run','sprint','pivot','leap','jump','spot','walk','crouch','face'];SLOW={'walk','crouch','face'}
ONLY=os.environ.get('ONLY','').split()
have_skip=lambda t:os.environ.get('WHO') and t not in os.environ['WHO'].split()
HAVE={('sid1',m) for m in('sprint','walk')}
for tag,(mo,sk,sc,hilt,col,ln,bs,cd) in CAST.items():
    s=Scene('c_'+tag+os.environ.get('SUF',''),(W,H),sets=sets);s.o=[x.replace('dt 33','dt %d'%(17*ST)) for x in s.o];s.o.append('g2 %s %s 0 0 24 0 0'%(mo,sk));two=hilt=='staff'
    if hilt:s.o+=['g2p '+('models/weapons2/saber_maul/saber_maul.glm' if two else hilt)]+['saber 0 0 0 0 0 1 %d %s jka 1 0 0 0'%(ln,col)]*(2 if two else 1)
    for mv in ALL:
        have=(tag,mv) in HAVE or (ONLY and mv not in ONLY);ST=2 if mv in SLOW else 1;s.o.append('dt %d'%(17*ST))
        c=tag+'/'+mv;r=root(c+'.clip');r[:,:2]*=sc;r[:,2:5]*=sc;lane=LANE-min(0,(r[:,0].min()+45) if r[:,0].min()<-60 else 0);x=-r[:,1];span=x.max()-x.min();x0=X0-x.min() if span>300 else -350;y=r[:,0];cx=Gf(x,16,mode='nearest')+x0;cy=Gf(y,25,mode='nearest')+lane;up=np.zeros(len(r))
        if mv in('jump','leap'):z=root(c+'.clip')[:,-1]*sc;up=Gf(np.maximum(z-np.median(z),0),9,mode='nearest')*.75;cd=CAST[tag][7]*1.06
        else:cd=CAST[tag][7]
        key=c.replace('/','_');cam=[]
        def put(i):
            q=r[i];w=lambda a,b,z:(-b+x0,a+lane,z+24*sc);p=w(q[0],q[1],0);s.o.append('p 0 %.3f %.3f %.3f 0 %d %.3f'%(p[0],p[1],24*sc,OFF[c+'.clip'][0]+i,sc))
            if hilt:
                g=np.array(w(q[2],q[3],q[4]));d=np.array([-q[6],q[5],q[7]]);n=np.array([-q[9],q[8],q[10]]);X=np.cross(n,d);X/=np.linalg.norm(X);Y=np.cross(d,X);o=g if two else g+d*(1.5 if sc>.6 else 1.)
                s.o.append('pm 0 %.3f %.3f %.3f '%tuple(o)+' '.join('%.5f'%v for v in(*X,*Y,*d)))
                for e,sg in(((0,1),(1,-1)) if two else ((0,1),)):b=o+d*bs*sg;s.o.append('sm %d %.3f %.3f %.3f %.5f %.5f %.5f %.2f'%(e,*b,*(d*sg),ln))
        for i in range(0,0 if have else 16,ST):put(0);s.cam((cx[0]+28*cd,cy[0]-200*cd,42*cd+up[0]),(cx[0],cy[0],27*cd+up[0]),46);s.frame()
        for i in range(len(r)):
            e=(cx[i]+28*cd,cy[i]-200*cd,42*cd+up[i]);t=(cx[i],cy[i],27*cd+up[i]);cam.append([*e,*t,46])
            if i%ST or have:continue
            put(i);s.cam(e,t,46);s.frame('fr_%s_%04d.ppm'%(key,i))
        CAMS[key]=dict(cam=cam,x0=x0,lane=lane,n=len(r),sc=sc,cd=cd,st=1 if (tag,mv) in HAVE else 2 if mv in SLOW else 1)
    if not have_skip(tag):s.save()
CAMS and json.dump(CAMS,open('cams_t.json' if TEST else 'cams.json','w'))
