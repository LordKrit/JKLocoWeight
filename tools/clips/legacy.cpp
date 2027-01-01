// what the game does today: its own run, its own friction and acceleration, a blend of 100 ms.  legacy gla out.clip idle first,count,fps run first,count,fps speed "t0:dir t1:dir ..." seconds
#include "clip.h"
int main(int ac,char**v){Rig R;if(ac<12||!R.load(v[1]))return 1;int ia=atoi(v[3]),in=atoi(v[4]);double ir=atof(v[5]);int ra=atoi(v[6]),rn=atoi(v[7]);double rr=atof(v[8]),sp=atof(v[9]);std::vector<std::pair<double,int>>ev;std::string s=v[10];for(char*t=strtok(&s[0]," ");t;t=strtok(0," ")){double a;int d;sscanf(t,"%lf:%d",&a,&d);ev.push_back({a,d});}double T=atof(v[11]);
 auto fr=[&](int a,int n,double r,double t){std::vector<X>w,z;double q=t*r;int k=(int)q;R.g.pose(a+k%n,w);R.g.pose(a+(k+1)%n,z);Fr p,o;for(int b=0;b<NB;b++){p.w[b]=w[b];o.w[b]=z[b];}return blend(R,p,o,q-k);};
 Clip c;double y=0,ve=0,yaw=0,want=0;int state=0;double st=0;Fr last=fr(ia,in,ir,0),from=last;double ch=-9;double stopt=0,stopd=0,maxv=0;for(int i=0;i<T*FPS;i++){double t=i/FPS,dt=1/FPS;int dir=0;for(auto&e:ev)if(t>=e.first)dir=e.second;
  double sv=fabs(ve);if(sv>0){double ctl=sv<100?100:sv,drop=ctl*6*dt/1.15;ve*=std::max(0.,sv-drop)/sv;}if(dir){double w=dir*sp,cur=ve*dir,add=sp-cur;if(add>0)ve+=dir*std::min(add,12*.8*dt*fabs(w));want=dir>0?0:180;}
  maxv=std::max(maxv,fabs(ve));if(!dir&&fabs(ve)>1){stopt+=dt;stopd+=fabs(ve)*dt;}y-=ve*dt;double dy=want-yaw;yaw+=cl(dy,-720*dt,720*dt);int ns=dir||fabs(ve)>=5?1:0;if(ns!=state){state=ns;st=t;from=last;ch=t;}
  Fr f=state?fr(ra,rn,rr,t-st):fr(ia,in,ir,t-st);double w=cl((t-ch)/.1);if(w<1)f=blend(R,from,f,w);last=f;Q q=ax({0,0,1},yaw*DEG);for(int b=0;b<NB;b++){f.w[b].q=nq(q*f.w[b].q);f.w[b].t=q*f.w[b].t+V{0,y,0};}c.f.push_back(f);}
 c.save(v[2]);printf("%s stops in %.2f s, %.0f units (%.2f m), top %.0f\n",v[2],stopt,stopd,stopd/36,maxv);}
