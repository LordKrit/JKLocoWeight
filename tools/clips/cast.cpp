// the film cast: every one with takes, stance and habits of his own.   cast gla who outdir
#define NOMAIN
#include "compose.cpp"
struct Take{const char*n;double a,b,rate,st;int lb=22;};
struct Who{const char*id;Take walk,walk2;Take start,loop,loop2;Take stop;Take skid;Take piv;Take ploop,pstop;
 const char*rest,*guard,*guard2,*armr,*arml;   // stands relaxed, guard after a run, guard after a sprint, arm poses while moving
 double keepr,keepl,wl;   // how much of the captured swing stays, how much the left arm follows its pose
 double lean,hunch,bob,drop;   // trunk forward (deg), round back (deg), share of the up and down that stays, hips lower
 double g,heavy;double blade;double Trun,Tskid,Twalk;double carm;double glide=1;bool two=false;};
static const Who W[]={
 {"obi",{"104_02",0,400,1.0,1},{},{"104_53",36,149,1.08,1.08},{"127_06",30,86,1.14,1.12},{"127_06",30,86,1.14,1.12},{"104_56",0,128,1.1,1.14},{"127_19",0,120,1.12,1.14},{"143_42",82,214,1.06,1},{"127_06",30,86,1.12,1.1},{"104_56",0,128,1.1,1.12},"obi_st","obi_st2","obi_st","obi_run2","",.22,1,0, 2,0,1,0, .8,1.05,41,.75,.8,.9,.7},
 {"ani",{"82_09",335,646,1.06,1.06},{},{"104_54",24,124,1.06,1.1},{"127_06",30,86,1.16,1.18},{"127_06",30,86,1.16,1.18},{"127_17",0,104,1.12,1.18},{"128_07",0,80,1.1,1.2,7},{"143_42m",82,214,1.08,1.04},{"127_06",30,86,1.14,1.16},{"127_17",0,104,1.1,1.16},"ani_st","ani_st4","ani_st4","ani_run","",.2,.95,0, -3,0,1,0, .85,1.2,40,.7,.75,.9,.7},
 {"mace",{"104_44",118,520,1.05,1.05},{},{"143_03",50,119,1.02,1.08},{"104_09",0,54,1.12,1.16},{"104_09",0,54,1.12,1.16},{"104_57",0,132,1.08,1.14},{"128_05",0,54,1.02,1.14,7},{"143_42",82,214,1.0,1.02},{"104_09",0,54,1.12,1.14},{"104_57",0,132,1.08,1.12},"mace_st","mace_st3","mace_st3","gen_run2","",.2,.8,0, -1,0,.9,0, .75,1.25,41,.8,.8,1.0,.7},
 {"vader",{"104_28",30,284,.86,1.0},{},{"104_28",44,170,1.3,1.32},{"vrun",0,140,1,1},{"vrun",0,140,1,1},{"104_28",120,284,1.22,1.36,40},{"104_28",150,284,1.5,1.45,30},{"142_04",405,610,1.55,1.5},{"vrun",0,100,1,1},{"104_28",120,284,1.22,1.36,40},"vad_st","vad_st","vad_st3","vad_run2","vad_run2",.3,.7,1, 0,0,1,0, .75,2.0,41,1.0,1.0,1.1,.5},
 {"sid1",{"104_35",80,490,1.0,.9},{},{"104_08",30,157,1.0,.92},{"104_10",0,52,1.02,.94},{"104_10",0,52,1.02,.94},{"104_10",0,160,1.0,.92},{"16_08",0,112,1.0,1.0},{"143_42",82,214,.94,.94},{"104_10",0,52,1.02,.92},{"104_10",0,160,1.0,.9},"pal_st","pal_st","pal_st","pal_run","pal_run",.1,.1,.92, -7,3,.4,0, .5,1.5,0,1.0,1.0,1.0,.35,.5},
 {"sid3",{"136_01",60,420,1.12,1.0},{"16_33",0,150,1.0,1.0},{"104_55",92,212,1.14,1.12},{"127_06",0,86,1.24,1.16},{"127_06",0,86,1.24,1.16},{"128_06",0,58,1.0,1.16,7},{"128_07",0,80,1.18,1.2,7},{"143_42m",82,214,1.16,1.04},{"127_06",0,86,1.24,1.14},{"128_06",0,58,1.0,1.14,7},"pal_st2","pal_st4","pal_st2","gen_run2","",.22,1.05,0, 6,9,1,2.5, .95,.95,40,.6,.8,.9,.8},
 {"maul",{"16_31",20,150,1.05,1},{"16_34",0,150,1.05,1},{"127_03",24,140,1.12,1.12},{"127_06",30,86,1.22,1.2},{"127_06",30,86,1.22,1.2},{"127_20",0,122,1.22,1.2},{"127_19",0,120,1.2,1.2},{"143_42",82,214,1.12,1},{"127_06",30,86,1.22,1.2},{"127_20",0,122,1.22,1.2},"maul_rest","maul_st","maul_st","maul_run","",.16,1,0, 0,0,1,0, .8,1.0,49,.8,1.0,.9,.45,1,true},
 {"plag",{"16_31",20,150,.95,1},{"16_34",0,150,.95,1},{"127_03",24,140,1.0,1.05},{"127_06",30,86,1.06,1.1},{"127_06",30,86,1.06,1.1},{"127_18",0,112,1.06,1.1},{"127_05",0,176,1.05,1.14},{"143_42",82,214,1.0,1},{"127_06",30,86,1.06,1.1},{"127_18",0,112,1.06,1.1},"plag_st","plag_st","plag_st","plag_st","plag_st",.3,.3,.45, 0,0,1,0, .65,1.5,0,1.0,.95,.9,.6},
 {"yoda",{"142_07",139,560,1.5,1.1},{"142_07",1050,1290,1.5,1.1},{"104_54",24,124,1.3,.9},{"127_06",0,86,1.42,.92},{"127_06",0,86,1.42,.92},{"128_08",0,76,1.2,.95,7},{"127_20",0,118,1.4,1.05},{"143_42",82,214,1.34,.86},{"127_06",0,86,1.42,.9},{"128_08",0,76,1.2,.92,7},"yoda_stick","yoda_st","yoda_st","yoda_run","yoda_run",.25,.4,.8, 4,5,1.15,1.5, .9,.75,52,.55,.6,.8,.8},
};
static Clip cutt(const Take&t){return cut(t.n,t.a,t.b,t.rate,t.st);}
static void lam(Fr&f,int b,double deg){Q Y=ax({0,0,1},yawof(f));R.turn(f,b,ax(Y*V{1,0,0},deg*DEG));}   // + = forward
// one foot steps so that both stand as in the stance p; the hips follow.  returns the last frame of the step
static int stepin(Clip&c,int i0,const Fr&p,int len_,double lift,double head,int prefer=-1){int N=c.f.size();if(i0+len_+8>=N)return i0;const Fr&e=c.f[i0];Q Yr=ax({0,0,1},head);V A[2]={R.J(e,LA),R.J(e,RA)},S[2]={Yr*R.J(p,LA),Yr*R.J(p,RA)},H=R.J(e,PEL),P=Yr*R.J(p,PEL);
 // the foot that carries less moves; try both and take the one with the shorter way for the hips
 double w[2];V T[2],HT[2];for(int m=0;m<2;m++){int k=1-m;V o=A[k]-S[k];o.z=0;T[m]=S[m]+o;HT[m]=P+o;w[m]=hypot(HT[m].x-H.x,HT[m].y-H.y)+.35*hypot(T[m].x-A[m].x,T[m].y-A[m].y);}
 int m=prefer>=0?prefer:w[0]<w[1]?0:1,k=1-m;double way=hypot(T[m].x-A[m].x,T[m].y-A[m].y);printf("   step into the stance: %s foot, %.1f units, at %d\n",m?"right":"left",way,i0);if(way<2)return i0;
 int an[2]={LA,RA},hf[2]={LF,RF};Q Fm=nq(Yr*p.w[an[m]].q),Fk=nq(Yr*p.w[an[k]].q);V bk=ballof(e,k);V d=HT[m]-H;d.z=0;std::vector<Fr>src(c.f.begin(),c.f.end());
 for(int i=i0-10;i<N;i++){Fr&f=c.f[i];const Fr&o=src[i];double t=(i-i0)/(double)len_,wp=ss((i-i0+10)/(double)(len_+16)),wf=ss(cl(t)),wk=ss((i-i0+4)/(double)(len_+8));V a[2]={R.J(o,LA),R.J(o,RA)};Q q[2]={o.w[LA].q,o.w[RA].q};
  // the standing foot turns on its ball
  Q kq=slerp(q[k],Fk,wk);V ba=o.w[an[k]]*(R.p[an[k]]+ball);V ka=ba-kq*ball;V ma=i<i0?a[m]:mix(a[m],T[m],wf);if(t>0&&t<1)ma.z+=lift*4*t*(1-t)*(1-.25*t);Q mq=i<i0?q[m]:slerp(q[m],Fm,wf);
  R.moveall(f,d*wp);V tg[2];tg[k]=ka;tg[m]=ma;Q tq[2];tq[k]=kq;tq[m]=mq;for(int s=0;s<2;s++){int h=hf[s];f.w[an[s]].q=tq[s];f.w[an[s]].t=R.J(f,an[s])-tq[s]*R.p[an[s]];V cur=f.w[h+2]*(R.p[an[s]]);f.w[an[s]].t=cur-tq[s]*R.p[an[s]];R.ik(f,h,h+2,an[s],tg[s]);f.w[h+1]=f.w[h];}
  if(i>=i0){f.c[k]=1;f.c[m]=t<=.04||t>=.96;}}
 return i0+len_;}
