// joins takes into moves for one character.   compose gla maul|plagueis outdir
#include "clip.h"
#include <array>
Rig R;const V ball{0,-4.6,-(ANK-1.0)};
static V ballof(const Fr&f,int s){int a=s?RA:LA;return f.w[a]*(R.p[a]+ball);}
static double yawof(const Fr&f){V d=f.w[PEL].q*V{0,-1,0};return atan2(d.x,-d.y);}   // 0 = looks along -y
static void rig(Fr&f,Q q,V about,V d){for(int i=0;i<NB;i++){f.w[i].q=nq(q*f.w[i].q);f.w[i].t=about+q*(f.w[i].t-about)+d;}}
static Clip mirror(const Clip&c){static std::vector<int>m;if(m.empty())for(int b=0;b<NB;b++){std::string n=R.g.b[b].n;int k=b;if(n.size()>1&&(n[0]=='l'||n[0]=='r')){std::string o=n;o[0]=n[0]=='l'?'r':'l';for(int j=0;j<NB;j++)if(o==R.g.b[j].n)k=j;}m.push_back(k);}
 Clip o=c;for(size_t i=0;i<c.f.size();i++){const Fr&f=c.f[i];Fr&g=o.f[i];V J[NB];for(int b=0;b<NB;b++){V p=R.J(f,b);J[m[b]]={-p.x,p.y,p.z};Q q=f.w[b].q;g.w[m[b]].q={q.w,q.x,-q.y,-q.z};}
  for(int b=0;b<NB;b++){int p=R.g.b[b].par;V at=b<=PEL||p<0?J[b]:g.w[p]*R.p[b];g.w[b].t=at-g.w[b].q*R.p[b];}   // own bone lengths
  g.c[0]=f.c[1];g.c[1]=f.c[0];facefix(g);}return o;}
static Clip cut(const char*n,double a,double b,double rate=1,double st=1,bool mir=false){(void)mir;Clip c,o;std::string nn=n;if(!c.load("c/"+nn+".clip")){bool ok=nn.back()=='m';if(ok){nn.pop_back();ok=c.load("c/"+nn+".clip");}if(!ok){fprintf(stderr,"no %s\n",n);exit(1);}c=mirror(c);}b=std::min(b,(double)c.f.size()-1.001);
 for(double t=a;t<=b;t+=rate){int k=(int)t;Fr f=blend(R,c.f[k],c.f[std::min(k+1,(int)c.f.size()-1)],t-k);o.f.push_back(f);}
 if(st!=1){V p0=R.J(o.f[0],PEL);for(auto&f:o.f){V p=R.J(f,PEL);V an[2]={R.J(f,LA),R.J(f,RA)};double dy=(p.y-p0.y)*(st-1);R.moveall(f,{0,dy,0});for(int s=0;s<2;s++){V T=an[s];T.y=p0.y+(T.y-p0.y)*st;R.ik(f,s?RF:LF,s?RT:LT,s?RA:LA,T);f.w[s?RFX:LFX]=f.w[s?RF:LF];}}}return o;}
