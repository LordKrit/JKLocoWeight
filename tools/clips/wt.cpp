#define NOMAIN
#include "compose.cpp"
int main(){R.load("x/models/players/_humanoid/pal_f9.gla");Clip a;a.load("c/127_20.clip");Clip b=a;weight(b,1,1);for(int i=0;i<140;i+=10){auto&f=a.f[i];auto&g=b.f[i];double y=yawof(f);V fw=ax({0,0,1},y)*V{0,-1,0};V v=(R.J(a.f[i+5],PEL)-R.J(a.f[std::max(0,i-5)],PEL))*6;auto rel=[&](Fr&q,int k){return dot(R.J(q,k)-R.J(q,PEL),fw);};printf("%d speed %.0f  chest(cervical) fwd %+.2f  hand fwd %+.2f L %+.2f\n",i,dot(v,fw),rel(g,CER)-rel(f,CER),rel(g,RHA)-rel(f,RHA),rel(g,LHA)-rel(f,LHA));}}
