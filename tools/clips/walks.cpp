// walks.cpp: how the feet go in the walks and runs of an animation.cfg (the game's own). walks gla animation.cfg name-part..
#include "clip.h"
#include <set>
struct A{std::string n;int f,k;double fps;};
static double wrap(double a){while(a>180)a-=360;while(a<-180)a+=360;return a;}
static double med(std::vector<double>v){if(v.empty())return 0;std::sort(v.begin(),v.end());return v[v.size()/2];}
int main(int ac,char**av){Rig R;R.load(av[1]);std::vector<A>L;FILE*f=fopen(av[2],"r");char l[512];int st1=-1;while(fgets(l,512,f)){char n[256];int a,k,o;double r;if(sscanf(l,"%255s %d %d %d %lf",n,&a,&k,&o,&r)==5&&k>0){if(!strcmp(n,"BOTH_STAND1"))st1=a;for(int i=3;i<ac;i++)if(strstr(n,av[i])){L.push_back({n,a,k,fabs(r)});break;}}}
 std::vector<X>w;int FE[2]={R.g.I("lfemurYZ"),R.g.I("rfemurYZ")},TI[2]={R.g.I("ltibia"),R.g.I("rtibia")},TA[2]={R.g.I("ltalus"),R.g.I("rtalus")};
 Q lev[2];R.g.pose(st1,w);double rest=0;for(int k=0;k<2;k++){V fw=w[TA[k]].q*V{0,-1,0};double y=atan2(fw.x,-fw.y);lev[k]=inv(ax({0,0,1},y)*Q{})*w[TA[k]].q;lev[k]=inv(lev[k]);rest+=R.g.joint(w,TA[k]).z/2;}
 double Lg=len(R.g.b[TI[0]].p-R.g.b[FE[0]].p)+len(R.g.b[TA[0]].p-R.g.b[TI[0]].p);std::set<int>seen;
 printf("%-34s frames  speed width hip  bob | toe-out L R  knee L R  roll L R  heel-up  toes-up  lift\n","");
 for(auto&a:L){if(a.f+a.k>R.g.nf)continue;if(!seen.insert(a.f).second)continue;int n=a.k;std::vector<V>an[2],kn[2],hp[2],fw[2],sd[2];std::vector<double>pz;
  for(int i=0;i<n;i++){R.g.pose(a.f+i,w);pz.push_back(R.g.joint(w,PEL).z);for(int k=0;k<2;k++){an[k].push_back(R.g.joint(w,TA[k]));kn[k].push_back(R.g.joint(w,TI[k]));hp[k].push_back(R.g.joint(w,FE[k]));Q t=w[TA[k]].q*lev[k];fw[k].push_back(t*V{0,-1,0});sd[k].push_back(t*V{1,0,0});}}
  double lo=1e9;for(int k=0;k<2;k++)for(auto&v:an[k])lo=std::min(lo,v.z);V way{};int cnt=0;std::vector<char>dn[2];for(int k=0;k<2;k++){dn[k].assign(n,0);for(int i=0;i<n;i++){V v=(an[k][(i+1)%n]-an[k][(i+n-1)%n])*.5;if(an[k][i].z<lo+1.3&&fabs(v.z)<1.2){dn[k][i]=1;way=way-v;cnt++;}}}
  if(!cnt)continue;way=way*(1./cnt);way.z=0;double sp=len(way)*a.fps/Lg,wy=atan2(way.x,-way.y)/DEG;V s=nrm(V{-way.y,way.x,0});
  double out[2][7];double W[2]={};for(int k=0;k<2;k++){double sg=k?-1:1;std::vector<double>t,q,r;double hu=-90,tu=90,hi=0;for(int i=0;i<n;i++){double p=asin(cl(-fw[k][i].z,-1,1))/DEG;hu=std::max(hu,p);tu=std::min(tu,p);hi=std::max(hi,an[k][i].z-lo);W[k]+=dot(an[k][i],s)/n;if(!dn[k][i])continue;t.push_back(sg*wrap(atan2(fw[k][i].x,-fw[k][i].y)/DEG-wy));V m=kn[k][i]-(hp[k][i]+an[k][i])*.5;q.push_back(sg*wrap(atan2(m.x,-m.y)/DEG-wy));r.push_back(asin(cl(sd[k][i].z,-1,1))/DEG);}out[k][0]=med(t);out[k][1]=med(q);out[k][2]=med(r);out[k][3]=hu;out[k][4]=tu;out[k][5]=hi/Lg;}
  double mn=1e9,mx=-1e9,me=0;for(double z:pz)mn=std::min(mn,z),mx=std::max(mx,z),me+=z/n;
  printf("%-34s %3d %5.0f  %4.2f %.2f %.2f %.3f | %4.0f %4.0f  %4.0f %4.0f  %3.0f %3.0f  %3.0f %3.0f  %3.0f %3.0f  %.2f %.2f way %.0f\n",a.n.c_str(),n,a.fps,sp,fabs(W[0]-W[1])/Lg,(me-lo)/Lg,(mx-mn)/Lg,out[0][0],out[1][0],out[0][1],out[1][1],out[0][2],out[1][2],out[0][3],out[1][3],out[0][4],out[1][4],out[0][5],out[1][5],wy);}
}
