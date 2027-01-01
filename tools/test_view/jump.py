import sys,math
ent=int(sys.argv[1]);F=[];cur=None
for l in open('/tmp/game.out',errors='replace'):
    w=l.split()
    if l.startswith('@@'):
        cur=None
        if int(w[2])==ent: cur=(int(w[1]),w[3]+'|'+w[5][5:],{},float(w[6]),float(w[7]));F.append(cur)
    elif l.startswith('@b') and cur and w[1] in('ltalus','rtalus','ltibia','rtibia','pelvis'):
        cur[2][w[1]]=tuple(float(w[2+i]) for i in(3,7,11))
bad=[];low=0;mx=0
for a,b,c in zip(F,F[1:],F[2:]):
    for n in b[2]:
        if not all(n in q[2] for q in(a,b,c)):continue
        t1=(b[0]-a[0]) or 16;t2=(c[0]-b[0]) or 16
        v1=[(b[2][n][i]-a[2][n][i])/t1*16 for i in range(3)];v2=[(c[2][n][i]-b[2][n][i])/t2*16 for i in range(3)]
        j=math.dist(v1,v2);mx=max(mx,j)
        if j>4.5:bad.append((round(j,1),b[0],n,b[1]))
z=[(b[2][n][2],b[0],n,b[1]) for b in F for n in('ltalus','rtalus') if n in b[2]]
print('frames',len(F),'max jerk %.1f'%mx,'n>4.5:',len(bad),'lowest ankle',min(z)[:3] if z else None);print(sorted(bad,reverse=True)[:int(sys.argv[2]) if len(sys.argv)>2 else 6])
