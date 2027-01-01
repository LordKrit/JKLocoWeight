#include "mat.h"
int main(int c,char**v){Gla g;g.load(v[1]);printf("%d frames %d bones ofr %d pool %d\n",g.nf,g.nb,g.ofr,g.opool);std::vector<X>w,r;int f=c>2?atoi(v[2]):0;g.pose(f,w);for(int k=0;k<g.nb;k++){V p=g.b[k].p,q=g.joint(w,k);printf("%2d %-16s par %2d bind %6.1f %6.1f %6.1f  frame %6.1f %6.1f %6.1f\n",k,g.b[k].n.c_str(),g.b[k].par,p.x,p.y,p.z,q.x,q.y,q.z);}}