static void rz(Clip&c,double a){Q q=ax({0,0,1},a);V o=R.J(c.f[0],PEL);for(auto&f:c.f)rig(f,q,o,{});}
static void face0(Clip&c){rz(c,-yawof(c.f[0]));}
static Clip rev(const Clip&c){Clip o=c;std::reverse(o.f.begin(),o.f.end());return o;}
// eyes on somebody: the head turns first, neck and chest take their share.  want = direction in the world
static void look(Clip&c,double want,int i0,int dur,int i1=1<<30,double part=1,double dir=0){for(int i=std::max(0,i0);i<(int)c.f.size();i++){double w=ss((i-i0)/(double)dur)*(1-ss((i-i1)/30.))*part;if(w<=0)continue;Fr&f=c.f[i];auto yb=[&](int b){V d=f.w[b].q*V{0,-1,0};return atan2(d.x,-d.y);};double ch=yb(THO),dr=remainder(want-ch,2*PI);if(dir*dr<0&&fabs(dr)>95*DEG)dr+=dir>0?2*PI:-2*PI;double d=cl(dr,-78*DEG,78*DEG),hd=remainder(yb(CRA)-ch,2*PI);
  double add=(d-hd)*w,mid=cl(d,-60*DEG,60*DEG)*.18*w;V up{0,0,1};R.turn(f,THO,ax(up,mid));R.turn(f,CER,ax(up,(add-mid)*.38));R.turn(f,CRA,ax(up,(add-mid)*.62));facefix(f);}}