// pose distance: joints against the pelvis (heading taken out) and how they move
static double dist(const Clip&a,int i,const Clip&b,int j){static const int k[]={LA,RA,LT,RT,CRA,LHA,RHA,THO};static const double w[]={2,2,1,1,.7,.4,.4,1};auto rel=[](const Clip&c,int i,int b){const Fr&f=c.f[i];return ax({0,0,1},-yawof(f))*(R.J(f,b)-R.J(f,PEL));};double s=0;for(int q=0;q<8;q++){V p=rel(a,i,k[q])-rel(b,j,k[q]);int i1=std::max(0,i-1),j1=std::max(0,j-1);if(j1==j)j1=j;V va=rel(a,i,k[q])-rel(a,i1,k[q]),vb=j?rel(b,j,k[q])-rel(b,j1,k[q]):rel(b,1,k[q])-rel(b,0,k[q]);V v=(va-vb)*5;s+=w[q]*(dot(p,p)+dot(v,v));}s+=30*((a.f[i].c[0]!=b.f[j].c[0])+(a.f[i].c[1]!=b.f[j].c[1]));return s;}
struct Off{Q q[NB];V hip;};
// put b behind a: leaves a within its last `la` frames, enters b within its first `lb`; the difference dies away over `bl` frames
static std::vector<int>joins;   // where the last joins are
static void join(Clip&a,Clip b,int la,int lb,int bl,const char*what,double turn=1){int bi=a.f.size()-1,bj=0;double m=1e18;for(int i=std::max(1,(int)a.f.size()-la);i<(int)a.f.size();i++)for(int j=0;j<std::min(lb,(int)b.f.size()-2);j++){double d=dist(a,i,b,j);if(d<m){m=d;bi=i;bj=j;}}
 Fr A=a.f[bi];double dy=(yawof(A)-yawof(b.f[bj]))*turn;Q y=ax({0,0,1},dy);V c=R.J(b.f[bj],PEL);V sh=R.J(A,PEL)-c;sh.z=0;int s=A.c[0]&&!A.c[1]?0:A.c[1]&&!A.c[0]?1:-1;for(auto&f:b.f)rig(f,y,c,sh);if(s>=0&&b.f[bj].c[s]){V e=ballof(A,s)-ballof(b.f[bj],s);e.z=0;for(auto&f:b.f)R.moveall(f,e);}
 joins.push_back(bi);a.f.resize(bi+1);Off o;auto loc=[](const Fr&f,int b){int p=R.g.b[b].par;return p<0?f.w[b].q:nq(inv(f.w[p].q)*f.w[b].q);};for(int k=0;k<NB;k++)o.q[k]=nq(inv(loc(b.f[bj],k))*loc(A,k));o.q[PEL]=nq(A.w[PEL].q*inv(b.f[bj].w[PEL].q));o.hip=R.J(A,PEL)-R.J(b.f[bj],PEL);
 for(int j=bj+1;j<(int)b.f.size();j++){double t=(j-bj)/(double)bl;Fr f=b.f[j];if(t<1){double w=1-t*t*t*(10-15*t+6*t*t);Fr g=f;V h=R.J(f,PEL)+o.hip*w;Q pq=nq(slerp({},o.q[PEL],w)*f.w[PEL].q);g.w[PEL]={pq,h-pq*R.p[PEL]};g.w[MOT]=g.w[PEL];for(int k=3;k<NB;k++){int p=R.g.b[k].par;X l=inv(f.w[p])*f.w[k];V jl=l*R.p[k];Q q=nq(l.q*slerp({},o.q[k],w));V at=g.w[p]*jl;g.w[k]={nq(g.w[p].q*q),{}};g.w[k].t=at-g.w[k].q*R.p[k];}facefix(g);f=g;}a.f.push_back(f);}
 printf("   %-10s leaves at %d, enters at %d, difference %.0f\n",what,bi,bj,sqrt(m/9));}
// planted feet: ball nailed to the place where it came down
static void reach(Clip&c){int N=c.f.size();std::vector<double>d(N,0);double L=(R.fem+R.tib)*.952;for(int i=0;i<N;i++)for(int s=0;s<2;s++)if(c.f[i].c[s]){V h=R.J(c.f[i],s?RF:LF),a=R.J(c.f[i],s?RA:LA);double xy=hypot(h.x-a.x,h.y-a.y),z=h.z-a.z,mz=xy<L?sqrt(L*L-xy*xy):0;d[i]=std::max(d[i],z-mz);}
 std::vector<double>m(N),o(N);for(int i=0;i<N;i++)for(int k=-6;k<=6;k++)m[i]=std::max(m[i],d[std::clamp(i+k,0,N-1)]);for(int i=0;i<N;i++){double a=0,w=0;for(int k=-9;k<=9;k++){double g=exp(-.5*k*k/9.);a+=g*m[std::clamp(i+k,0,N-1)];w+=g;}o[i]=std::min(a/w,5.);if(o[i]>.01){V l=R.J(c.f[i],LA),r_=R.J(c.f[i],RA);R.moveall(c.f[i],{0,0,-o[i]});R.ik(c.f[i],LF,LT,LA,l);R.ik(c.f[i],RF,RT,RA,r_);c.f[i].w[LFX]=c.f[i].w[LF];c.f[i].w[RFX]=c.f[i].w[RF];}}}
