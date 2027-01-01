from post import *
import os
GA=(np.linspace(0,1,256)**.78*255).round().astype(int).tolist()
GP=(np.linspace(0,1,256)**.62*255).round().astype(int).tolist()
raw=lambda k,i:img(k,i).point((GP if k[0]=='p' or 'plag' in k else GA)*3)
def big(k,i):return raw(k,i).resize((W,H),Image.LANCZOS)
RED,GRN=(255,120,105),(120,235,150)
class Out:
    def __init__(s,fn):s.p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','%dx%d'%(W,H),'-r','60','-i','-','-c:v','libx264','-crf','18','-preset','medium','-pix_fmt','yuv420p','-movflags','+faststart',fn],stdin=subprocess.PIPE);s.n=0
    def w(s,im,rep=1):
        b=im.tobytes()
        for _ in range(rep):s.p.stdin.write(b);s.n+=1
    def end(s):s.p.stdin.close();s.p.wait();print(s.n/60,'s')
def card(o,a,b,sec=1.6):
    im=Image.new('RGB',(W,H),(18,20,26));d=ImageDraw.Draw(im);f=Fo(52);d.text(((W-d.textlength(a,font=f))/2,290),a,font=f,fill=(255,255,255));d.text(((W-d.textlength(b,font=FM))/2,365),b,font=FM,fill=(190,196,208));o.w(im,int(sec*60))
def compare(o,l,n,name,shift,slow=None):
    N=max(CAM[l]['n']-shift,CAM[n]['n'])
    def fr(i,sl):
        im=Image.new('RGB',(W,H),(18,20,26));
        for q,(k,j) in enumerate(((l,i+shift),(n,i))):
            a=big(k,j);d=ImageDraw.Draw(a);ruler(d,k,min(max(j,0),CAM[k]['n']-1))
            if sl:cues(d,k,min(max(j,0),CAM[k]['n']-1))
            a=a.resize((1132,637),Image.LANCZOS);im.paste(a.crop((246,0,886,637)),(q*W//2,83))
        d=ImageDraw.Draw(im);d.line([(W//2,0),(W//2,H)],fill=(18,20,26),width=6);title(d,'NOW',name+', simulated from the game code',RED);title(d,'WEIGHT MODE',name+(', half speed' if sl else ''),GRN,x=W//2+34)
        graph(d,[l,n],i,(W//2-170,H-120,W//2+170,H-22),0);return im
    # both speed curves on one clock
    global data;s0=data(l);C[l]=(s0[0],s0[1],s0[2],s0[3][shift:] if shift>=0 else np.r_[np.zeros(-shift),s0[3]],s0[4])
    for i in range(N-20):o.w(fr(i,False))
    if slow:
        for i in range(*slow):o.w(fr(i,True),2)
    C[l]=s0
def play(o,k,name,sub,a=0,b=None,slow=False,notes=(),rep=1):
    b=b or CAM[k]['n']
    for i in range(a,b):
        im=big(k,i);d=ImageDraw.Draw(im);ruler(d,k,i)
        if slow:cues(d,k,i)
        title(d,name,sub+('   half speed' if slow else ''));graph(d,[k],i,(940,46,1244,146),0)
        for t0,t1,t in notes:
            if t0<=i<t1:note(d,t)
        o.w(im,2 if slow else 1)
B1,B2,B3='Brakes: the foot lands well in front of the body','Weight sits back over the heels, trunk leans back','Momentum runs out through chest, arms and cloth'
if __name__=='__main__':
    o=Out(sys.argv[1]);T=sys.argv[2] if len(sys.argv)>2 else 'all'
    card(o,'Weight mode: first look','Movie Duels, preview outside the game. Nothing is installed yet.')
    compare(o,'l_maul','m_run','Darth Maul',12,(118,222));compare(o,'l_plag','p_run','Darth Plagueis',0,(165,275))
    card(o,'Darth Maul','light, aggressive, stops ready to fight',1.3)
    play(o,'m_run','RUN START, RUN, RUN STOP','Maul');play(o,'m_run','RUN STOP','Maul',120,250,True,((131,158,B1),(158,192,B2),(192,250,B3)))
    play(o,'m_sprint','SPRINT STOP','Maul');play(o,'m_sprint','SPRINT STOP','Maul',30,130,True,((39,66,'Two short braking steps, hips drop'),(66,92,'Low skid: legs take the hit, arms balance'),(92,130,'Rises straight into his stance')))
    play(o,'m_walk','WALK STOP','Maul');play(o,'m_pivot','PIVOT, 180 degrees','Maul');play(o,'m_pivot','PIVOT','Maul',36,112,True,((40,66,'Slows down and plants'),(66,112,'Pushes off the planted foot the other way')))
    card(o,'Darth Plagueis','upright, quiet arms, the robe carries the momentum',1.3)
    play(o,'p_run','RUN START, RUN, RUN STOP','Plagueis');play(o,'p_run','RUN STOP','Plagueis',170,300,True,((181,206,B1),(206,248,'The robe swings past him, then falls back'),(248,300,B3)))
    play(o,'p_sprint','SPRINT STOP','Plagueis');play(o,'p_sprint','SPRINT STOP','Plagueis',72,200,True,((82,108,'Turns side on, hips drop'),(108,140,'Low skid: legs take the hit'),(140,200,'Two small steps to get his balance back')))
    play(o,'p_walk','WALK STOP','Plagueis');play(o,'p_pivot','PIVOT, 180 degrees','Plagueis')
    o.end()
