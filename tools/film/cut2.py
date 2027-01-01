# film and cue sheets of the whole cast.   cut2.py film out.mp4 who who ...   |   cut2.py sheet outdir who ...
import post;from post import *
import subprocess,sys,os
B=json.load(open('cams.json'))
post.CAM.clear();post.CAM.update(B);CAM=post.CAM
NAME={'obi':'Obi-Wan Kenobi','ani':'Anakin Skywalker','mace':'Mace Windu','vader':'Darth Vader','sid1':'Darth Sidious, Episode I','sid3':'Darth Sidious, Episode III','yoda':'Yoda','maul':'Darth Maul','plag':'Darth Plagueis'}
HOW={'obi':'light and exact, brakes early, steps into his Soresu opening','ani':'upright and planted, brakes hard on the heels','mace':'calm and balanced, no wasted step','vader':'never runs: a fast, heavy walk in long steps, saber arm still','sid1':'glides: still shoulders, low feet, folded hands','sid3':'hunched and fast, drops low, blade over the shoulder','yoda':'old and slow on foot, quick once he runs','maul':'low and aggressive, always side on','plag':'upright, quiet arms, the robe carries the momentum'}
TT={'run':'RUN START, RUN, RUN STOP','sprint':'SPRINT STOP','walk':'WALK STOP','pivot':'PIVOT, 180 degrees','leap':'RUNNING JUMP','jump':'JUMP','spot':'TURN: SPOTS AN ENEMY','face':'TURN: FACES THE PLAYER','crouch':'CROUCH'}
ORDER=['run','sprint','walk','pivot','face','spot','crouch','jump','leap']
GAM={'obi':.9,'ani':.68,'mace':.8,'vader':.66,'sid1':.6,'sid3':.58,'yoda':.8,'maul':.78,'plag':.62}
LUT={k:[int(round((v/255)**g*255)) for v in range(256)]*3 for k,g in GAM.items()}
def data2(k):
    if k in C:return C[k]
    J,c,q=load(k.replace('_','/',1)+'.clip');sc=CAM[k]['sc'];h=J[:,1]*sc;v=np.gradient(h[:,:2],axis=0)*60;s=np.hypot(v[:,0],v[:,1]);g=np.exp(-.5*(np.arange(-12,13)/4.)**2);g/=g.sum();s=np.convolve(np.pad(s,12,'edge'),g,'valid');F=[feet(q,J,b,(0,-4.6,-4.0)) for b in(6,10)];C[k]=(J,c,q,s,F);return C[k]