static void nail(Clip&c,int from=0){reach(c);int N=c.f.size();for(int s=0;s<2;s++){std::vector<V>b(N),off(N);for(int i=0;i<N;i++)b[i]=ballof(c.f[i],s);std::vector<char>on(N,0);for(int i=0;i<N;){if(!c.f[i].c[s]){i++;continue;}int j=i;while(j<N&&c.f[j].c[s])j++;V m;int n=0;for(int q=i+std::min(3,(j-i)/3);q<j;q++){m=m+b[q];n++;if(n>12&&j-i>40)break;}m=m*(1./n);m.z=FLOOR+1;for(int q=i;q<j;q++){off[q]=m-b[q];on[q]=1;}for(int q=1;q<=9;q++){double w=1-ss(q/10.);if(i-q>=0&&!c.f[i-q].c[s])off[i-q]=off[i-q]+off[i]*w;if(j-1+q<N&&!c.f[j-1+q].c[s])off[j-1+q]=off[j-1+q]+off[j-1]*w;}i=j;}
  for(int i=from;i<N;i++){Fr&f=c.f[i];int h=s?RF:LF,a=s?RA:LA;V T=R.J(f,a)+off[i];Q q=f.w[a].q;double lo=1e9;for(V z:{V{0,-7.2,-ANK+.2},V{0,2.2,-ANK+.1}})lo=std::min(lo,(q*z).z+T.z);if(lo<FLOOR)T.z+=FLOOR-lo;R.ik(f,h,h+2,a,T);f.w[h+1]=f.w[h];}}}
static double slide(const Clip&c){double m=0;for(size_t i=1;i<c.f.size();i++)for(int s=0;s<2;s++)if(c.f[i].c[s]&&c.f[i-1].c[s]){V d=ballof(c.f[i],s)-ballof(c.f[i-1],s);m=std::max(m,hypot(d.x,d.y));}return m;}
// replace the chain a.. (arm) by the pose p, measured against the chest; keep = share of the captured swing
static void armfrom(Fr&f,const Fr&p,bool right,double w,double keep,const Fr&mean){int a=right?RCL:LCL,h=right?RH:LH;(void)a;for(int b=0;b<NB;b++){bool in=R.under(b,h);if(!in)continue;}
 int root=R.g.b[h].par;Fr g=f;auto rel=[&](const Fr&q,int b){return inv(q.w[THO])*q.w[b];};(void)root;for(int b=0;b<NB;b++)if(R.under(b,h)||b==a){X l=inv(p.w[R.g.b[b].par])*p.w[b],c=inv(f.w[R.g.b[b].par])*f.w[b],m=inv(mean.w[R.g.b[b].par])*mean.w[b];Q sw=nq(inv(m.q)*c.q);Q sk=slerp({},sw,b==RHA||b==LHA||b==RRX||b==LRX?keep*.3:b==LR?keep*.7:keep);if(b==LH||b==RH){V v_=qrv(sk);double a_=len(v_);if(a_>1e-4)sk=rvq(v_*(.72*tanh(a_/.72)/a_));}Q t=nq(l.q*sk);Q q=slerp(c.q,t,w);V j=mix(c*R.p[b],l*R.p[b],w);X P=g.w[R.g.b[b].par];V at=P*j;g.w[b].q=nq(P.q*q);g.w[b].t=at-g.w[b].q*R.p[b];}(void)rel;f=g;}
