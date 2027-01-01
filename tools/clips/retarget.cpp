// CMU motion capture (bvh, 120 Hz) -> _humanoid, travel and foot plants kept.   retarget gla stand_frame in.bvh out.clip [first last] [mirror]
#include "clip.h"
#include <fstream>
#include <sstream>
struct Bvh{std::vector<std::string>n;std::vector<int>par,ch;std::vector<V>off;std::vector<std::vector<double>>fr;
 bool load(const char*f){std::ifstream i(f);if(!i)return false;std::string t;std::vector<int>st;while(i>>t){if(t=="ROOT"||t=="JOINT"||t=="End"){std::string a;i>>a;par.push_back(st.empty()?-1:st.back());n.push_back(t=="End"?n[st.back()]+"_End":a);st.push_back(n.size()-1);off.push_back({});ch.push_back(0);}else if(t=="OFFSET"){V&o=off[st.back()];i>>o.x>>o.y>>o.z;}else if(t=="CHANNELS"){i>>ch[st.back()];std::string l;std::getline(i,l);}else if(t=="}")st.pop_back();else if(t=="MOTION")break;}
  std::string l;while(std::getline(i,l))if(l.find("Frame Time")!=l.npos)break;while(std::getline(i,l)){std::istringstream s(l);std::vector<double>v;double x;while(s>>x)v.push_back(x);if(v.size()>10)fr.push_back(v);}return true;}
 int I(const char*a)const{for(size_t k=0;k<n.size();k++)if(n[k]==a)return k;fprintf(stderr,"bvh: no %s\n",a);exit(1);}
 void fk(const std::vector<double>&d,std::vector<Q>&q,std::vector<V>&p)const{q.assign(n.size(),{});p.assign(n.size(),{});int c=0;for(size_t j=0;j<n.size();j++){Q l;V o=off[j];if(ch[j]==6){o={d[c],d[c+1],d[c+2]};c+=3;}if(ch[j]){l=ax({0,0,1},d[c]*DEG)*ax({0,1,0},d[c+1]*DEG)*ax({1,0,0},d[c+2]*DEG);c+=3;}if(par[j]<0){q[j]=l;p[j]=o;}else{q[j]=nq(q[par[j]]*l);p[j]=p[par[j]]+q[par[j]]*o;}}}};
