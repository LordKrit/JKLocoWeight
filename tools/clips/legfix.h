// The legs of a finished game clip (2 Jan 2027, the user: "look at the legs, the foot and knee seems bent", "makes his legs inward when he stops").
// The people of the captures brake and step side-on: the hips went round up to 60 degrees, the feet up to 70 and the knees stood across the feet,
// under a chest that looks ahead. Here hips, feet and knees are brought back to the way he goes, the standing foot is put to its place again,
// what he starts from stays as it is. The end is a plain stand: which stance of the game he takes from there, the game itself knows (md_feet.cpp).
#pragma once
#include "clip.h"
#include <array>
// The sole (1 January, "i still see toe issue"): in this skeleton a foot that lies flat is rolled 17 degrees against the base pose, so "level" is measured
// against the foot as it stands in BOTH_STAND1.  FL takes it out.  Points of the sole as seen from the ankle of a flat foot that looks forward.
// Method: the clip keeps its own foot, only the difference is added; the ball of the foot is what stands, not the ankle (Holden 2026); the lowest
// point of the foot stays on the floor while it rolls (Valve, Half-Life: Alyx 2021).
struct Sole{Q FL[2];V heel{0,2.0,-4.2},ball{0,-6.0,-4.2},tip{0,-8.2,-4.0};bool ok=false;};
inline const Sole&sole(const Rig&R){static Sole S;if(!S.ok){std::vector<X>w;R.g.pose(getenv("STANDF")?atoi(getenv("STANDF")):14552,w);for(int s=0;s<2;s++){Q q=w[s?RA:LA].q;V f=q*V{1,0,0};Q q0=nq(ax({0,0,1},-atan2(f.y,f.x))*q);S.FL[s]=inv(q0);}S.ok=true;}return S;}
inline double sole_low(const Sole&S,int s,Q q){Q g=q*S.FL[s];double z=1e9;for(V p:{V{1.7,S.heel.y,S.heel.z},V{-1.7,S.heel.y,S.heel.z},V{2.1,S.ball.y,S.ball.z},V{-2.1,S.ball.y,S.ball.z},S.tip})z=std::min(z,(g*p).z);return z;}
struct LegCurve{const std::vector<float>&fw,&sd,&yw;};
inline double lf_soft(double x,double lo,double hi,double k=6){if(x>hi-k){double d=x-(hi-k);return hi-k+k*(1-exp(-d/k));}if(x<lo+k){double d=(lo+k)-x;return lo+k-k*(1-exp(-d/k));}return x;}
inline double lf_wrap(double a){return remainder(a,360.);}
inline void legfix(const Rig&R,const std::string&set,const std::string&n,std::vector<Fr>&F,LegCurve cu,const int*m){
 const int N=F.size();if(N<4)return;auto is=[&](const char*w){return n.rfind(w,0)==0;};
 const bool rolls=is("roll"),only=rolls||is("run")||is("fast")||n=="walk"||is("piv")||is("turn")||is("cwalk")||is("cdown")||is("cup");   // these keep their hips, steps and knees, only the soles are put right
 const bool from=is("start")||is("wstart")||is("sstart")||is("bstart")||is("jump")||is("hjump"),to=is("stop")||is("hard")||is("wstop")||is("sstop")||is("bstop")||is("jump")||is("hland")||is("hdeep"),air=is("jump")||is("leap")||is("hjump");
 const int way=is("sstartl")||is("sstopl")||is("srevl")?1:is("sstartr")||is("sstopr")||is("srevr")?-1:0;
 auto yaw=[&](Q q){V f=q*V{1,0,0};return atan2(f.y,f.x)/DEG;};   // by the side axis: toes that hang down have no direction of their own
                                               // + = to his left
 auto hipyaw=[&](const Fr&f){V h=R.J(f,LF)-R.J(f,RF);return -atan2(-h.y,h.x)/DEG*-1;};
 // (the left side of the hips forward = he faces right of the way)
 auto hy=[&](const Fr&f){V h=R.J(f,LF)-R.J(f,RF);return atan2(h.y,h.x)/DEG;};(void)hipyaw;
 std::vector<Fr>O=F;std::vector<double>h0(N),fy[2];fy[0].resize(N);fy[1].resize(N);for(int i=0;i<N;i++){h0[i]=hy(F[i]);fy[0][i]=yaw(F[i].w[LA].q);fy[1][i]=yaw(F[i].w[RA].q);}
 // how much of the frame is his own stance already
 auto own=[&](int i){double a=0;if(from)a=std::max(a,1-ss(i/8.));return a;};
 auto at=[&](const std::vector<double>&v,int i){double a=from?1-ss(i/8.):0,b=own(i);return b<=0?0.:a>=b-1e-9?v[0]:v[N-1];};
 const double HL=way?24:10;
 std::vector<double>d(N),hn(N);for(int i=0;i<N;i++){double w=own(i),s=at(h0,i);double lo=(way<0?-HL:-10),hi=(way>0?HL:10);if(way){lo=way>0?-8:-HL;hi=way>0?HL:8;}lo=lo*(1-w)+std::min(lo,s)*w;hi=hi*(1-w)+std::max(hi,s)*w;if(w>.999)hn[i]=h0[i];else hn[i]=lf_soft(h0[i],lo,hi);d[i]=hn[i]-h0[i];}
 {std::vector<double>s=d;for(int i=0;i<N;i++){double a=0,w=0;for(int k=-4;k<=4;k++){int j=std::clamp(i+k,0,N-1);double e=exp(-.5*k*k/3.);a+=s[j]*e;w+=e;}d[i]=a/w*(1-std::max(0.,0.));}for(int i=0;i<N;i++){double edge=1;if(from)edge=std::min(edge,i/4.);d[i]*=cl(edge);}}
 if(only)for(auto&v:d)v=0;
 // the lower body turned back under the chest
 struct Foot{V p;double yaw=0;Q q;bool c=false;};std::vector<Foot>T[2];T[0].resize(N);T[1].resize(N);
 for(int i=0;i<N;i++){Fr&f=F[i];V c=(R.J(f,LF)+R.J(f,RF))*.5;Q r=ax({0,0,1},d[i]*DEG);for(int b=0;b<NB;b++)if(R.under(b,PEL)){f.w[b].q=nq(r*f.w[b].q);f.w[b].t=c+r*(f.w[b].t-c);}R.turn(f,L1,inv(r));
  for(int s=0;s<2;s++){int A=s?RA:LA;Foot&t=T[s][i];t.p=R.J(f,A);t.q=f.w[A].q;t.c=O[i].c[s];
   // the foot: toes a little out, never across
   double y=yaw(t.q),w=own(i),st=at(fy[s],i);double out=way?34:20,in=way?(way>0)==(s==0)?30:12:8;double lo=s?-out:-in,hi=s?in:out;if(way>0){lo=s?-12:-6;hi=36;}if(way<0){lo=-36;hi=s?6:12;}lo=lo*(1-w)+std::min(lo,st)*w;hi=hi*(1-w)+std::max(hi,st)*w;
   double edge=only?0:1;if(from)edge=std::min(edge,i/4.);double y2=y+(lf_soft(y,lo,hi)-y)*cl(edge);t.yaw=y2;}
  if(only)continue;
  // not wider than he can stand on
  V v=T[0][i].p-T[1][i].p;double ww=v.x,mx=(way?21:19);{double w=own(i);V s=(from&&i<N/2)?R.J(O[0],LA)-R.J(O[0],RA):R.J(O[N-1],LA)-R.J(O[N-1],RA);mx=std::max(mx,fabs(s.x)*w);}
  if(ww>mx){double k=mx+(ww-mx)*(way?.2:.3);V c0=(R.J(f,LF)+R.J(f,RF))*.5;double L=T[0][i].p.x-c0.x,Q_=c0.x-T[1][i].p.x,e=ww-k;double a=cl((L-mx*.5)/(ww-mx+1e-6),0,1);T[0][i].p.x-=e*a;T[1][i].p.x+=e*(1-a);(void)Q_;}
 }
 // a foot that stands gets one place and one direction in the world
 auto W=[&](int i,V p){double a=cu.yw[i]*DEG,f=-p.y;return V{cu.sd[i]+p.x*cos(a)+f*sin(a),cu.fw[i]-p.x*sin(a)+f*cos(a),p.z};};
 auto B=[&](int i,V w){double a=cu.yw[i]*DEG,x=w.x-cu.sd[i],f=w.y-cu.fw[i];return V{x*cos(a)-f*sin(a),-(x*sin(a)+f*cos(a)),w.z};};
 const Sole&SO=sole(R);
 std::vector<double>flat_[2];for(auto&q:flat_)q.assign(N,0);
 // somebody who does not run or jump always stands on a foot: where the clip names none, it is the one that is low and hardly moves
 if(!air&&!rolls&&!is("run")&&!is("fast")){std::vector<double>v[2];for(int s=0;s<2;s++){v[s].resize(N);auto b=[&](int j){const Foot&t=T[s][j];return W(j,t.p+(t.q*SO.FL[s])*SO.ball);};for(int j=0;j<N;j++){V q=b(std::min(N-1,j+1))-b(std::max(0,j-1));v[s][j]=hypot(q.x,q.y)/(std::min(N-1,j+1)-std::max(0,j-1));}}
  // and a foot that has stopped and is nearly down stands as well (captures end with it a little in the air)
  for(int s=0;s<2;s++)for(int j=0;j<N;){auto q=[&](int i){double low=T[s][i].p.z+sole_low(SO,s,T[s][i].q)-FLOOR;return v[s][i]<.45&&low<2.4;};if(!q(j)){j++;continue;}int e=j;while(e<N&&q(e))e++;if(e-j>=3)for(int i=j;i<e;i++)T[s][i].c=true;if(e-j>=5)for(int i=j;i<e;i++)flat_[s][i]=ss((i-j+1)/7.)*(e>=N?1:ss((e-i)/5.));j=e;}   // and its heel comes down
  for(int j=0;j<N;j++)if(!T[0][j].c&&!T[1][j].c){double b=1e9;int k=-1;for(int s=0;s<2;s++){double low=T[s][j].p.z+sole_low(SO,s,T[s][j].q)-FLOOR,x=std::max(0.,low)+v[s][j]-(j&&T[s][j-1].c?.6:0);if(low<1.6&&v[s][j]<2.6&&x<b){b=x;k=s;}}if(k>=0)T[k][j].c=true;}}
 for(int i=0;i<N;i++){double edge=1;
  // the sole: flat on the floor, toes up at most a little when the heel lands
  for(int s=0;s<2;s++){Foot&t=T[s][i];Q q=ax({0,0,1},(t.yaw-yaw(t.q))*DEG)*t.q;Q fl=SO.FL[s];V fd=(q*fl)*V{0,-1,0},lf=(q*fl)*V{1,0,0};double pit=asin(cl(fd.z,-1,1))/DEG,rol=asin(cl(lf.z,-1,1))/DEG;double z=t.p.z-FLOOR,low=1-ss((z-5)/5.);
   double pu=t.c?3:mixd(40,14,low),pd=mixd(-80,-3,flat_[s][i]),rl=t.c?1.5:mixd(12,3,low);double p2=lf_soft(pit,pd,pu,4),r2=lf_soft(rol,-rl,rl,rl*.7);V ya=ax({0,0,1},t.yaw*DEG)*V{1,0,0},xa=ax({0,0,1},t.yaw*DEG)*V{0,-1,0};
   q=ax(ya,(p2-pit)*DEG*-1)*q;{V f2=(q*fl)*V{0,-1,0};double chk=asin(cl(f2.z,-1,1))/DEG;if(fabs(chk-p2)>fabs(pit-p2)+.5)q=ax(ya,(p2-pit)*DEG*2)*q;}
   rol=asin(cl(((q*fl)*V{1,0,0}).z,-1,1))/DEG;r2=lf_soft(rol,-rl,rl,rl*.7);
   {Q a=ax(xa,(r2-rol)*DEG),b=ax(xa,-(r2-rol)*DEG);auto ro=[&](Q g){return asin(cl((((g*q)*fl)*V{1,0,0}).z,-1,1))/DEG;};q=fabs(ro(a)-r2)<fabs(ro(b)-r2)?a*q:b*q;}
   Q was=t.q;if(rolls){edge=ss((((t.q*fl)*V{0,0,1}).z-.6)/.25);}t.q=slerp(t.q,q,edge);{Q g=was*fl,h=t.q*fl;double u=ss(((g*SO.ball).z-(g*SO.heel).z)/2.+.5);V a=SO.heel*u+SO.ball*(1-u);t.p=t.p+(g*a-h*a);}
   t.yaw=yaw(t.q);}
 }
 // a step to the side: the foot left behind comes off the floor before he does the splits
 if(is("sstart"))for(int s=way>0?1:0;s<(way>0?2:1);s++)for(int i=0;i<N;){if(!T[s][i].c){i++;continue;}int e=i;while(e<N&&T[s][e].c)e++;V at=W(i,T[s][i].p);for(int j=i;j<e;j++){V p=B(j,at);double x=s?T[0][j].p.x-p.x:p.x-T[1][j].p.x;if(x>24&&e<N&&T[1-s][j].c){for(int q=j;q<e;q++){T[s][q].c=false;T[s][q].p.z+=1.3*ss((q-j+1)/3.);}break;}}i=e;}
 auto ballp=[&](int s,int j){const Foot&t=T[s][j];return t.p+(t.q*SO.FL[s])*SO.ball;};
 for(int pass=only?4:0;pass<4;pass++){
 // and not one behind the other leg, unless he walks sideways with crossing legs
 if(pass<3)for(int i=0;i<N;i++){double want=(way?is("sstop")?2.5:-99:4.6+(set.rfind("gri",0)==0?3.4:0)),w=own(i),s=T[0][i].p.x-T[1][i].p.x;V sv=R.J(O[0],LA)-R.J(O[0],RA);want=want*(1-w)+std::min(want,sv.x)*w;
  if(s<want){double e=want-s,a=T[0][i].c==T[1][i].c?.5:T[0][i].c?.2:.8;T[0][i].p.x+=e*a;T[1][i].p.x-=e*(1-a);}}
 for(int s=0;s<2;s++){std::vector<V>o(N);std::vector<double>oy(N);std::vector<char>k(N);int i=0;
  while(i<N){if(!T[s][i].c){i++;continue;}int e=i;while(e<N&&T[s][e].c)e++;V a{};double ya=0,w=0;
   for(int j=i;j<e;j++){double u=1;if(to&&e==N)u=j>=N-3?50:.2;if(from&&i==0)u=j<3?50:.2;V q=W(j,ballp(s,j));a=a+q*u;ya+=(T[s][j].yaw+cu.yw[j])*u;w+=u;}a=a*(1/w);ya/=w;if(way){double big=0;for(int j=i;j<e;j++){V q=B(j,a),z=ballp(1-s,j);big=std::max(big,s?z.x-q.x:q.x-z.x);}if(big>28)a.x+=(s?1:-1)*(big-28)*.8;}   // braced, not in the splits
   if(way&&to&&e==N){double of=B(N-1,a).x-(R.J(F[N-1],LF).x+R.J(F[N-1],RF).x)*.5,y=cu.yw[N-1]*DEG,sgn=s?-1:1,o2=sgn*std::clamp(sgn*of,5.,8.5)-of;a.x+=o2*cos(y);a.y-=o2*sin(y);}   // and in the end he stands over both feet
   
   for(int j=i;j<e;j++){V q=W(j,ballp(s,j));o[j]={a.x-q.x,a.y-q.y,0};oy[j]=ya-(T[s][j].yaw+cu.yw[j]);k[j]=1;}i=e;}
  // between two stands the difference runs over
  int p=-1;for(int j=0;j<=N;j++)if(j==N||k[j]){int a=p,b=j;for(int q=a+1;q<b;q++){if(a<0&&b>=N)break;double u=a<0?1:b>=N?0:ss((q-a)/(double)(b-a));V oa=a<0?o[b]:o[a],ob=b>=N?o[a]:o[b];double ya=a<0?oy[b]:oy[a],yb=b>=N?oy[a]:oy[b];if(a<0){double z=ss((q+1)/(double)(b+1));oa={};ya=0;u=z;}if(b>=N){double z=ss((q-a)/(double)(N-a));ob={};yb=0;u=z;}o[q]=mix(oa,ob,u);oy[q]=ya+(yb-ya)*u;}p=j;}
  for(int j=0;j<N;j++){Foot&t=T[s][j];V b=B(j,W(j,ballp(s,j))+o[j]);t.q=nq(ax({0,0,1},oy[j]*DEG)*t.q);t.yaw+=oy[j];t.p=b-(t.q*SO.FL[s])*SO.ball;}}
 }
 // a foot on its way is off the floor: the further from where it stood and where it will stand, the higher. (It came down early and was dragged the last tenth of a second)
 if(!only&&!air)for(int s=0;s<2;s++){std::vector<double>up(N,0);auto wb=[&](int j){return W(j,ballp(s,j));};
  for(int a=0;a<N;){if(T[s][a].c){a++;continue;}int b=a;while(b<N&&!T[s][b].c)b++;
    // it slows down before it lands
    if(b<N)for(int n=1;n<=2&&b-n>=a;n++){V q=wb(b-n)-wb(b);q.z=0;double d=len(q),m=n==1?4:12;if(d>m){V g=wb(b-n)-q*(1-m/d);g=B(b-n,g)-ballp(s,b-n);T[s][b-n].p.x+=g.x;T[s][b-n].p.y+=g.y;}}
    for(int j=a;j<b;j++){double d=1e9;if(a>0){V q=wb(j)-wb(a-1);d=std::min(d,hypot(q.x,q.y));}if(b<N){V q=wb(j)-wb(b);d=std::min(d,hypot(q.x,q.y));}if(d>1e8)d=0;double want=std::min(1.9,.3*d),low=T[s][j].p.z+sole_low(SO,s,T[s][j].q)-FLOOR;up[j]=std::max(0.,want-low);}a=b;}
  for(int j=0;j<N;j++)if(!T[s][j].c){double x=0,w=0;for(int k=-2;k<=2;k++){int q=std::clamp(j+k,0,N-1);double e=exp(-.5*k*k);x+=up[q]*e;w+=e;}T[s][j].p.z+=std::max(x/w,up[j]*.7);}}
 // how DICE's heroes put their feet (Battlefront 2, measured 1 January 2027 with tools/clips/bf2): the heel comes off first while the ball still stands,
 // 25-30 degrees in a full step, about 10 in a small one, then the toes come up a little and the foot lands nearly flat; and it skims the floor, 0.04-0.07 of its way
 if(!air&&!rolls&&!is("run")&&!is("fast")&&n!="walk"&&!is("cwalk"))for(int s=0;s<2;s++){std::vector<double>ad(N,0),ht(N,-1);auto pitch=[&](int j){return asin(cl(((T[s][j].q*SO.FL[s])*V{0,-1,0}).z,-1,1))/DEG;};
  for(int a=0;a<N;){if(T[s][a].c){a++;continue;}int b=a;while(b<N&&!T[s][b].c)b++;if(a>0&&b<N&&b-a>=3){V q=W(b,ballp(s,b))-W(a-1,ballp(s,a-1));double d=hypot(q.x,q.y);if(d>2.5&&d<48){
    double dn=std::clamp(1.1*d,4.,26.),up=std::clamp(.35*d,0.,8.),mn=0,mx=-90;int L=b-a+1;for(int j=std::max(0,a-2);j<=b;j++){double u=double(j-a+1)/L;if(u<.6)mn=std::min(mn,pitch(j));else mx=std::max(mx,pitch(j));}
    double x=std::max(0.,dn+mn),y=mx<up&&mx>-12?std::min(up-mx,up):0;const double pre=-2.5/L;
    for(int j=std::max(0,a-3);j<b;j++){if(j<a&&!T[s][j].c)continue;double u=double(j-a+1)/L;double g=u<.22?ss((u-pre)/(.22-pre)):1-ss((u-.22)/.45),h=ss((u-.5)/.25)*(1-ss((u-.78)/.22));ad[j]+=-x*g+y*h;if(j>=a){double c=std::min(2.9,.5+.045*d);ht[j]=c*(u<.45?ss(u/.45):1-.85*ss((u-.45)/.55));}}}}a=b;}
  // who goes forward or sideways never lands on his toes (theirs: -12 to 0 degrees); going backward the toes do come first
  if(!is("bst"))for(int b=1;b<N;b++){if(!T[s][b].c||T[s][b-1].c)continue;int a=b;while(a>0&&!T[s][a-1].c)a--;int e=b;while(e<N&&T[s][e].c)e++;const int L=b-a,M=e-b;if(a<1||L<3)continue;
   for(int j=a;j<e;j++){double k=j<b?ss((double(j-a)/L-.3)/.65):e>=N?1:1-ss((double(j-b)/M-.35)/.4);if(k<=0)continue;double lo=-80+72*k,p=pitch(j)+ad[j];if(p<lo)ad[j]+=lo-p;}}
  for(int j=0;j<N;j++){if(fabs(ad[j])>.05){V bl=ballp(s,j);Q q=T[s][j].q;V ya=ax({0,0,1},T[s][j].yaw*DEG)*V{1,0,0};Q p=ax(ya,ad[j]*DEG);{V f2=((p*q)*SO.FL[s])*V{0,-1,0};double now=asin(cl(f2.z,-1,1))/DEG,was=pitch(j);if((now-was)*ad[j]<0)p=ax(ya,-ad[j]*DEG);}T[s][j].q=nq(p*q);T[s][j].p=bl-(T[s][j].q*SO.FL[s])*SO.ball;}
   if(ht[j]>=0){double low=T[s][j].p.z+sole_low(SO,s,T[s][j].q)-FLOOR;if(low>ht[j])T[s][j].p.z-=low-ht[j];else if(low<ht[j]*.6)T[s][j].p.z+=ht[j]*.6-low;}}}
 // the side steps were captured from people who crouch for a ball: he stands taller, as far as both legs allow
 std::vector<double>tall(N,0);if(way){std::vector<double>h(N);for(int i=0;i<N;i++){double m=5;for(int s=0;s<2;s++){V H=R.J(F[i],s?RF:LF),D=T[s][i].p-H;double L=(R.fem+R.tib)*.955,xy=hypot(D.x,D.y);m=std::min(m,(xy<L?sqrt(L*L-xy*xy):0)+D.z);}h[i]=std::max(0.,m);}
  std::vector<double>g(N);for(int i=0;i<N;i++){g[i]=1e9;for(int k=-3;k<=3;k++)g[i]=std::min(g[i],h[std::clamp(i+k,0,N-1)]);}for(int i=0;i<N;i++){double x=0,w=0;for(int k=-6;k<=6;k++){double e=exp(-.5*k*k/6.);x+=g[std::clamp(i+k,0,N-1)]*e;w+=e;}tall[i]=x/w;}}
 for(int i=0;i<N;i++){Fr&f=F[i];double w=own(i);double edge=1;if(from)edge=std::min(edge,i/3.);edge=cl(edge);if(tall[i]>0)R.moveall(f,{0,0,tall[i]});
  for(int s=0;s<2;s++){Foot&t=T[s][i];double low=t.p.z+sole_low(SO,s,t.q)-FLOOR,z=low<0?-low:t.c?-std::min(low,4.):0;t.p.z+=z;}
  // long legs: the hips come down, not the foot off its place
  double down=0;for(int s=0;s<2;s++){V H=R.J(f,s?RF:LF);double L=(R.fem+R.tib)*.985,D=len(T[s][i].p-H);if(D>L){V q=T[s][i].p-H;double xy=hypot(q.x,q.y);double zz=xy<L?sqrt(L*L-xy*xy):0;down=std::max(down,std::min(5.,-q.z-zz));}}
  if(down>0&&(T[0][i].c||T[1][i].c))R.moveall(f,{0,0,-down});
  for(int s=0;s<2;s++){int a=s?RF:LF,A=a+3;if(a+3!=(s?RA:LA))A=s?RA:LA;R.ik(f,a,a+2,A,T[s][i].p);f.w[A].q=T[s][i].q;f.w[A].t=f.w[a+2]*R.p[A]-f.w[A].q*R.p[A];
   // the knee over the foot
   V H=R.J(f,a),K=R.J(f,a+2),E=R.J(f,A),n_=nrm(E-H);V k=(K-H)-n_*dot(K-H,n_),fd=f.w[A].q*V{0,-1,0};V fl=ax({0,0,1},T[s][i].yaw*DEG)*V{0,-1,0};(void)fd;fl=fl-n_*dot(fl,n_);if(len(k)>.4&&len(fl)>.1){double an=atan2(dot(cross(fl,k),n_),dot(fl,k))/DEG,lim=only?180:16,w2=ss((len(k)-.4)/2.);double st=0;{V H0=R.J(O[i],a),K0=R.J(O[i],a+2),E0=R.J(O[i],A),n0=nrm(E0-H0);V k0=(K0-H0)-n0*dot(K0-H0,n0),f0=ax({0,0,1},yaw(O[i].w[A].q)*DEG)*V{0,-1,0};f0=f0-n0*dot(f0,n0);st=atan2(dot(cross(f0,k0),n0),dot(f0,k0))/DEG;}
     double L2=std::max(lim,fabs(st)*w*(to||from)),in=only?180:std::max(way?22.:16.,L2*(L2>lim)),ou=only?180:std::max(5.,L2*(L2>lim));double a2=s?lf_soft(an,-in,ou,5):lf_soft(an,-ou,in,5);if(fabs(an-a2)>.2){Q r=ax(n_,(a2-an)*DEG*w2*edge);for(int b:{a,a+1,a+2}){f.w[b].q=nq(r*f.w[b].q);f.w[b].t=H+r*(f.w[b].t-H);}f.w[A].t=f.w[a+2]*R.p[A]-f.w[A].q*R.p[A];}}
   f.c[s]=T[s][i].c;
   f.w[a+1]=f.w[a];for(int b=0;b<NB;b++)if(b!=A&&R.under(b,A)){f.w[b].q=f.w[A].q;f.w[b].t=f.w[A].t;}}
  facefix(f);}
}
