// How DICE's heroes stand and step: numbers per leg length, feet that are down only. (Times are not used: the conversion dropped frames.)
#include "mdl.h"
#include <algorithm>
static float deg(float r){return r*57.29578f;} static float wrap(float a){return remainderf(a,360);}
struct M{std::vector<float> knee,kf,fh,hip,sep,wide,lng,lean,up,pitch,drift;};
static float q(std::vector<float>v,float p){if(v.empty())return NAN;std::sort(v.begin(),v.end());return v[std::min(v.size()-1,size_t(p*(v.size()-1)+.5f))];}
static void row(const char*n,const M&m){printf("%-26s %5zu |",n,m.knee.size());auto t=[&](const std::vector<float>&v){printf(" %5.2f %5.2f %5.2f |",q(v,.1f),q(v,.5f),q(v,.9f));};auto d=[&](const std::vector<float>&v){printf(" %4.0f %4.0f %4.0f |",q(v,.1f),q(v,.5f),q(v,.9f));};d(m.knee);d(m.kf);d(m.fh);t(m.hip);t(m.sep);d(m.lean);d(m.pitch);puts("");}
int main(int c,char**v){std::map<std::string,M>T;
 printf("%-26s %5s | %-14s | %-14s | %-14s | %-17s | %-17s | %-14s | %-14s\n","(10/50/90 %)","feet","knee bend","knee off toes","foot off hips","hip height/leg","feet apart/leg","lean fwd","sole pitch");
 for(int k=1;k<c;k++){Mdl m;if(!m.open(v[k]))continue;auto B=[&](const char*n){return m.ix[std::string("ValveBiped.Bip01_")+n];};int th[2]={B("L_Thigh"),B("R_Thigh")},ca[2]={B("L_Calf"),B("R_Calf")},fo[2]={B("L_Foot"),B("R_Foot")},to[2]={B("L_Toe0"),B("R_Toe0")},hd=B("Neck1"),pe=B("Pelvis");
  std::string who=v[k];who=who.substr(who.find("anims_")+6);who=who.substr(0,who.find('.'));
  // flat foot from the block / idle stance: ankle height over toe joint
  std::vector<V>p;std::vector<Q>r;float fl=2.9f,L=0;
  for(size_t a=0;a<m.a.size();a++){auto&A=m.a[a];if(A.nf<10)continue;std::string n=A.n;std::string kind=n.find("Idle")!=n.npos?"stand":n.find("Dodge")!=n.npos?"dodge":n.find("RunLoop")!=n.npos?"run":n.find("_E_")!=n.npos||n.find("@E_")!=n.npos?"emote":n.find("Strike")!=n.npos&&n.find("Jump")==n.npos&&n.find("Landing")==n.npos?"strike":n.find("Land")!=n.npos||n.find("Jump")!=n.npos?"jump":"force";
   for(int f=0;f<A.nf-1;f++){if(!m.pose(a,f,p,r))break;m.world(p,r);L=len(p[th[0]]-p[ca[0]])+len(p[ca[0]]-p[fo[0]]);
    float z[2],fz=1e9;for(int s=0;s<2;s++){z[s]=std::min(p[to[s]].z,p[fo[s]].z-fl);fz=std::min(fz,z[s]);}
    V h=p[th[0]]-p[th[1]];float hy=deg(atan2f(-h.x,h.y)); // forward = left x up
    for(int s=0;s<2;s++){if(z[s]-fz>L*.03f)continue;V H=p[th[s]],K=p[ca[s]],E=p[fo[s]],t=p[to[s]]-E;float pit=deg(asinf((t.z+fl)/len(t)));
     V n_=(E-H)*(1/len(E-H)),kn=(K-H)-n_*dot(K-H,n_),fd{t.x,t.y,0};fd=fd-n_*dot(fd,n_);float an=deg(atan2f(dot(cross(fd,kn),n_),dot(fd,kn)))*(s?1:-1);
     for(auto&key:{kind,who+" "+kind}){M&x=T[key];x.knee.push_back(180-deg(acosf(std::max(-1.f,std::min(1.f,dot(H-K,E-K)/len(H-K)/len(E-K))))));if(len(kn)>L*.02f)x.kf.push_back(an);x.fh.push_back(wrap(deg(atan2f(t.y,t.x))-hy)*(s?-1:1));x.hip.push_back(((p[th[0]].z+p[th[1]].z)/2-fz-fl)/L);V d=p[fo[0]]-p[fo[1]];x.sep.push_back(hypotf(d.x,d.y)/L);V sp=p[hd]-p[pe];float cy=cosf(hy/57.3f),sy=sinf(hy/57.3f);x.lean.push_back(deg(atan2f(sp.x*cy+sp.y*sy,sp.z)));x.pitch.push_back(pit);}}}}}
 for(auto&[n,m]:T)row(n.c_str(),m);}
