// afloat gla dir sets : frames of a clip that is no jump in which a foot hangs still over the floor, before and after
#include "legfix.h"
#include <map>
int main(int ac,char**av){Rig R;if(!R.load(av[1]))return 1;std::map<std::string,std::array<int,2>>T;std::string a=av[3];size_t p;std::vector<std::string>sets;while((p=a.find(','))!=a.npos){sets.push_back(a.substr(0,p));a=a.substr(p+1);}sets.push_back(a);
 for(auto&set:sets){FILE*f=fopen((std::string(av[2])+"/"+set+".loco").c_str(),"rb");if(!f)continue;auto i4=[&]{int v;if(fread(&v,4,1,f)!=1)exit(3);return v;};int G=i4();for(int g=0;g<G;g++){char nm[16];int m[4];if(fread(nm,16,1,f)!=1)return 3;i4();int N=i4();if(fread(m,4,4,f)!=4)return 3;std::vector<float>c[3];for(auto&v:c){v.resize(N);if(fread(v.data(),4,N,f)!=(size_t)N)return 3;}std::vector<Fr>F(N),O;if(fread(F.data(),sizeof(Fr),N,f)!=(size_t)N)return 3;O=F;legfix(R,set,nm,F,{c[0],c[1],c[2]},m);
  for(int q=0;q<2;q++){auto&X_=q?F:O;int best=0;{const Sole&S=sole(R);int h[2]{};for(int i=0;i<N;i++)for(int k=0;k<2;k++){Fr&r=X_[i];int A=k?RA:LA;V P=R.J(r,A);double low=P.z+sole_low(S,k,r.w[A].q)-FLOOR;V d=i?P-R.J(X_[i-1],A):V{9,0,0};double w0=i?hypot(d.x+(c[1][i]-c[1][i-1]),-d.y+(c[0][i]-c[0][i-1])):9;h[k]=low>.5&&w0<.6?h[k]+1:0;best=std::max(best,h[k]);}}T[nm][q]=std::max(T[nm][q],best);}}fclose(f);}
 for(auto&[n,v]:T)printf("%s %d>%d  ",n.c_str(),v[0],v[1]);puts("");}
