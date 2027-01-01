# jerk.py runs.. : sudden changes of speed of the drawn feet and hips against the body, per kind of picture (units a frame per frame), worst five each
import sys
from feet_pass import read
import numpy as np
for p in sys.argv[1:]:
    F=read(p);A={'feet':[],'hips':[]};T=[]
    for i in range(2,len(F)):
        a,b,c=F[i-2:i+1]
        if c['t']-b['t']>22 or b['t']-a['t']>22 or c['t']==b['t']:continue
        for s in('ltalus','rtalus'):
            q=lambda f:f['b'][s][:,3]-f['b']['pelvis'][:,3]
            v=np.linalg.norm(q(c)-2*q(b)+q(a));A['feet'].append(v);T.append((v,c['t'],a['n'],c['n'],s[0],c['p']))
        A['hips'].append(np.linalg.norm(c['b']['pelvis'][:,3]-2*b['b']['pelvis'][:,3]+a['b']['pelvis'][:,3]))
    print('==',p,' '.join('%s p50 %.2f p90 %.2f p99 %.2f max %.1f  >2: %d'%(k,*np.percentile(v,(50,90,99,100)),sum(x>2 for x in v)) for k,v in A.items()))
    T.sort(reverse=True)
    for t in T[:8]:print('   %.1f t%d %s > %s %s [%s]'%t)
