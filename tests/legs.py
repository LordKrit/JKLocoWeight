# legs.py [file] : what is wrong with the legs, by part of the test
import sys,math,collections
B='pelvis lfemurYZ ltibia ltalus rfemurYZ rtibia rtalus'.split()
F=[];cur=None;part='-'
for l in open(sys.argv[1] if len(sys.argv)>1 else '/tmp/game.out',errors='replace'):
    if l.startswith('=='):part=l[2:].strip()[:1]
    elif l.startswith('@@'):
        w=l.split();cur=None
        if w[2]=='0':cur=dict(t=int(w[1]),n=w[5] if w[3]=='-' else '*'+w[3],o=(float(w[6]),float(w[7])),p=part,b={});F.append(cur)
    elif l.startswith('@b') and cur is not None:
        w=l.split()
        if w[1] in B:m=list(map(float,w[2:14]));cur['b'][w[1]]=((m[3],m[7],m[11]),m)
def seg(a,b,c,d):
    best=9e9
    for i in range(9):
        p=[a[k]+(b[k]-a[k])*i/8 for k in range(3)]
        v=[d[k]-c[k] for k in range(3)];L=sum(x*x for x in v);t=max(0,min(1,sum((p[k]-c[k])*v[k] for k in range(3))/L));best=min(best,math.dist(p,[c[k]+v[k]*t for k in range(3)]))
    return best
R=collections.defaultdict(lambda:collections.Counter());last=None;ex=[]
for f in F:
    b=f['b']
    if len(b)<7:continue
    P={k:v[0] for k,v in b.items()}   # x forward, y left, z up
    # across the hips: from the right hip to the left
    h=[P['lfemurYZ'][k]-P['rfemurYZ'][k] for k in range(2)];n=math.hypot(*h);h=[x/n for x in h];fw=(h[1],-h[0])
    side=lambda a:(a[0]*h[0]+a[1]*h[1]);fwd=lambda a:a[0]*fw[0]+a[1]*fw[1]
    r=R[f['p']];r['n']+=1
    sep=side(P['ltalus'])-side(P['rtalus']);f['sep']=sep
    if sep<-1:r['crossed']+=1
    gap=min(seg(P['ltibia'],P['ltalus'],P['rtibia'],P['rtalus']),seg(P['lfemurYZ'],P['ltibia'],P['rtibia'],P['rtalus']),seg(P['ltibia'],P['ltalus'],P['rfemurYZ'],P['rtibia']))
    f['gap']=gap
    if gap<3.6:r['touch']+=1
    wide=math.dist(P['ltalus'][:2],P['rtalus'][:2])
    if wide>34:r['wide']+=1
    bad=''
    if sep<-1:bad+='x'
    if gap<3.6:bad+='t'
    for s in 'lr':
        H,K,A=P[s+'femurYZ'],P[s+'tibia'],P[s+'talus'];d=[A[i]-H[i] for i in range(3)];L=math.dist(A,H);d=[x/L for x in d];k=[K[i]-H[i] for i in range(3)];q=sum(k[i]*d[i] for i in range(3));pole=[k[i]-q*d[i] for i in range(3)];pl=math.hypot(*pole)
        m=b[s+'talus'][1];f[s+'k']=pl
        if pl>2.5:
            a=math.degrees(math.atan2(pole[0]*h[0]+pole[1]*h[1],pole[0]*fw[0]+pole[1]*fw[1]));a=a if s=='l' else -a   # + = outward
            f[s+'a']=a
            if a>60 or a<-35:r['knee']+=1;bad+='k'
    if last and f['t']-last['t']<40 and last.get('P'):
        for s in 'lr':
            # knee and foot jumps against the hips
            for bn in('tibia','talus'):
                j=math.dist([P[s+bn][i]-P['pelvis'][i] for i in range(3)],[last['P'][s+bn][i]-last['P']['pelvis'][i] for i in range(3)])
                if j>(7 if bn=='talus' else 5):r['jump_'+bn]+=1;bad+='j'
    f['P']=P;f['bad']=bad;last=f
K=['n','crossed','touch','knee','wide','jump_tibia','jump_talus'];print('part '+' '.join('%10s'%k for k in K))
T=collections.Counter()
for p in sorted(R):
    print(p.ljust(5)+' '.join('%10d'%R[p][k] for k in K));T.update(R[p])
print('all  '+' '.join('%10d'%T[k] for k in K))
if len(sys.argv)>2:
    w=''
    for f in F:
        if f.get('bad') and (f['p'] in sys.argv[2]):print(f['p'],f['t'],f['n'],f['bad'],'sep %.0f gap %.1f'%(f['sep'],f['gap']),'knee out L %.0f R %.0f'%(f.get('la',0),f.get('ra',0)))
