# sole.py run.. : how level the soles of standing feet are in the game (degrees against the foot as it stands in BOTH_STAND1), by animation. Test output with the bones, md_weightDebug 6
import sys,math,collections
D=math.degrees;cl=lambda x:max(-1,min(1,x))
for p in sys.argv[1:]:
    F=[];cur=None
    for l in open(p,errors='replace'):
        if l.startswith('@@'):
            w=l.split();cur=None
            if w[2]=='0':cur=(w[5] if w[3]=='-' else '*'+w[3],{});F.append(cur)
        elif l.startswith('@b') and cur:
            w=l.split();
            if w[1] in('ltalus','rtalus'):cur[1][w[1][0]]=list(map(float,w[2:14]))
    # foot axis x (toes) and side z of the bolt: measured against the middle value of the standing animations
    R=collections.OrderedDict();V=lambda m,c:(m[c],m[4+c],m[8+c])
    low={s:sorted(b[s][11] for _,b in F if s in b)[len(F)//4] for s in'lr'}
    for n,b in F:
        for s in'lr':
            if s in b and b[s][11]<low[s]+.6:R.setdefault(n,{}).setdefault(s,[]).append([D(math.asin(cl(-V(b[s],c)[2]))) for c in range(3)])
    print('==',p)
    for n,x in R.items():
        o='  '+n.ljust(24)
        for s in'lr':
            v=x.get(s,[])
            if v:
                for c in range(3):
                    w=sorted(a[c] for a in v);o+=' %6.1f(%5.1f..%5.1f)'%(w[len(w)//2],w[0],w[-1])
                o+=' |'
        print(o)
