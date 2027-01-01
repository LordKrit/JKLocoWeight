# stance.py out.. : the animations of the game in which he stands, and how the legs are in them
import sys,subprocess,math,collections
for p in sys.argv[1:]:
    F=[];cur=None
    for l in open(p,errors='replace'):
        if l.startswith('@@'):
            w=l.split();cur=None
            if w[2]=='0':cur=(int(w[1]),w[3],w[5],{});F.append(cur)
        elif l.startswith('@b') and cur:
            w=l.split();cur[3][w[1]]=list(map(float,w[2:14]))
    R=collections.OrderedDict();P=lambda m:(m[3],m[7],m[11]);D=math.degrees
    for t,c,n,b in F:
        if c!='-' or not any(k in n for k in('STAND','STANCE','CIN','IDLE','GUARD')) or 'ltalus' not in b:continue
        l,r=P(b['lfemurYZ']),P(b['rfemurYZ']);hy=D(math.atan2(-(l[0]-r[0]),l[1]-r[1]));L,Q=P(b['ltalus']),P(b['rtalus'])
        fy=[D(math.atan2(-b[s+'talus'][1],b[s+'talus'][5])) for s in'lr'];R.setdefault(n,[]).append((hy,*fy,L[1]-Q[1],L[0]-Q[0],b['pelvis'][11],P(b['ltibia'])[1]-P(b['rtibia'])[1]))
    print('==',p)
    for n,x in R.items():
        x=sorted(x)[len(x)//2] if 0 else [sorted(v)[len(v)//2] for v in zip(*x)]
        print('  ',n.ljust(26),'hips %4.0f feet L %4.0f R %4.0f | side %4.1f ahead %5.1f | pelvis %5.1f knees %4.1f'%tuple(x))
