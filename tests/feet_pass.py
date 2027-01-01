# pass.py run [list] : every drawn frame: sole against a flat foot, parts of it in the floor or over it, slides while it stands, sudden jumps, leg stretched; the game's numbers stand in the run with weight 0
import sys,math,collections
import numpy as np
D=math.degrees;cl=lambda x:max(-1,min(1,x))
def read(p):
    F=[];cur=None;part='-';Y={}
    for l in open(p,errors='replace'):
        if l.startswith('#') and ' yaw ' in l:
            w=l.split()
            if w[1]=='0':Y[int(w[0][1:])]=float(w[w.index('yaw')+1])
        elif l.startswith('=='):part=l[2:].strip()[:1]
        elif l.startswith('@@'):
            w=l.split();cur=None
            if w[2]=='0':cur=dict(t=int(w[1]),n=w[5][5:] if w[3]=='-' else '*'+w[3],o=(float(w[6]),float(w[7])),p=part,b={});F.append(cur)
        elif l.startswith('@b') and cur is not None:
            w=l.split();cur['b'][w[1]]=np.array(list(map(float,w[2:14]))).reshape(3,4)
    y=0
    for f in F:y=Y.get(f['t'],y);f['y']=math.radians(y)
    return [f for f in F if 'ltalus' in f['b']]
def level(F):
    # the foot bolt of a flat foot, yaw taken out: from the quiet stand
    r={}
    for s in 'lr':
        m=[f for f in F if 'STAND1'==f['n'] or 'MD_CIN_1'==f['n']];m=m[len(m)//2];R=m['b'][s+'talus'][:,:3];a=-math.atan2(R[1,0],R[0,0]);c,n=math.cos(a),math.sin(a);r[s]=(np.array([[c,-n,0],[n,c,0],[0,0,1]])@R,m['b'][s+'talus'][2,3])
    return r
if __name__=='__main__':
    F=read(sys.argv[1]);import os;L=level(read('/tmp/q50.out') if os.path.exists('/tmp/q50.out') and 'gr' not in sys.argv[1] else F)
    want=sys.argv[2] if len(sys.argv)>2 else None;T=collections.OrderedDict();last=None
    print('floor: ankle of a flat foot %.1f'%L['l'][1])
    for f in F:
        x=T.setdefault((f['p'],f['n']),collections.defaultdict(list));pel=f['b']['pelvis'][:,3]
        for s in 'lr':
            m=f['b'][s+'talus'];lev=m[:,:3]@L[s][0].T    # = turn of the foot against a flat one that looks forward (x)
            h=L[s][1]+24 if L[s][1]<0 else L[s][1];h=4.2 if h<5.5 else 7.3
            fl=L[s][1]-h;pt=[lev@np.array(v)+m[:,3] for v in((-2.0,1.8,-h),(-2.0,-1.8,-h),(6.0,2,-h),(6.0,-2,-h),(8.2,0,-h+.2))];low=min(q[2] for q in pt)-fl
            ball=lev@np.array((6.0,0,-h))+m[:,3];c,n=math.cos(f['y']),math.sin(f['y']);w=(ball[0]*c-ball[1]*n+f['o'][0],ball[0]*n+ball[1]*c+f['o'][1])
            roll=D(math.asin(cl(lev[2,1])));pit=D(math.asin(cl(lev[2,0])))
            down=low<.6 and abs(pit)<12
            H=f['b'][s+'femurYZ'][:,3];K=f['b'][s+'tibia'][:,3];A=m[:,3];st=np.linalg.norm(A-H)/(np.linalg.norm(K-H)+np.linalg.norm(A-K))
            r=dict(low=low,st=st);bad=''
            if down:r['roll']=abs(roll);r['toe']=pit
            if last and f['t']-last['t']<40 and s in last:
                q=last[s];dt=(f['t']-last['t'])/1000
                if down and q['down']:r['slide']=math.hypot(w[0]-q['w'][0],w[1]-q['w'][1])/dt
                a=np.linalg.norm((lev@q['lev'].T-np.eye(3)));r['spin']=D(2*math.asin(cl(a/2/math.sqrt(2))))/dt
                v=(A-pel-q['rel'])/dt
                if 'v' in q:r['acc']=np.linalg.norm(v-q['v'])/dt/1000
                f[s]=dict(down=down,w=w,lev=lev,rel=A-pel,v=v)
            else:f[s]=dict(down=down,w=w,lev=lev,rel=A-pel)
            for k,v in r.items():x[k].append(v)
            if want and (want==f['n'] or want==f['p']):print(f['t'],f['n'].ljust(18),s,'low %5.2f roll %5.1f toe %5.1f %s slide %4.0f spin %5.0f acc %5.1f stretch %.3f'%(low,roll,pit,'DOWN' if down else '    ',r.get('slide',0),r.get('spin',0),r.get('acc',0),st))
        last=f
    if not want:
        print('p clip'.ljust(26),'  n | sole roll max | toe min max | deepest | slide p50 p90 | spin max deg/s | acc max | stretch max')
        for (p,n),x in T.items():
            g=lambda k,q:np.percentile(x[k],q) if x[k] else 0
            print(p,n.ljust(24),'%3d | %5.1f | %5.1f %5.1f | %5.2f | %4.0f %4.0f | %5.0f | %5.1f | %.3f'%(len(x['low'])//2,g('roll',100),g('toe',0),g('toe',100),g('low',0),g('slide',50),g('slide',90),g('spin',100),g('acc',100),g('st',100)))
