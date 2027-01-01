# pop.py runs : the biggest changes of speed of a drawn foot against his own body in our clips (units a frame), from the layer's own numbers
import sys,math
for p in sys.argv[1:]:
    P={};E=[];clip={}
    for l in open(p,errors='replace'):
        if l.startswith('@@'):
            w=l.split()
            if w[2]=='0':clip[int(w[1])]=w[3]+' '+w[4]
        if not l.startswith('~c '):continue
        w=l.split();t=int(w[1]);k=int(w[2]);f=(float(w[16])+float(w[8])-float(w[19]),float(w[17])+float(w[9])-float(w[20]))
        q=P.setdefault(k,[])
        if q and t-q[-1][0]>40:q.clear()
        q.append((t,f,l))
        if len(q)>=3:
            a,b,c=q[-3][1],q[-2][1],q[-1][1];E.append((math.hypot(c[0]-2*b[0]+a[0],c[1]-2*b[1]+a[1]),t,k,l.strip()[:95]))
    E.sort(reverse=True);print(p)
    for e in E[:7]:print('  %.1f'%e[0],clip.get(e[1],'?'),e[3])