// The elbow is a hinge: in the game's own clips the forearm turns about one axis of the upper arm only. Shoulder, elbow and hand of the capture stay where they are,
// the roll of the upper arm is taken from the plane they lie in (nearly straight arm: from the pose q0 it had).
static const V HL=nrm({-.7104,.0525,-.7018}),HR=nrm({-.7532,-.0136,.6576});
static void hinge(Fr&f,bool right){int h=right?RH:LH,r=h+2,w=h+4;V ax0=right?HR:HL,u0=R.p[r]-R.p[h],l0=R.p[w]-R.p[r];V S=R.J(f,h),E=R.J(f,r),W=R.J(f,w),u=nrm(E-S),l=nrm(W-E);X hw=f.w[r];
 // bend that gives the wanted angle between the bones
 double want=acos(cl(dot(u,l),-1,1)),best=0,m=1e9;for(double a=-10;a<=150;a+=.5){double e=acos(cl(dot(nrm(u0),nrm(ax(ax0,a*DEG)*l0)),-1,1));if(a<0&&0)continue;double d=fabs(e-want)+(a<0?.02:0);if(d<m){m=d;best=a;}}
 Q b=ax(ax0,best*DEG);V n0=nrm(cross(nrm(u0),nrm(b*l0))),n1=cross(u,l);double bend=len(n1);
 // the old roll as a fallback: its hinge, made square to the upper arm
 V nf=f.w[h].q*ax0;nf=nf-u*dot(nf,u);nf=nrm(nf);{V n00=ax0-nrm(u0)*dot(ax0,nrm(u0));if(dot(n00,n0)<0)nf=-nf;}double k=ss((bend-.12)/.3);V n=nrm((bend>1e-4?nrm(n1):nf)*k+nf*(1-k)*.999);
 V a0=nrm(u0),c0=cross(a0,n0),a1=u,n2=nrm(n-u*dot(n,u)),c1=cross(a1,n2);Q q=nq(bas(a1,n2,c1)*inv(bas(a0,n0,c0)));
 auto set=[&](int k,Q z,V at){f.w[k].q=z;f.w[k].t=at-z*R.p[k];};set(h,q,S);set(h+1,q,f.w[h]*R.p[h+1]);Q q2=nq(q*b);X nr;nr.q=q2;nr.t=E-q2*R.p[r];X d=nr*inv(hw);for(int k=0;k<NB;k++)if(k==r||(R.g.b[k].par==r))f.w[k]=d*f.w[k];for(int k=0;k<NB;k++)if(k!=r&&R.g.b[k].par>=0&&R.g.b[R.g.b[k].par].par==r)f.w[k]=d*f.w[k];}
static double offhinge(const Fr&f,bool right){int h=right?RH:LH;V v=qrv(nq(inv(f.w[h].q)*f.w[h+2].q));double a=len(v);return a<.2?0:acos(cl(dot(v*(1/a),right?HR:HL),-1,1))/DEG;}
static Fr meanpose(const Clip&c){Fr m=c.f[0];int n=1;for(size_t i=1;i<c.f.size();i+=2){n++;m=blend(R,m,c.f[i],1./n);}return m;}
// upper body of the stance `p` over the legs of f; pelvis goes a share of the way, feet stay
static void settle(Fr&f,const Fr&p,double w,double hipw,double drop,double hz=-1e9,double head=-99){V a[2]={R.J(f,LA),R.J(f,RA)};Q aq[2]={f.w[LA].q,f.w[RA].q};Fr g=f;double y=yawof(f);Q Y=ax({0,0,1},y);if(head>-90){Y=ax({0,0,1},head+yawof(p));}Q pq=nq(Y*ax({0,0,1},-yawof(p))*p.w[PEL].q);V h=R.J(f,PEL);h.z-=drop*w;if(hz>-1e8){double want=hz,L=(R.fem+R.tib)*.97;for(int s=0;s<2;s++){V hj=R.J(f,s?RF:LF);double xy=hypot(hj.x-a[s].x,hj.y-a[s].y);want=std::min(want,a[s].z+sqrt(std::max(1.,L*L-xy*xy))+(h.z-hj.z));}h.z=h.z*(1-w)+want*w;}Q hq=slerp(f.w[PEL].q,pq,w*hipw);X n{hq,h-hq*R.p[PEL]};X d=n*inv(f.w[PEL]);for(int i=1;i<NB;i++)g.w[i]=d*f.w[i];
 for(int b=11;b<NB;b++){if(b==LTAIL||b==RTAIL)continue;int q=R.g.b[b].par;X l=inv(p.w[q])*p.w[b],c=inv(f.w[q])*f.w[b];Q z=slerp(c.q,l.q,w);if(b==L1)z=slerp(c.q,nq(inv(hq)*nq(Y*ax({0,0,1},-yawof(p)))*p.w[b].q),w);V j=mix(c*R.p[b],l*R.p[b],w);V at=g.w[q]*j;g.w[b].q=nq(g.w[q].q*z);g.w[b].t=at-g.w[b].q*R.p[b];}
 facefix(g);f=g;for(int s=0;s<2;s++){int hh=s?RF:LF,an=s?RA:LA;f.w[an].q=nq(aq[s]);f.w[an].t=R.J(f,an)*0+(a[s]-f.w[an].q*R.p[an]);Fr t=f;f.w[an].t=R.J(t,hh+2)+(f.w[hh+2].q*(R.p[an]-R.p[hh+2]))-f.w[an].q*R.p[an];R.ik(f,hh,hh+2,an,a[s]);f.w[hh+1]=f.w[hh];}}