// turns on the spot from the pose a into the pose b (both clips stand), by `yaw`.  times in frames at 60: eyes and head 0, chest 6, hips 12, first foot 14, second 30, times k
static Clip swivel(const Clip&a,const Clip&b,double yaw,double wait,double k,double tail,double dip,double back,double lift){Clip o;int N=(wait+tail)*60+60*k;int i0=wait*60;const Fr&A=a.f[0],&B=b.f[0];double ya=yawof(A),yb=yaw+yawof(B),tot=remainder(yb-ya-yaw,2*PI)+yaw;V pa=R.J(A,PEL);Q Z=ax({0,0,1},yaw);V pb=pa;pb.z=R.J(B,PEL).z;pb=pb+Z*V{0,back,0};V ob=R.J(B,PEL);ob.z=0;V pb0=pb;pb0.z=0;
 V fa[2]={R.J(A,LA),R.J(A,RA)},fb[2];Q qa[2]={A.w[LA].q,A.w[RA].q},qb[2];for(int s=0;s<2;s++){fb[s]=Z*(R.J(B,s?RA:LA)-ob)+pb0;qb[s]=nq(Z*B.w[s?RA:LA].q);}int first=yaw<0?1:0;double rel0[2];for(int s=0;s<2;s++){auto yf=[&](Q q){V d=q*V{0,-1,0};return atan2(d.x,-d.y);};rel0[s]=remainder(yf(qb[s])-yf(qa[s])-yaw,2*PI)+yaw;if(fabs(rel0[s])>PI*1.25)rel0[s]-=2*PI*(rel0[s]>0?1:-1);}
 for(int i=0;i<N;i++){double t=(i-i0)/k;double wp=ss((t-12)/36.),wc=ss((t-6)/36.),wa=ss((t-14)/40.);
  Fr p=a.f[std::min((int)a.f.size()-1,i)],q=b.f[std::min((int)b.f.size()-1,std::max(0,i-i0))];rig(p,ax({0,0,1},-yawof(p)),{},{});rig(q,ax({0,0,1},-yawof(q)),{},{});V cp=R.J(p,PEL),cq=R.J(q,PEL);R.moveall(p,-cp);R.moveall(q,-cq);Fr f=blend(R,p,q,wa);
  double y=ya+tot*wp;rig(f,ax({0,0,1},y),{},{});V c=mix(pa,pb,wp);c.z=mix(cp,cq,wa).z;c.z-=dip*sin(PI*cl((t-8)/44.));
  double tf[2][2];tf[first][0]=14;tf[first][1]=32;tf[1-first][0]=30;tf[1-first][1]=50;
  // weight goes over the foot that stands
  auto at=[&](int s){return ss((t-tf[s][0])/(tf[s][1]-tf[s][0]));};V fp[2];Q fq[2];bool up[2];for(int s=0;s<2;s++){double u=at(s),l=cl((t-tf[s][0])/(tf[s][1]-tf[s][0]));up[s]=l>.03&&l<.97;Q q0=qa[s];
    double pre=cl(remainder((y-ya),2*PI)*(1-0),-32*DEG,32*DEG)*(l<=0?1:1-ss(l));   // the standing foot gives way on its ball
    V ba=fa[s]+q0*ball;Q q1=nq(ax({0,0,1},pre)*q0);V a1=ba-q1*ball;fp[s]=mix(a1,fb[s],u);fp[s].z+=lift*4*l*(1-l);double rel=rel0[s]-pre;fq[s]=u>=1?qb[s]:nq(ax({0,0,1},rel*u)*slerp(q1,nq(ax({0,0,1},-rel)*qb[s]),u));}
  {V m=(fp[0]+fp[1])*.5;double sh=0;if(up[first])sh=1;V st=up[first]?fp[1-first]:up[1-first]?fp[first]:m;static V vs;if(i==0)vs={};V w=(st-m)*.45;w.z=0;(void)sh;vs=vs+(w-vs)*.12;c=c+vs;}
  R.moveall(f,c);double tw=remainder(tot*(wc-wp),2*PI);R.turn(f,L2,ax({0,0,1},tw*.45));R.turn(f,THO,ax({0,0,1},tw*.55));facefix(f);
  for(int s=0;s<2;s++){int h=s?RF:LF,an=h+3;f.w[an].q=fq[s];f.w[an].t=f.w[h+2]*R.p[an]-fq[s]*R.p[an];R.ik(f,h,h+2,an,fp[s]);f.w[h+1]=f.w[h];f.c[s]=!up[s];}o.f.push_back(f);}
 look(o,yaw,i0,(int)(16*k+4),1<<30,1,yaw<0?-1:1);return o;}
