// a walk or run of the game (in place) as a take with travel and foot contacts.   own gla first count fps cycles out.clip [rate]
#define NOMAIN
#include "compose.cpp"
int main(int ac,char**av){R.load(av[1]);int a=atoi(av[2]),n=atoi(av[3]);double r=atof(av[4]);int cyc=atoi(av[5]);double rate=ac>7?atof(av[7]):1;int N=n/r*60/rate*cyc;Clip c;std::vector<X>w,v;for(int i=0;i<N;i++){double t=i/60.*r*rate;int k=(int)t;R.g.pose(a+k%n,w);R.g.pose(a+(k+1)%n,v);Fr p,q;for(int b=0;b<NB;b++){p.w[b]=w[b];q.w[b]=v[b];}c.f.push_back(blend(R,p,q,t-k));}
 // smooth: the stored frames are 30 a second
 for(int pass=0;pass<2;pass++){Clip d=c;for(int i=1;i+1<N;i++)d.f[i]=blend(R,blend(R,c.f[i-1],c.f[i+1],.5),c.f[i],.5);c=d;}
 auto sole=[&](const Fr&f,int s){int an=s?RA:LA;double z=1e9;for(V o:{V{0,-4.6,-4},V{0,2,-4}})z=std::min(z,(f.w[an]*(R.p[an]+o)).z);return z;};double lo=1e9;for(auto&f:c.f)for(int s=0;s<2;s++)lo=std::min(lo,sole(f,s));
 std::vector<double>sp;for(int i=0;i<N;i++)for(int s=0;s<2;s++)c.f[i].c[s]=sole(c.f[i],s)<lo+1.3;// a walk: one sole is always down
 for(int i=1;i<N;i++)for(int s=0;s<2;s++)if(c.f[i].c[s]&&c.f[i-1].c[s])sp.push_back((ballof(c.f[i],s)-ballof(c.f[i-1],s)).y*60);std::sort(sp.begin(),sp.end());double v0=sp[sp.size()/2];
 // the pace breathes with the steps: speed = what the standing foot asks for, smoothed
 std::vector<double>vy(N,v0);for(int i=1;i<N;i++){double m=0;int k=0;for(int s=0;s<2;s++)if(c.f[i].c[s]&&c.f[i-1].c[s]){m+=(ballof(c.f[i],s)-ballof(c.f[i-1],s)).y*60;k++;}if(k)vy[i]=m/k*.3+v0*.7;}double y=0;std::vector<double>s2=vy;for(int i=0;i<N;i++){double m=0,g=0;for(int k=-15;k<=15;k++){double e=exp(-.5*k*k/36.);m+=e*vy[std::clamp(i+k,0,N-1)];g+=e;}s2[i]=m/g;}for(int i=0;i<N;i++){y-=s2[i]/60;R.moveall(c.f[i],{0,y,0});}
 int fl=0;for(auto&f:c.f)fl+=!f.c[0]&&!f.c[1];printf("%s: %d frames, %.0f units/s, both feet up in %d\n",av[6],N,v0,fl);c.save(av[6]);}