static std::vector<double> gs(const std::vector<double>&x,double s){int r=ceil(s*3),n=x.size();std::vector<double>o(n);for(int i=0;i<n;i++){double a=0,w=0;for(int k=-r;k<=r;k++){int j=i+k;double v;if(j<0)v=2*x[0]-x[std::min(n-1,-j)];else if(j>=n)v=2*x[n-1]-x[std::max(0,2*(n-1)-j)];else v=x[j];double g=exp(-.5*k*k/s/s);a+=g*v;w+=g;}o[i]=a/w;}return o;}
static void gv(std::vector<V>&v,double s){std::vector<double>a[3];for(auto&p:v){a[0].push_back(p.x);a[1].push_back(p.y);a[2].push_back(p.z);}for(auto&b:a)b=gs(b,s);for(size_t i=0;i<v.size();i++)v[i]={a[0][i],a[1][i],a[2][i]};}
static void gq(std::vector<Q>&q,double s){for(size_t i=1;i<q.size();i++){Q&a=q[i-1],&b=q[i];if(a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z<0)b={-b.w,-b.x,-b.y,-b.z};}std::vector<double>c[4];for(auto&a:q){c[0].push_back(a.w);c[1].push_back(a.x);c[2].push_back(a.y);c[3].push_back(a.z);}for(auto&b:c)b=gs(b,s);for(size_t i=0;i<q.size();i++)q[i]=nq({c[0][i],c[1][i],c[2][i],c[3][i]});}
int main(int ac,char**av){Rig R;if(ac<5||!R.load(av[1]))return 1;Bvh B;if(!B.load(av[3]))return 2;std::vector<X>stand;R.g.pose(atoi(av[2]),stand);
 int a0=ac>6?atoi(av[5]):0,a1=ac>6?atoi(av[6]):(int)B.fr.size()-1;bool mir=ac>7;a1=std::min(a1,(int)B.fr.size()-1);
 const Q C=bas({0,-1,0},{0,0,1},{1,0,0})*Q{};   // placeholder, replaced below
 // bvh: x left, y up, z forward -> ours: x left, y back, z up
 auto cv=[](V v){return V{v.x,-v.z,v.y};};Q K=ax({1,0,0},PI/2);(void)C;   // y->z, z->-y
 std::vector<Q>tq;std::vector<V>tp;B.fk(B.fr[0],tq,tp);const double S=5.6444;
 struct Src{const char*n;int b;};int nj=B.n.size(),N=a1-a0+1;std::vector<std::vector<Q>>D(nj,std::vector<Q>(N));std::vector<std::vector<V>>P(nj,std::vector<V>(N));
 for(int i=0;i<N;i++){std::vector<Q>q;std::vector<V>p;B.fk(B.fr[1+std::min(a0+i,(int)B.fr.size()-2)],q,p);for(int j=0;j<nj;j++){D[j][i]=nq(K*(q[j]*inv(tq[j]))*inv(K));P[j][i]=cv(p[j])*S;}}
 auto I=[&](const char*n){return B.I(n);};
 if(mir){for(int j=0;j<nj;j++){std::string n=B.n[j];int o=j;if(n.rfind("Left",0)==0)o=I(("Right"+n.substr(4)).c_str());else if(n=="LHipJoint")o=I("RHipJoint");else continue;std::swap(D[j],D[o]);std::swap(P[j],P[o]);}
  for(int j=0;j<nj;j++)for(int i=0;i<N;i++){Q&q=D[j][i];q={q.w,q.x,-q.y,-q.z};P[j][i].x*=-1;}}
 // some takes lose a foot marker in the swing: the foot turns over for a few frames. Replaced by the turn of the ankle before and after
 for(int s=0;s<2;s++){int leg=I(s?"RightLeg":"LeftLeg"),ft=I(s?"RightFoot":"LeftFoot");std::vector<Q>l(N);std::vector<char>bad(N,0);int nb=0;for(int i=0;i<N;i++){l[i]=nq(inv(D[leg][i])*D[ft][i]);if(len(qrv(l[i]))>58*DEG)for(int k=-5;k<=5;k++)if(i+k>=0&&i+k<N)bad[i+k]=1;}
  for(int i=0;i<N;i++)if(bad[i]){int j=i;while(j<N&&bad[j])j++;Q a=i?l[i-1]:j<N?l[j]:Q{},b=j<N?l[j]:a;for(int k=i;k<j;k++){l[k]=slerp(a,b,ss((k-i+1)/(double)(j-i+1)));D[ft][k]=nq(D[leg][k]*l[k]);nb++;}i=j;}if(nb)fprintf(stderr,"foot %d repaired in %d frames ",s,nb);}
 for(int j=0;j<nj;j++){const std::string&n=B.n[j];double s=n.find("Hand")!=n.npos?3.5:n.find("Foot")!=n.npos||n.find("Toe")!=n.npos||n.find("Leg")!=n.npos?2:3;gq(D[j],s);gv(P[j],s);}
 int hl=I("LeftUpLeg"),hr=I("RightUpLeg"),al=I("LeftFoot"),ar=I("RightFoot"),kl=I("LeftLeg"),tl=I("LeftToeBase"),tr=I("RightToeBase"),el=I("LeftToeBase_End");
 double sl=len(P[hl][0]-P[kl][0])+len(P[kl][0]-P[al][0]),k=(R.fem+R.tib)/sl;
 std::vector<double>za,zt;for(int i=0;i<N;i++){za.push_back(std::min(P[al][i].z,P[ar][i].z));zt.push_back(std::min(P[tl][i].z,P[tr][i].z));}auto srt=za;std::sort(srt.begin(),srt.end());double zA=srt[N/8];srt=zt;std::sort(srt.begin(),srt.end());double zT=srt[N/8];
 // travel starts along -y
 V d=P[hl][std::min(N-1,60)]+P[hr][std::min(N-1,60)]-P[hl][0]-P[hr][0];for(int i=60;hypot(d.x,d.y)<80&&i<N;i++)d=P[hl][i]+P[hr][i]-P[hl][0]-P[hr][0];double yaw=-PI/2-atan2(d.y,d.x);Q Y=ax({0,0,1},yaw);V o0=(P[hl][0]+P[hr][0])*.5;
 auto sp=[&](V v){V w=Y*V{v.x-o0.x,v.y-o0.y,0};return V{w.x*k,w.y*k,FLOOR+ANK+(v.z-zA)*k};};
 // T pose limb directions of the capture against the bind pose of the target
 auto Td=[&](const char*a,const char*b){V v=cv(tp[I(b)]-tp[I(a)]);return v;};
 struct L{int b;const char*j,*j2;int c;};const L lim[]={{LF,"LeftUpLeg","LeftLeg",LT},{LT,"LeftLeg","LeftFoot",LA},{RF,"RightUpLeg","RightLeg",RT},{RT,"RightLeg","RightFoot",RA},{LH,"LeftArm","LeftForeArm",LR},{LR,"LeftForeArm","LeftHand",LHA},{RH,"RightArm","RightForeArm",RR},{RR,"RightForeArm","RightHand",RHA}};
 std::map<int,Q>A;std::map<int,int>src;for(auto&l:lim){A[l.b]=arc(R.p[l.c]-R.p[l.b],Td(l.j,l.j2));src[l.b]=I(l.j);}A[LHA]=A[LR];A[RHA]=A[RR];src[LHA]=I("LeftHand");src[RHA]=I("RightHand");src[LA]=al;src[RA]=ar;A[LA]=A[RA]={};
 int sHip=I("Hips"),sS=I("Spine"),sS1=I("Spine1"),sN=I("Neck1"),sH=I("Head"),sCl=I("LeftShoulder"),sCr=I("RightShoulder");
 // the head of the capture looks down or up by a constant: level it on average
 double pit=0;for(int i=0;i<N;i++){V f=D[sH][i]*V{0,-1,0};pit+=asin(cl(f.z,-1,1));}pit/=N;Q lev=ax({1,0,0},pit+4*DEG);
 // which sole stands
 std::vector<uint8_t>con[2];for(int s=0;s<2;s++){int t=s?tr:tl,a=s?ar:al;con[s].assign(N,0);std::vector<double>v(N);for(int i=0;i<N;i++){int p=std::max(0,i-1),n=std::min(N-1,i+1);V q=(P[t][n]-P[t][p])*(120./(n-p));v[i]=len(q);}bool on=false;for(int i=0;i<N;i++){double h=P[t][i].z-zT;(void)a;int p=std::max(0,i-6),n=std::min(N-1,i+6);V hv=(P[sHip][n]-P[sHip][p])*(120./(n-p));double up=hypot(hv.x,hv.y)*.17;if(!on&&v[i]<70+up&&h<4.5)on=true;else if(on&&(v[i]>100+up*1.2||h>6.5))on=false;con[s][i]=on;}
  for(int i=0;i<N;){int j=i;while(j<N&&con[s][j]==con[s][i])j++;if(j-i<8&&i>0&&j<N)for(int q=i;q<j;q++)con[s][q]=!con[s][q];i=j;}}
 // the sole of the capture is tilted by a constant: flat on average while the whole foot stands
 for(int s=0;s<2;s++){int a=s?ar:al;std::vector<double>h;for(int i=0;i<N;i++)if(con[s][i])h.push_back(P[a][i].z);if(h.empty())continue;std::sort(h.begin(),h.end());double lo=h[h.size()/6]+1.6,e=0;int n=0;for(int i=0;i<N;i++)if(con[s][i]&&P[a][i].z<lo){V f=D[a][i]*V{0,-1,0};e+=asin(cl(f.z,-1,1));n++;}if(n)e/=n;Q fx=ax({1,0,0},e);for(auto&q:D[a])q=nq(q*fx);fprintf(stderr,"sole %d %.1f deg ",s,e/DEG);}
 const V ball{0,-4.6,-(ANK-1.0)};   // ball of the foot from the ankle joint
 Clip c;std::vector<V>an[2],bl[2];std::vector<Q>fq[2];
 for(int i=0;i<N;i++){Fr f;for(int b=0;b<NB;b++)f.w[b]=stand[b];f.w[ROOT]={};auto W=[&](int j){return nq(Y*D[j][i]);};
  Q pel=nq(W(sHip)*inv(Q{}));V mid=(sp(P[hl][i])+sp(P[hr][i]))*.5,m0=(R.p[LF]+R.p[RF])*.5;f.w[PEL]={pel,mid-pel*m0};f.w[MOT]=f.w[PEL];
  Q lo=W(sS),th=W(sS1),hd=nq(W(sH)*lev);R.put(f,L1,slerp(pel,lo,.5));R.put(f,L2,slerp(lo,th,.45));R.put(f,THO,th);R.put(f,CER,slerp(th,hd,.45));R.put(f,CRA,hd);
  for(int b=16;b<24;b++)f.w[b]=f.w[CRA];f.w[FACE]=f.w[CRA];
  for(int s=0;s<2;s++){int cb=s?RCL:LCL,h=s?RH:LH,r=s?RR:LR,ha=s?RHA:LHA;R.put(f,cb,slerp(th,W(s?sCr:sCl),.5));Q qh=nq(W(src[h])*A[h]),qr=nq(W(src[r])*A[r]);R.put(f,h,qh);
   // the shoulder joint follows the collar bone a little
   R.put(f,h+1,qh);R.put(f,r,qr);Q hq=nq(slerp(qr,nq(W(src[ha])*A[ha]),.7));Q half=slerp(qr,hq,.5);V ax_=nrm(qr*(R.p[ha]-R.p[r]));V rv=qrv(half*inv(qr));R.put(f,r+1,nq(rvq(ax_*dot(rv,ax_))*qr));R.put(f,ha,hq);
   for(int b=0;b<NB;b++)if(R.g.b[b].par==r&&b!=r+1&&b!=ha){X rel=inv(stand[ha])*stand[b];f.w[b]=f.w[ha]*rel;}}
  for(int b=0;b<NB;b++){const std::string&n=R.g.b[b].n;if((n[0]=='l'||n[0]=='r')&&n[1]=='_'&&n.find("j2")!=n.npos&&R.g.b[b].par!=RR&&R.g.b[b].par!=LR){X rel=inv(stand[R.g.b[b].par])*stand[b];f.w[b]=f.w[R.g.b[b].par]*rel;}}
  for(int s=0;s<2;s++){int h=s?RF:LF,kn=s?RT:LT,a=s?RA:LA;Q qh=nq(W(src[h])*A[h]);R.put(f,h,qh);R.put(f,h+1,qh);f.w[s?RTAIL:LTAIL]=f.w[PEL];R.put(f,kn,nq(W(src[kn])*A[kn]));R.put(f,a,W(src[a]));
   V T=sp(P[s?ar:al][i]);T.z=std::max(T.z,FLOOR+ANK*.9);an[s].push_back(T);fq[s].push_back(f.w[a].q);bl[s].push_back(T+f.w[a].q*ball);}
  c.f.push_back(f);}
 // a standing foot stays: its ball is nailed to the mean place, faded in and out over 5 frames of 120
 double slideb=0,slidea=0;for(int s=0;s<2;s++){std::vector<V>off(N);for(int i=0;i<N;){if(!con[s][i]){i++;continue;}int j=i;V m;while(j<N&&con[s][j]){m=m+bl[s][j];j++;}m=m*(1./(j-i));m.z=FLOOR+1.0;for(int q=i;q<j;q++){off[q]=m-bl[s][q];slideb=std::max(slideb,hypot(off[q].x,off[q].y));}
    int r=14;for(int q=1;q<=r;q++){double w=1-ss(q/(double)(r+1));if(i-q>=0&&!con[s][i-q]&&len(off[i-q])<len(off[i]*w))off[i-q]=off[i]*w;if(j-1+q<N&&!con[s][j-1+q])off[j-1+q]=off[j-1]*w;}i=j;}
   auto o2=off;gv(o2,2.5);for(int i=0;i<N;i++){bool in=con[s][i]&&con[s][std::max(0,i-4)]&&con[s][std::min(N-1,i+4)];V u=in?off[i]:o2[i];an[s][i]=an[s][i]+u;}
   // sole not under the floor: toe or heel
   for(int i=0;i<N;i++){double lo=1e9;for(V q:{V{0,-7.2,-ANK+.2},V{0,2.2,-ANK+.1},ball+V{0,0,-.9}})lo=std::min(lo,(fq[s][i]*q).z+an[s][i].z);if(lo<FLOOR)an[s][i].z+=FLOOR-lo;}}
 for(int i=0;i<N;i++){Fr&f=c.f[i];for(int s=0;s<2;s++){int h=s?RF:LF;double reach=(R.fem+R.tib)*.99,dd=len(an[s][i]-R.J(f,h));(void)reach;(void)dd;R.ik(f,h,h+2,h+3,an[s][i]);f.w[h+1]=f.w[h];f.c[s]=con[s][i];}}
 Clip o;for(int i=0;i<N;i+=2)o.f.push_back(c.f[i]);o.save(av[4]);
 // report
 double v0=0;{int m=std::min((int)o.f.size()-1,30);V q=R.J(o.f[m],PEL)-R.J(o.f[0],PEL);v0=hypot(q.x,q.y)/m*60;}double sl2=0;for(size_t i=1;i<o.f.size();i++)for(int s=0;s<2;s++)if(o.f[i].c[s]&&o.f[i-1].c[s]){V a=o.f[i].w[s?RA:LA]*(R.p[s?RA:LA]+ball),b=o.f[i-1].w[s?RA:LA]*(R.p[s?RA:LA]+ball);sl2=std::max(sl2,hypot(a.x-b.x,a.y-b.y));}(void)slidea;
 printf("%-28s %4zu f  k %.4f  start %5.0f u/s  foot fix %.2f  slide/frame %.3f  head %.0f\n",av[4],o.f.size(),k,v0,slideb,sl2,pit/DEG);}