// a lit staff in the right hand: no tip in the floor, no twitching
static V blade(const Fr&f){return nrm(R.J(f,32)-R.J(f,34));}
static V grip(const Fr&f){return(R.J(f,32)+R.J(f,33)+R.J(f,34)+R.J(f,35))*.25;}
static void handturn(Fr&f,Q q){R.turn(f,RHA,q);V c=R.J(f,RHA);for(int b=30;b<=36;b++){f.w[b].q=nq(q*f.w[b].q);f.w[b].t=c+q*(f.w[b].t-c);}}
static void saber(Clip&c,double Lb=49,bool two=true){int N=c.f.size();auto smooth=[&](std::vector<V>&x,double s){auto y=x;int r=s*3;for(int i=0;i<N;i++){V m;double w=0;for(int k=-r;k<=r;k++){double e=exp(-.5*k*k/s/s);m=m+y[std::clamp(i+k,0,N-1)]*e;w+=e;}x[i]=m*(1/w);}};
 std::vector<V>d(N);for(int i=0;i<N;i++)d[i]=blade(c.f[i]);auto e=d;smooth(e,6);for(int i=0;i<N;i++){e[i]=nrm(e[i]);double L=Lb,g=grip(c.f[i]).z-(FLOOR+4),lim=cl(g/L,.05,1);if(two?fabs(e[i].z)>lim:-e[i].z>lim){double sg=e[i].z>0?1:-1,h=hypot(e[i].x,e[i].y),z=lim*sg,k=sqrt(1-z*z)/std::max(h,1e-3);e[i]={e[i].x*k,e[i].y*k,z};}}
 smooth(e,4);for(int i=0;i<N;i++)handturn(c.f[i],arc(d[i],nrm(e[i])));double lo=1e9,mx=0;for(int i=0;i<N;i++){V b=blade(c.f[i]),g=grip(c.f[i]);lo=std::min(lo,g.z-(two?fabs(b.z):std::max(0.,-b.z))*Lb-FLOOR);if(i)mx=std::max(mx,acos(cl(dot(b,blade(c.f[i-1])),-1,1))/DEG);}printf("   saber: lowest tip %.1f over the floor, fastest %.1f deg/frame\n",lo,mx);}
