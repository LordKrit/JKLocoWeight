# foot.py file : by animation: hips and feet turned from the front (degrees, + = left), knee against foot, pitch of the sole, wide
import sys,math,collections
sys.argv+=['']
F=[];cur=None;part='-'
for l in open(sys.argv[1],errors='replace'):
    if l.startswith('=='):part=l[2:].strip()[:1]
    elif l.startswith('@@'):
        w=l.split();cur=None
        if w[2]=='0':cur=dict(t=int(w[1]),n=w[5] if w[3]=='-' else '*'+w[3],p=part,b={});F.append(cur)
    elif l.startswith('@b') and cur is not None:
        w=l.split();cur['b'][w[1]]=list(map(float,w[2:14]))
D=math.degrees;wr=lambda a:(a+180)%360-180
pos=lambda m:(m[3],m[7],m[11])
R=collections.OrderedDict()
for f in F:
    b=f['b']
    if 'ltalus' not in b:continue
    l,r=pos(b['lfemurYZ']),pos(b['rfemurYZ']);hy=D(math.atan2(-(l[0]-r[0]),l[1]-r[1]))
    x=R.setdefault((f['p'],f['n']),[]);o=[hy]
    for s in 'lr':
        m=b[s+'talus'];fy=D(math.atan2(-m[1],m[5]));o.append(fy)
        H,K,A=pos(b[s+'femurYZ']),pos(b[s+'tibia']),pos(m);d=[A[i]-H[i] for i in range(3)];L=math.dist(A,H);d=[q/L for q in d];k=[K[i]-H[i] for i in range(3)];q=sum(k[i]*d[i] for i in range(3));po=[k[i]-q*d[i] for i in range(3)];pl=math.hypot(*po)
        # foot axis made level to the leg, angle between it and the way the knee points
        fw=(m[0],m[4],m[8]);q=sum(fw[i]*d[i] for i in range(3));fw=[fw[i]-q*d[i] for i in range(3)]
        tw=D(math.acos(max(-1,min(1,sum(fw[i]*po[i] for i in range(3))/(pl*math.hypot(*fw)+1e-6))))) if pl>1.5 else 0
        o+=[tw,D(math.asin(max(-1,min(1,-m[8]))))-39,pos(m)[2]]
    o.append(math.dist(pos(b['ltalus'])[:2],pos(b['rtalus'])[:2]));o.append(f['t']);x.append(o)
if sys.argv[2]:
    for (p,n),x in R.items():
        if n==sys.argv[2] or p==sys.argv[2]:
            for o in x:print(p,n.ljust(18),int(o[10]),'hips %4.0f | L yaw %4.0f twist %3.0f pitch %4.0f h %4.1f | R yaw %4.0f twist %3.0f pitch %4.0f h %4.1f | wide %3.0f'%tuple(o[:10]))
else:
    print('p clip'.ljust(34),'n   hips       L yaw        R yaw     twistL twistR  wide')
    for (p,n),x in R.items():
        mm=lambda i:(min(o[i] for o in x),max(o[i] for o in x))
        print(p,n.ljust(32),'%3d %4.0f..%-4.0f %4.0f..%-4.0f %4.0f..%-4.0f  %3.0f    %3.0f   %3.0f'%(len(x),*mm(0),*mm(1),*mm(5),mm(2)[1],mm(6)[1],mm(9)[1]))