int main(int ac,char**av){if(ac<4||!R.load(av[1]))return 1;const Who*h=0;for(auto&w:W)if(!strcmp(w.id,av[2]))h=&w;if(!h)return 2;const Who*whoami=h;std::string o=av[3];auto S=[&](const char*n){Clip c;if(!c.load(std::string("st2/")+n+".clip")){fprintf(stderr,"no %s\n",n);exit(1);}return c;};
 Clip rest=S(h->rest),g1=S(h->guard),g2=S(h->guard2);Fr ar=meanpose(S(h->armr)),al=ar;bool L=true;al=meanpose(S(h->arml[0]?h->arml:h->armr));rarmw=h->carm;
 auto finish=[&](Clip&c,double t0,double T,const char*n,bool idle,const Clip&st,double hipw,int step,bool air=false,double hd=NAN){int N0=c.f.size();(void)N0;nail(c);for(auto&f:c.f){hinge(f,false);hinge(f,true);}
  // the way he came: that is where the opponent stands
  double head=0;{int i=t0*60;auto v=[&](int i){V d=R.J(c.f[i],PEL)-R.J(c.f[i-6],PEL);d.z=0;return d*10;};while(i>40&&len(v(i))<45)i--;V d=R.J(c.f[i],PEL)-R.J(c.f[std::max(0,i-34)],PEL);head=atan2(d.x,-d.y);}if(!std::isnan(hd))head=hd;
  if(step>0)stepin(c,(int)(t0*60),st.f[0],step,3.2,head);int N=c.f.size();Fr mean=meanpose(c);double hz=R.J(st.f[0],PEL).z;
  // a gliding walk: the heels stay low under the robe
  if(h->glide<1&&!air){for(auto&f:c.f){for(int q=0;q<2;q++){int hh=q?RF:LF,an=hh+3;V T=R.J(f,an);double lo=FLOOR+ANK,ex=T.z-lo;if(ex<=0)continue;double k=ex/(ex+3);T.z=lo+ex*(1-(1-h->glide)*k);Q a=f.w[an].q;Q flat=ax({0,0,1},yawof(f));f.w[an].q=slerp(a,flat,(1-h->glide)*k*.7);f.w[an].t=R.J(f,hh+2)+f.w[hh+2].q*(R.p[an]-R.p[hh+2])-f.w[an].q*R.p[an];R.ik(f,hh,hh+2,an,T);f.w[hh+1]=f.w[hh];}}}
  // up and down of the hips
  if((h->bob!=1||h->drop)&&!air){std::vector<double>z(N),s(N);for(int i=0;i<N;i++)z[i]=R.J(c.f[i],PEL).z;for(int i=0;i<N;i++){double a=0,w=0;for(int k=-24;k<=24;k++){double e=exp(-.5*k*k/64.);a+=e*z[std::clamp(i+k,0,N-1)];w+=e;}s[i]=a/w;}for(int i=0;i<N;i++){double t=i/60.,mv=1-ss((t-t0)/T);if(idle)mv*=ss((t-.2)/.5);double dz=((s[i]+(z[i]-s[i])*h->bob)-z[i]-h->drop)*mv;Fr&f=c.f[i];V a[2]={R.J(f,LA),R.J(f,RA)};R.moveall(f,{0,0,dz});for(int q=0;q<2;q++){int hh=q?RF:LF;R.ik(f,hh,hh+2,hh+3,a[q]);f.w[hh+1]=f.w[hh];}}}
  for(int i=0;i<N;i++){double t=i/60.;double mv=1-ss((t-t0)/T);if(idle)mv*=ss((t-.15)/.55);Fr&f=c.f[i];
   if(mv>0){lam(f,L1,h->lean*.4*mv);lam(f,L2,(h->lean*.3+h->hunch*.4)*mv);lam(f,THO,(h->lean*.3+h->hunch*.6)*mv);lam(f,CER,-(h->lean*.5+h->hunch*.6)*mv);lam(f,CRA,-(h->lean*.35+h->hunch*.35)*mv);facefix(f);}
   armfrom(f,ar,true,(h->blade?1:h->wl)*mv,h->keepr,mean);armfrom(f,al,false,(h->arml[0]?h->wl:1)*mv,h->keepl,mean);
   double s=ss((t-t0)/T);const Clip*q=&st;if(idle&&1-ss((t-.1)/.6)>s){s=1-ss((t-.1)/.6);q=&rest;}bool first=q==&rest&&t<t0;if(s>0)settle(f,q->f[first?std::min((int)q->f.size()-1,i):std::min((int)q->f.size()-1,std::max(0,(int)((t-t0)*60)))],s,first?hipw*.5:hipw,0,first?-1e9:hz,first?-99:head);}
  look(c,head,(int)((t0-.1)*60),30,1<<30,.9);   // and then his eyes are on the man in front of him
  weight(c,h->g,h->heavy);life(c,std::max(0,(int)((t0+T*.6)*60)),h->heavy>1.6?.7:1.0);nail(c);if(h->blade)saber(c,h->blade,h->two);out(c,o+"/"+n+".clip");};
 auto end=[&](const Clip&c){return c.f.size()/60.;};
 if(getenv("GAME")){
#include "game.inc"
 }
 bool V_=!strcmp(h->id,"vader");{printf("%s run\n",h->id);Clip c=cutt(h->start);join(c,cutt(h->loop),18,28,14,"run");if(!V_)join(c,cutt(h->loop2),22,24,14,"run");if(c.f.size()<165&&!V_)join(c,cutt(h->loop),22,24,14,"run");join(c,cutt(h->stop),24,h->stop.lb,16,"stop");
  // he stands when the hips are slower than 12 units a second
  auto still=[&](const Clip&c){int i=c.f.size()-7;while(i>10){V d=R.J(c.f[i+6],PEL)-R.J(c.f[i],PEL);if(hypot(d.x,d.y)*10>22)break;i--;}return i;};
  int k=still(c);c.f.resize(std::min((int)c.f.size(),k+10));double t=k/60.;hold(c,1.5);finish(c,t-.1,h->Trun,"run",true,g1,1,26);
  printf("%s sprint\n",h->id);c=V_?cut("vfast",0,118):cutt(h->loop);if(!V_)join(c,cutt(h->loop2),22,24,14,"run");if(c.f.size()<100)join(c,cutt(h->loop),22,24,14,"run");join(c,cutt(h->skid),24,std::min(16,h->skid.lb),14,"stop");k=still(c);c.f.resize(std::min((int)c.f.size(),k+10));t=k/60.;hold(c,1.5);finish(c,t-.08,h->Tskid,"sprint",false,g2,1,26);
  printf("%s walk\n",h->id);c=cutt(h->walk);if(h->walk2.n)join(c,cutt(h->walk2),40,40,18,"stop");k=still(c);k=std::max(k,60);c.f.resize(std::min((int)c.f.size(),k+12));t=k/60.;hold(c,1.2);Who wk=*h,*hk=(Who*)h;if(V_){wk.lean=-7;h=&wk;}finish(c,t-.05,h->Twalk,"walk",true,rest,.8,0);h=hk;
  printf("%s pivot\n",h->id);if(V_){c=cut("vrun",0,92);join(c,cutt(h->piv),30,24,16,"turn");join(c,cut("vrun",0,120),30,46,16,"run");}else{c=cutt(h->piv);join(c,cutt(h->ploop),24,26,14,"run");}if(c.f.size()<150&&!V_)join(c,cutt(h->ploop),22,24,14,"run");join(c,cutt(h->pstop),24,h->pstop.lb,16,"stop");k=still(c);c.f.resize(std::min((int)c.f.size(),k+10));t=k/60.;hold(c,1.2);finish(c,t-.1,h->Trun,"pivot",false,g1,1,26);}
 double tk=!strcmp(h->id,"vader")?1.3:!strcmp(h->id,"sid1")?1.25:!strcmp(h->id,"mace")?1.1:!strcmp(h->id,"yoda")?.72:!strcmp(h->id,"plag")?1.25:!strcmp(h->id,"maul")?.82:!strcmp(h->id,"sid3")?.85:1;bool heavyj=tk>1.05;
 auto done=[&](Clip&c,const char*n){weight(c,h->g,h->heavy);life(c,0,.8);nail(c);if(h->blade)saber(c,h->blade,h->two);out(c,o+"/"+n+".clip");};
 printf("%s turns\n",h->id);{Clip c=swivel(rest,rest,-88*DEG,.7,tk*1.55,1.3,1.2,0,1.8);done(c,"face");}
 {const Clip&gg=!strcmp(h->id,"vader")?g2:g1;auto yf=[&](const Fr&f,int b){V d=f.w[b].q*V{0,-1,0};return atan2(d.x,-d.y);};double best=1e9,side=-1;for(double sg:{-1.,1.}){double m=0;for(int b:{LA,RA,PEL})m=std::max(m,fabs(remainder(yf(gg.f[0],b)-yf(rest.f[0],b),2*PI)+sg*176*DEG));if(m<best-10*DEG){best=m;side=sg;}}printf("   turns over his %s, most %.0f deg\n",side<0?"right":"left",best/DEG);Clip c=swivel(rest,gg,side*176*DEG,.7,tk*.92,1.5,3.2,5,3);done(c,"spot");}
 {printf("%s crouch\n",h->id);double r=1.1/sqrt(tk);Clip d=cut("136_09",38,300,r,1);face0(d);Clip c=d;Clip up=rev(cut("136_09",40,122,r*1.05,1));join(c,up,40,14,20,"up");Fr l=c.f.back();double t=c.f.size()/60.;for(int i=0;i<60;i++)c.f.push_back(l);
  Who keep=*h;Who w2=*h;w2.lean=h->lean*.5;w2.hunch=h->hunch*.4;w2.drop=4.5;h=&w2;finish(c,t-.45,.8,"crouch",true,rest,.8,0,false,0);h=&keep;(void)keep;h=whoami;}
 {printf("%s jump\n",h->id);Clip c=cut(heavyj?"16_01":"16_03",heavyj?22:42,heavyj?140:176,heavyj?1.0/sqrt(tk*.9):1.05/sqrt(tk),1);face0(c);double t=c.f.size()/60.;Fr l=c.f.back();for(int i=0;i<66;i++)c.f.push_back(l);finish(c,t-.42,.6,"jump",true,g1,1,24,true,0);}
 {printf("%s leap\n",h->id);Clip c=cutt(h->loop);if(V_){c=cut("vrun",0,96);join(c,cut("127_27",14,84,.96,1.1),34,16,14,"leap");join(c,cut("vrun",0,100),8,46,16,"walk on");}else join(c,cut(heavyj?"127_27":"127_25",0,heavyj?88:82,heavyj?1.02:1.08,h->loop.st),22,12,12,"leap");join(c,cutt(h->stop),14,h->stop.lb,14,"stop");int k=c.f.size()-7;auto still=[&](const Clip&c){int i=c.f.size()-7;while(i>10){V d=R.J(c.f[i+6],PEL)-R.J(c.f[i],PEL);if(hypot(d.x,d.y)*10>22)break;i--;}return i;};k=still(c);c.f.resize(std::min((int)c.f.size(),k+10));double t=k/60.;hold(c,1.3);finish(c,t-.1,h->Trun,"leap",false,g1,1,26,true);}
 (void)end;}