static void hold(Clip&c,double sec){Fr l=c.f.back();for(int i=0;i<sec*60;i++)c.f.push_back(l);}
// breath and a slow shift of weight for a held stance
static void life(Clip&c,int from,double amp){int N=c.f.size();double ph=0;for(int i=from;i<N;i++){double w=ss((i-from)/60.),t=(i-from)/60.;ph=t/3.6;double br=.5-.5*cos(2*PI*ph),sway=sin(2*PI*t/5.3)*.35+sin(2*PI*t/3.1)*.15;Fr&f=c.f[i];V a[2]={R.J(f,LA),R.J(f,RA)};Q y=ax({0,0,1},yawof(f));R.moveall(f,(y*V{sway*amp,0,0}+V{0,0,(br-.5)*.35*amp})*w);for(int s=0;s<2;s++){int h=s?RF:LF;R.ik(f,h,h+2,h+3,a[s]);f.w[h+1]=f.w[h];}V side=f.w[THO].q*V{1,0,0};R.turn(f,THO,ax(side,br*1.5*DEG*amp*w));R.turn(f,CER,ax(side,-br*1.3*DEG*amp*w));for(int s=0;s<2;s++)R.turn(f,s?RH:LH,ax(side,-br*1.0*DEG*amp*w));}}
// the weight layer: chest, head and arms lag behind when the body speeds up, brakes or turns, and swing back over about a second
struct Spr{double x=0,v=0;double go(double target,double w,double z,double dt){double acc=-w*w*(x-target)-2*z*w*v;v+=acc*dt;x+=v*dt;return x;}};   // spring towards target
static double rarmw=1;   // how freely the right (saber) arm swings
static void weight(Clip&c,double g,double heavy){int N=c.f.size();std::vector<V>p(N),v(N),a(N);std::vector<double>yw(N),yr(N),ya(N);for(int i=0;i<N;i++){p[i]=R.J(c.f[i],PEL);yw[i]=yawof(c.f[i]);if(i)yw[i]=yw[i-1]+remainder(yw[i]-yw[i-1],2*PI);}auto sm=[&](std::vector<V>&x,double s){auto y=x;int r=s*3;for(int i=0;i<N;i++){V m;double w=0;for(int k=-r;k<=r;k++){int j=std::clamp(i+k,0,N-1);double e=exp(-.5*k*k/s/s);m=m+y[j]*e;w+=e;}x[i]=m*(1/w);}};
 auto dif=[&](const std::vector<V>&x,std::vector<V>&o){for(int i=0;i<N;i++)o[i]=(x[std::min(N-1,i+1)]-x[std::max(0,i-1)])*30;};dif(p,v);sm(v,7);dif(v,a);sm(a,3);std::vector<V>t(N),u(N),r(N);for(int i=0;i<N;i++)t[i]={yw[i],0,0};dif(t,u);sm(u,5);dif(u,r);sm(r,3);
 double w0=6.6/sqrt(heavy),dt=1/60.;Spr cf,cs,ct,hf,af[2],as[2];for(int i=0;i<N;i++){Fr&f=c.f[i];double y=yawof(f);Q Y=ax({0,0,1},y);V fw=Y*V{0,-1,0},lf=Y*V{1,0,0},up{0,0,1};double A=cl(dot(a[i],fw),-700,700)*g,S=cl(dot(a[i],lf),-700,700)*g,T=cl(r[i].x/DEG,-2500,2500)*g;
  // inertia: what is not on the ground keeps its speed. Braking throws chest, head and arms forward, starting leaves them behind, a turn drags them after it
  double x=cl(cf.go(-A*.016,w0,.38,dt),-7,7),s=cl(cs.go(S*.012,w0,.42,dt),-6,6),k=cl(ct.go(-T*.0035,w0*1.1,.4,dt),-9,9),h=cl(hf.go(-A*.016,w0*1.3,.33,dt),-7,7);
  R.turn(f,THO,ax(up,k*.6*DEG)*ax(lf,x*.55*DEG)*ax(fw,s*.6*DEG));R.turn(f,L2,ax(up,k*.4*DEG)*ax(lf,x*.45*DEG)*ax(fw,s*.4*DEG));R.turn(f,CER,ax(up,-k*.7*DEG)*ax(lf,(h-x*.8)*DEG)*ax(fw,-s*.5*DEG));
  for(int b=0;b<2;b++){double e=b?rarmw:1,q=cl(af[b].go(-A*(b?.048:.054)*e,w0*(b?.92:.86),.27,dt),-30,30),z=cl(as[b].go(S*.022*e,w0*.9,.3,dt),-14,14);R.turn(f,b?RH:LH,ax(lf,-q*.8*DEG)*ax(fw,-z*.8*DEG));R.turn(f,b?RR:LR,ax(f.w[b?RH:LH].q*(b?HR:HL),q*.4*DEG));}}}
