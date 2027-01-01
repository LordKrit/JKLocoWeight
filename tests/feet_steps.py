# gstep.py runs.. : the steps the game really drew, in the measure of BF2's (leg lengths): length, lift, weight between the feet, toes, landing
import sys,math,os
import numpy as np
sys.path.insert(0,__import__('os').path.dirname(__file__))
from feet_pass import read,level
D=math.degrees;cl=lambda x:max(-1,min(1,x))
def q(v,p):return sorted(v)[int(p*(len(v)-1)+.5)] if v else float('nan')
for p in sys.argv[1:]:
    F=read(p);L=level(read('/tmp/q50.out') if 'gr' not in p else F);X=[];runs=[];last=None
    for f in F:
        b=f['b'];x={'t':f['t'],'n':f['n']};z=[];h=4.2 if 'gr' not in p else 7.3
        for k,s in enumerate('lr'):
            m=b[s+'talus'];lev=m[:,:3]@L[s][0].T;fl=L[s][1]-h;pt=[lev@np.array(v)+m[:,3] for v in((-2.0,1.8,-h),(-2.0,-1.8,-h),(6.0,2,-h),(6.0,-2,-h),(8.2,0,-h+.2))]
            x[s]=(lev@np.array((6.0,0,-h))+m[:,3],min(v[2] for v in pt)-fl,D(math.asin(cl(lev[2,0]))))
        H=(b['lfemurYZ'][:,3]+b['rfemurYZ'][:,3])/2;x['h']=H;x['L']=np.linalg.norm(b['ltibia'][:,3]-b['lfemurYZ'][:,3])+np.linalg.norm(b['ltalus'][:,3]-b['ltibia'][:,3])
        if last and x['t']-last['t']>60:X.append(None)
        X.append(x);last=x
    seg=[];cur=[]
    for x in X+[None]:
        if x is None:
            if len(cur)>5:seg.append(cur)
            cur=[]
        else:cur.append(x)
    T={}
    for S in seg:
        o=np.zeros(2);st='l';P=[]
        for i,x in enumerate(S):
            if i:
                ot='r' if st=='l' else 'l'
                if x[st][1]-x[ot][1]>1.3:st=ot
                y=D(0);o=o-(x[st][0][:2]-S[i-1][st][0][:2])
            P.append({s:x[s][0][:2]+o for s in 'lr'}|{'h':x['h'][:2]+o})
        for s in 'lr':
            n=len(S);v=[np.linalg.norm(P[min(n-1,i+1)][s]-P[max(0,i-1)][s])/max(1,(S[min(n-1,i+1)]['t']-S[max(0,i-1)]['t'])) for i in range(n)]
            mv=[S[i][s][1]>.9 or v[i]>.028 for i in range(n)];i=0
            while i<n:
                if not mv[i]:i+=1;continue
                e=i
                while e<n and mv[e]:e+=1
                a,b=i-1,e;i=e
                if a<0 or b>=n:continue
                l=np.linalg.norm(P[b][s]-P[a][s]);LL=S[a]['L']
                if l<4:continue
                oth='r' if s=='l' else 'l'
                def w(j):
                    d=P[j][s]-P[j][oth];dd=d@d;return (P[j]['h']-P[j][oth])@d/dd if dd>16 else float('nan')
                key=S[(a+b)//2]['n'];key='clip' if key[0]=='*' and key!='*-' else ('game run' if 'RUN' in key or 'SPRINT' in key else 'game walk' if 'WALK' in key or 'STRAFE' in key else 'layer')
                T.setdefault(key,[]).append((l/LL,max(S[j][s][1] for j in range(a,b+1))/LL,min(S[j][s][2] for j in range(a,b+1)),max(S[j][s][2] for j in range(a,b+1)),S[b-1][s][2],w(a),w(b),S[b]['t']-S[a]['t']))
    print('==',p)
    for k,v in sorted(T.items()):
        print('  %-10s %3d steps |'%(k,len(v)),' | '.join('%s %6.2f %6.2f %6.2f'%(n,*[q([a[c] for a in v if a[c]==a[c]],pp) for pp in(.1,.5,.9)]) for c,n in enumerate(('len','lift','down','up','land','w off','w land','ms'))))
