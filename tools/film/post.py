# puts the film together: ruler, speed curve, visual cues, titles
import cv2,json,numpy as np,subprocess,sys
sys.path.insert(0,'.')
from strip import load,feet
from PIL import Image,ImageDraw,ImageFont
CAM=json.load(open('cams.json'));W,H=1280,720
Fo=lambda s,b=True:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf'%('-Bold' if b else ''),s)
FT,FM,FS=Fo(34),Fo(20),Fo(16,False)
C={}
def data(k):
    if k in C:return C[k]
    J,c,q=load(k.replace('_','/',1)+'.clip');h=J[:,1];v=np.gradient(h[:,:2],axis=0)*60;s=np.hypot(v[:,0],v[:,1]);g=np.exp(-.5*(np.arange(-12,13)/4.)**2);g/=g.sum();s=np.convolve(np.pad(s,12,'edge'),g,'valid')
    B=[feet(q,J,b,(0,-4.6,-4.0)) for b in(6,10)];C[k]=(J,c,q,s,B);return C[k]
def w2(k,p):   # model space -> world
    m=CAM[k];return np.array([-p[1]+m['x0'],p[0]+m['lane'],p[2]+24])
def pr(k,i,P):
    e=np.array(CAM[k]['cam'][i][:3]);t=np.array(CAM[k]['cam'][i][3:6]);fov=CAM[k]['cam'][i][6];f=t-e;f/=np.linalg.norm(f);r=np.cross(f,[0,0,1]);r/=np.linalg.norm(r);u=np.cross(r,f);d=np.array(P)-e;z=d@f;fx=W/2/np.tan(np.radians(fov/2));return (W/2+d@r/z*fx,H/2-d@u/z*fx)
MASS={1:.45,13:.3,15:.09,5:.06,9:.06,40:.02,27:.02}
def com(k,i):
    J=data(k)[0][i];return sum(J[b]*m for b,m in MASS.items())
def ruler(d,k,i):
    m=CAM[k];cx=m['cam'][i][3];y=m['cam'][i][4]-52;n0=int((cx-m['x0']-170)//36);
    a=pr(k,i,(cx-190,y,0));b=pr(k,i,(cx+190,y,0));d.line([a,b],fill=(70,75,85),width=2)
    for n in range(n0,n0+11):
        x=m['x0']+n*36;p=pr(k,i,(x,y,0));o=pr(k,i,(x,y-7,0));d.line([p,o],fill=(70,75,85),width=3)
        if n%2==0 and -20<p[0]<W+20:d.text((o[0]-10,o[1]+3),'%d m'%abs(n),font=FS,fill=(70,75,85))
def cues(d,k,i,full=True):
    J,c,q,s,B=data(k)
    for f,col in((0,(20,120,255)),(1,(255,120,20))):
        # places where the sole stood a moment ago
        for t in range(max(0,i-150),i+1):
            if c[t,f] and (t==i or (t%4==0 and not c[min(t+1,len(c)-1),f]) or not c[min(t+1,len(c)-1),f]):
                p=pr(k,i,w2(k,B[f][t]));on=t==i;r=15 if on else 9;d.ellipse([p[0]-r,p[1]-r*.38,p[0]+r,p[1]+r*.38],outline=col,width=5 if on else 2)
    g=com(k,i);p=pr(k,i,w2(k,g));b=pr(k,i,w2(k,(g[0],g[1],-24)));d.line([p,b],fill=(255,225,0),width=3);d.ellipse([p[0]-7,p[1]-7,p[0]+7,p[1]+7],fill=(255,225,0),outline=(40,40,40));d.line([b[0]-14,b[1],b[0]+14,b[1]],fill=(255,225,0),width=4)
def graph(d,ks,i,box,labels,top=260):
    x0,y0,x1,y1=box;d.rounded_rectangle([x0-10,y0-26,x1+10,y1+8],8,fill=(18,20,26));d.text((x0,y0-23),'Speed',font=FS,fill=(200,205,215));n=max(len(data(k)[3]) for k in ks)
    for k,col in zip(ks,((255,95,80),(110,230,140))[2-len(ks):]):
        s=data(k)[3];P=[(x0+(x1-x0)*t/n,y1-(y1-y0)*min(1,s[t]/top)) for t in range(0,len(s),2)];d.line(P,fill=tuple(int(v*.45) for v in col),width=2);e=max(1,min(i,len(s)-1)//2);d.line(P[:e+1],fill=col,width=4)
        t=min(i,len(s)-1);p=(x0+(x1-x0)*t/n,y1-(y1-y0)*min(1,s[t]/top));d.ellipse([p[0]-5,p[1]-5,p[0]+5,p[1]+5],fill=col)
def img(k,i):
    n=CAM[k]['n'];return Image.open('/tmp/ff/fr_%s_%04d.jpg'%(k,min(max(i,0),n-1))).convert('RGB')
def title(d,a,b,col=(255,255,255),x=34,y=24):
    w=max(d.textlength(a,font=FT),d.textlength(b,font=FM));d.rounded_rectangle([x-12,y-8,x+w+14,y+70],8,fill=(18,20,26));d.text((x,y),a,font=FT,fill=col);d.text((x,y+42),b,font=FM,fill=(205,210,220))
def note(d,t,y=640,col=(255,225,0)):
    w=d.textlength(t,font=FM);d.rounded_rectangle([W/2-w/2-16,y-8,W/2+w/2+16,y+32],8,fill=(18,20,26));d.text((W/2-w/2,y),t,font=FM,fill=col)
