// stock frames as a clip: stock gla first count fps_of_cfg out.clip [seconds]
#include "clip.h"
int main(int ac,char**av){Rig R;R.load(av[1]);int a=atoi(av[2]),n=atoi(av[3]);double r=atof(av[4]);double sec=ac>6?atof(av[6]):n/r;Clip c;std::vector<X>w,v;for(int i=0;i<sec*FPS;i++){double t=i/FPS*r;int k=(int)t;R.g.pose(a+k%n,w);R.g.pose(a+(k+1)%n,v);Fr p,q;for(int b=0;b<NB;b++){p.w[b]=w[b];q.w[b]=v[b];}c.f.push_back(blend(R,p,q,t-k));}c.save(av[5]);}