post.data=data2;data=data2
def w22(k,p):m=CAM[k];s=m['sc'];return np.array([-p[1]*s+m['x0'],p[0]*s+m['lane'],(p[2]+24)*s])
post.w2=w22
def ruler2(d,k,i):
    m=CAM[k];cd=m['cd'];cx=m['cam'][i][3];y=m['cam'][i][4]-52*cd;n0=int((cx-m['x0']-170*cd)//36);a=pr(k,i,(cx-190*cd,y,0));b=pr(k,i,(cx+190*cd,y,0));d.line([a,b],fill=(70,75,85),width=2)
    for n in range(n0,n0+12):
        x=m['x0']+n*36;p=pr(k,i,(x,y,0));o=pr(k,i,(x,y-7*cd,0))
        if not -20<p[0]<W+20:continue
        d.line([p,o],fill=(70,75,85),width=3)
        if n%2==0:d.text((o[0]-10,o[1]+3),'%d m'%abs(n),font=FS,fill=(70,75,85))
TV={'run':'FAST WALK: START, PACE, STOP','sprint':'FULL PACE, HARD STOP','leap':'JUMP OUT OF THE WALK','pivot':'TURNS ROUND, 180 degrees'}
def tt(w,mv):return TV.get(mv,TT[mv]) if w=='vader' else TT[mv]
def pic(k,i):
    n=CAM[k]['n'];i=min(max(i,0),n-1);st=CAM[k]['st'];i-=i%st
    f='/tmp/ff/fr_%s_%04d.jpg'%(k,i);return Image.open(f).convert('RGB').point(LUT[k.split('_')[0]]).resize((W,H),Image.LANCZOS)
class Out:
    def __init__(s,fn):s.p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','%dx%d'%(W,H),'-r','60','-i','-','-c:v','libx264','-crf','20','-preset','medium','-pix_fmt','yuv420p','-movflags','+faststart',fn],stdin=subprocess.PIPE);s.n=0
    def w(s,im,rep=1):
        b=im.tobytes()
        for _ in range(rep):s.p.stdin.write(b);s.n+=1
    def end(s):s.p.stdin.close();s.p.wait()
def card(o,a,b,sec=1.5):
    im=Image.new('RGB',(W,H),(18,20,26));d=ImageDraw.Draw(im);f=Fo(50);d.text(((W-d.textlength(a,font=f))/2,290),a,font=f,fill=(255,255,255));d.text(((W-d.textlength(b,font=FM))/2,365),b,font=FM,fill=(190,196,208));o.w(im,int(sec*60))
# moments of a move, read from the motion itself
def stop(k):
    J,c,q,s,_=data(k);m=s[10:].max();n=len(s);run=np.where(s>.9*m)[0].max();still=run+np.where(s[run:]<.12*m)[0][0];return run,still
def air(k):
    c=data(k)[1];a=np.where((c[:,0]==0)&(c[:,1]==0))[0];g=np.split(a,np.where(np.diff(a)>1)[0]+1);g=max(g,key=len);return g[0],g[-1]
def notes(k):
    w,mv=k.split('_');n=CAM[k]['n'];J,c,q,s,_=data(k)
    if mv in('run','sprint'):
        a,b=stop(k);m=(a+b)//2;lo=a+np.argmin(J[a:b+12,1,2]);guard=w not in('sid1','plag')
        return max(0,a-12),min(n,b+55),[(a-12,m,'Brakes: the foot lands in front of the body'),(m,b,'Hips drop, the legs take the weight'),(b,b+55,'Arms and cloth swing past him, then he steps into his guard' if guard else 'The robe swings past him, then falls back')]
    if mv=='spot':
        fw=np.array([np.arctan2(*(np.array([r[0],-r[1]]))) for r in headdir(q)]);d=np.abs(np.degrees(np.unwrap(fw)));d=np.abs(d-d[20]);a=np.where(d>6)[0][0];y=J[:,3]-J[:,7];y=np.degrees(np.unwrap(np.arctan2(y[:,1],y[:,0])));y=np.abs(y-y[20]);h=np.where(y>12)[0][0];e=np.where(y>.93*y.max())[0][0];return max(0,a-10),min(n,e+36),[(a-10,h,'Eyes and head first'),(h,(h+e)//2+4,'Chest and hips follow'),((h+e)//2+4,e+36,'The feet step round last, into the guard')]
    if mv in('jump','leap'):
        a,b=air(k);return max(0,a-(34 if mv=='jump' else 22)),min(n,b+46),[(0,a,'Loads the legs before he leaves the floor' if mv=='jump' else 'Last step pushes off'),(a,b,'In the air: arms and cloth lag behind'),(b,b+46,'Landing: knees and hips take the weight')]
    return None
def headdir(q):
    w,v=q[:,15,:1],q[:,15,1:];a=np.broadcast_to(np.array([0,-1,0.]),v.shape);u=2*np.cross(v,a);return a+w*u+np.cross(v,u)
def frame(k,i,name,sub,slow=False,nt=None):
    im=pic(k,i);d=ImageDraw.Draw(im);ruler2(d,k,i)
    if slow:cues(d,k,i)
    title(d,name,sub+('   half speed' if slow else ''));mv=k.split('_')[1]
    if mv in('run','sprint','walk','pivot','leap'):graph(d,[k],i,(940,46,1244,146),0,top=260*(1 if CAM[k]['sc']>.6 else .45))
    if nt:
        for a,b,t in nt:
            if a<=i<b:note(d,t)
    return im
def film(out,who):
    o=Out(out);marks=[]
    for w in who:
        marks.append((o.n/60,NAME[w]));card(o,NAME[w],HOW[w])
        for mv in ORDER:
            k=w+'_'+mv
            for i in range(CAM[k]['n']):o.w(frame(k,i,tt(w,mv),NAME[w]))
            s=notes(k) if mv in('run','sprint','spot','jump') else None
            if s:
                for i in range(s[0],s[1]):o.w(frame(k,i,tt(w,mv) if mv!='run' else 'FAST WALK, STOP' if w=='vader' else 'RUN STOP',NAME[w],True,s[2]),2)
    o.end();print(out,'%.1f s'%(o.n/60),' | '.join('%d:%02d %s'%(t//60,t%60,n) for t,n in marks))
def poses(k):
    mv=k.split('_')[1];n=CAM[k]['n'];J,c,q,s,_=data(k)
    if mv=='run':a,b=stop(k);st=np.where(s>20*CAM[k]['sc'])[0][0];return [st,(st+a)//2,a+4,(a+b)//2+2,b+44]
    if mv=='sprint':a,b=stop(k);return [a-22,a+4,(a*2+b)//3+3,(a+2*b)//3,b+44]
    if mv=='walk':a,b=stop(k);return [int(n*.3),a-20,a+6,(a+b)//2+6,min(n-1,b+30)]
    if mv=='pivot':
        y=J[:,3]-J[:,7];y=np.degrees(np.unwrap(np.arctan2(y[:,1],y[:,0])));y=np.abs(y-y[5])[:240 if k[:5]=='vader' else 130];f=lambda v:np.where(y>v)[0][0];return [max(0,f(15)-14),f(25),f(80),f(140),f(165)+10]
    if mv in('face','spot'):
        y=J[:,3]-J[:,7];y=np.degrees(np.unwrap(np.arctan2(y[:,1],y[:,0])));y=np.abs(y-y[10]);m=y.max();f=lambda v:np.where(y>v*m)[0][0];return [max(0,f(.05)-16),f(.07),f(.4),f(.8),min(n-1,f(.97)+35)]
    if mv=='crouch':z=J[:,1,2];lo=np.where(z<z[:200].min()+2.5)[0];return [10,(10+lo[0])//2+4,lo[0]+20,n//2,n-20]
    a,b=air(k);return [max(0,a-22),a-4,(a+b)//2,b+7,min(n-1,b+60)]
def sheets(out,who):
    cw,ch,hd=340,300,30
    for w in who:
        S=Image.new('RGB',(cw*5+180,ch*9+70),(18,20,26));d=ImageDraw.Draw(S);d.text((16,10),NAME[w],font=Fo(32),fill=(255,255,255));d.text((30+d.textlength(NAME[w],font=Fo(32)),22),HOW[w],font=FM,fill=(190,196,208))
        for r,mv in enumerate(ORDER):
            k=w+'_'+mv;y=70+r*ch
            for n,t in enumerate(tt(w,mv).replace(': ',':|').replace(', ',',|').split('|')):
                d.text((10,y+20+n*26),t,font=Fo(15),fill=(120,235,150))
            P=poses(k)
            for i,f in enumerate(P):
                f=int(min(max(f,0),CAM[k]['n']-1));a=pic(k,f);cues(ImageDraw.Draw(a),k,f);a=a.crop((245,42,1015,720)).resize((cw-4,ch-4),Image.LANCZOS);S.paste(a,(180+i*cw,y));d.text((188+i*cw,y+ch-28),'%.2f s'%((f-P[0])/60),font=FS,fill=(255,255,255))
        S.save(out+'/%s.jpg'%NAME[w].replace(', ',' '),quality=90)
if __name__=='__main__':
    (film if sys.argv[1]=='film' else sheets)(sys.argv[2],sys.argv[3:])
