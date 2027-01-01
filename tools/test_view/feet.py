# feet.py : how far the standing feet move, by state, out of /tmp/game.out
import re,collections,math
R=re.compile(r'#(\d+) (\d+) (\d) (\S+) (\S+) (\S+) v (\S+) own (\d)(\d) down (\d) L (\S+) (\S+) (\S+) R (\S+) (\S+) (\S+) yaw (\S+) (\S+)')
last={};S=collections.defaultdict(list);rows=[]
for l in open('/tmp/game.out',errors='replace'):
    m=R.search(l)
    if not m:continue
    g=m.groups();t=int(g[0]);e=g[1];d=dict(t=t,st=int(g[2]),clip=g[3],f=float(g[4]),rate=float(g[5]),v=float(g[6]),down=int(g[9]),L=(float(g[10]),float(g[11])),R=(float(g[13]),float(g[14])),z=(float(g[12]),float(g[15])),yaw=float(g[16]),view=float(g[17]));rows.append((e,d))
    if e in last:
        p=last[e];dt=(t-p['t'])/1000
        if 0<dt<.2 and p['clip']==d['clip']:
            for k,n in enumerate('LR'):
                if d['down']>>k&1 and p['down']>>k&1:
                    s=math.dist(d[n],p[n]);S[d['clip']].append((s/dt,d['v'],s))
    last[e]=d
print('clip: standing foot moves at (units/s) median, 90 %, while the body moves at')
for c,v in S.items():
    a=sorted(x[0] for x in v);b=sorted(x[1] for x in v);print('  %-8s %4d  %5.0f %5.0f   body %5.0f'%(c,len(v),a[len(a)//2],a[int(len(a)*.9)],b[len(b)//2]))