static void out(const Clip&c,const std::string&n){double m=0,mv=0;for(size_t i=1;i<c.f.size();i++)for(int b=1;b<16;b++){m=std::max(m,len(qrv(nq(inv(c.f[i-1].w[b].q)*c.f[i].w[b].q)))/DEG);}for(size_t i=6;i<c.f.size();i++){V d=R.J(c.f[i],PEL)-R.J(c.f[i-6],PEL);mv=std::max(mv,hypot(d.x,d.y)*10);}printf("%-22s %4zu frames %.1f s  slide %.3f  top %.0f u/s  fastest bone turn %.0f deg/frame\n",n.c_str(),c.f.size(),c.f.size()/60.,slide(c),mv,m);c.save(n.c_str());}
#ifndef NOMAIN
int main(int ac,char**av){if(ac<4||!R.load(av[1]))return 1;std::string w=av[2],o=av[3];bool M=w=="maul";Clip st;st.load(M?"c/st_staffst.clip":"c/st_palidle.clip");Clip s1;s1.load("c/st_stand1.clip");if(M)for(auto&f:s1.f)armfrom(f,st.f[0],true,0,0,st.f[0]);double hs=R.J(st.f[0],PEL).z;Clip rs;rs.load("c/st_runstaff.clip");Fr rarm=meanpose(rs);
 double g=M?.8:.65,heavy=M?1.0:1.5;
 auto finish=[&](Clip&c,double t0,double T,const char*n,bool startidle,double hipw,const Clip&st,double hz=-1e9,double tarm=0){ // t0: second when he settles into his stance
  nail(c);Fr mean=meanpose(c);int N=c.f.size();for(int i=0;i<N;i++){double t=i/60.;double mv=1-ss((t-t0-tarm)/T);if(startidle)mv*=ss((t-.15)/.55);
    if(M){armfrom(c.f[i],rarm,true,mv,.16,mean);}else{armfrom(c.f[i],mean,true,.45*mv,0,mean);armfrom(c.f[i],mean,false,.45*mv,0,mean);}
    double s=ss((t-t0)/T);if(startidle)s=std::max(s,1-ss((t-.1)/.6));const Fr&p=M?st.f[0]:st.f[std::min((int)st.f.size()-1,std::max(0,(int)((t-t0)*60)))];if(s>0)settle(c.f[i],p,s,startidle&&t<t0?hipw*.6:hipw,0,startidle&&t<t0?-1e9:hz);}
  weight(c,g,heavy);life(c,std::max(0,(int)((t0+T*.6)*60)),M?1.2:.8);nail(c);if(M)saber(c);out(c,o+"/"+n+".clip");};
 { // 1 run start, run, run stop
  double r=M?1.22:1.06,s=M?1.2:1.1;printf("%s run\n",w.c_str());Clip c=cut("127_03",24,140,M?1.12:1.0,M?1.12:1.05);join(c,cut("127_06",30,86,r,s),18,28,14,"run");join(c,cut("127_06",30,86,r,s),22,24,14,"run");join(c,cut(M?"127_20":"127_18",0,M?122:112,r,s),26,22,16,"stop");double t=c.f.size()/60.;hold(c,2.2);finish(c,t-(M?.62:.55),M?.8:1.0,"run",true,M?.5:.5,st,M?hs+1.5:-1e9);}
 { // 2 sprint, sprint stop
  double r=M?1.3:1.12,s=M?1.24:1.14;printf("%s sprint\n",w.c_str());Clip c=cut("127_06",30,86,r,s);join(c,cut("127_06",30,86,r,s),22,24,14,"run");join(c,cut("127_05",0,M?84:176,M?1.18:1.05,s),24,16,14,"stop");double t=c.f.size()/60.;hold(c,M?2.4:1.6);finish(c,M?t-.12:t-.8,M?1.15:.95,"sprint",false,.5,st,M?hs+1:-1e9);}
 { // 3 walk, walk stop
  printf("%s walk\n",w.c_str());double r=M?1.05:.95;Clip c=cut("16_31",20,150,r,1);join(c,cut("16_34",0,150,r,1),40,40,18,"stop");double t=c.f.size()/60.;hold(c,1.6);finish(c,t-.9,.9,"walk",true,.4,M?s1:st);}
 { // 4 run, pivot, run, stop
  printf("%s pivot\n",w.c_str());double r=M?1.12:1.0,q=M?1.22:1.06,z=M?1.2:1.1;Clip c=cut("143_42",82,214,r,1);join(c,cut("127_06",30,86,q,z),24,26,14,"run");join(c,cut(M?"127_20":"127_18",0,M?122:112,q,z),26,24,16,"stop");double t=c.f.size()/60.;hold(c,1.4);finish(c,t-(M?.62:.55),M?.8:1.0,"pivot",false,.5,st,M?hs+1.5:-1e9);}
}
#endif
