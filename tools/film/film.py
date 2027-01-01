from mkscr import *
from scipy.ndimage import gaussian_filter1d as G
import json,sys
W,H=960,540;LANE=-480;X0=-520;CAMS={}
sets=['rmd_film 0','rmd_characterLight 2','rmd_exposure 1.1','rmd_motionBlur 0','rmd_lensBlur 0','rmd_grain 0','rmd_saberTrail 0','rmd_saberGlow 0.5','rmd_saberLight 0.35','rmd_reflections 0']
JOB={'fm':('maul_tpm_f9','default',True,['m/run','m/sprint','m/walk','m/pivot','l/maul']),'fp':('plagueis_ep3','default',False,['p/run','p/sprint','p/walk','p/pivot','l/plag'])}
for tag,(mo,sk,sa,clips) in JOB.items():
    s=Scene(tag,(W,H),sets=sets);a=s.actor(mo,sk,sa);s.o=[x.replace('dt 33','dt 17') for x in s.o]
    for c in clips:
        r=root(c+'.clip');x=-r[:,1];span=x.max()-x.min();x0=X0-x.min() if span>300 else -350;y=r[:,0]
        cx=G(x,16,mode='nearest')+x0;cy=G(y,25,mode='nearest')+LANE;key=c.replace('/','_');cam=[]
        for i in range(16):s.put(a,c+'.clip',0,(x0,LANE));s.cam((cx[0]+28,cy[0]-200,42),(cx[0],cy[0],27),46);s.frame()
        for i in range(len(r)):
            s.put(a,c+'.clip',i,(x0,LANE));e=(cx[i]+28,cy[i]-200,42);t=(cx[i],cy[i],27);s.cam(e,t,46);cam.append([*e,*t,46]);s.frame('fr_%s_%04d.ppm'%(key,i))
        CAMS[key]=dict(cam=cam,x0=x0,lane=LANE,n=len(r))
    s.save()
json.dump(CAMS,open('cams.json','w'))
