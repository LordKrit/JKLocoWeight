// Source engine .mdl animation reader (v44-49): bones, sequences, movement, compressed frames
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <iterator>
struct V{float x=0,y=0,z=0;}; struct Q{float x=0,y=0,z=0,w=1;};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};} inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
inline float len(V a){return sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);} inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Q mul(Q a,Q b){return{a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
inline V rot(Q q,V v){V u{q.x,q.y,q.z};V t=cross(u,v)*2;return v+t*q.w+cross(u,t);}
inline Q euler(float rx,float ry,float rz){float sy=sinf(rz/2),cy=cosf(rz/2),sp=sinf(ry/2),cp=cosf(ry/2),sr=sinf(rx/2),cr=cosf(rx/2);
 return{sr*cp*cy-cr*sp*sy,cr*sp*cy+sr*cp*sy,cr*cp*sy-sr*sp*cy,cr*cp*cy+sr*sp*sy};}
struct Mdl{
 std::vector<uint8_t>d; const uint8_t*p=nullptr; int nb=0;
 template<class T>T g(long o)const{T t;memcpy(&t,p+o,sizeof t);return t;} int i(long o)const{return g<int>(o);} float f(long o)const{return g<float>(o);}
 struct Bone{std::string n;int par;V pos;Q q;float rot[3],ps[3],rs[3];}; std::vector<Bone>b; std::map<std::string,int>ix;
 struct Anim{std::string n;float fps;int fl,nf,nm;long at;}; std::vector<Anim>a;
 struct Seq{std::string n,act;int fl,nbl,a0;std::vector<int> an;}; std::vector<Seq>s;
 bool open(const char*fn){std::ifstream in(fn,std::ios::binary);d.assign(std::istreambuf_iterator<char>(in),{});if(d.size()<400)return 0;p=d.data();
  nb=i(156);long o=i(160);for(int k=0;k<nb;k++,o+=216){Bone t;t.n=(const char*)p+o+i(o);t.par=i(o+4);t.pos=g<V>(o+32);t.q=g<Q>(o+44);for(int c=0;c<3;c++){t.rot[c]=f(o+60+4*c);t.ps[c]=f(o+72+4*c);t.rs[c]=f(o+84+4*c);}ix[t.n]=k;b.push_back(t);}
  int n=i(180);o=i(184);for(int k=0;k<n;k++,o+=100)a.push_back({(const char*)p+o+i(o+4),f(o+8),i(o+12),i(o+16),i(o+20),o});
  n=i(188);o=i(192);for(int k=0;k<n;k++,o+=212){Seq t;t.n=(const char*)p+o+i(o+4);t.act=(const char*)p+o+i(o+8);t.fl=i(o+12);t.nbl=i(o+56);int ai=i(o+60);for(int c=0;c<t.nbl;c++)t.an.push_back(g<short>(o+ai+2*c));t.a0=t.an.empty()?-1:t.an[0];s.push_back(t);}return 1;}
 float val(long v,int fr)const{ // mstudioanimvalue_t run list
  int k=fr;while(p[v+1]<=k){k-=p[v+1];if(!p[v+1])return 0;v+=2*(p[v]+1);}
  return p[v]>k?g<short>(v+2*(k+1)):g<short>(v+2*p[v]);}
 // local pose of every bone; false when the frames sit in an .ani file
 bool pose(int A,int fr,std::vector<V>&P,std::vector<Q>&R)const{const Anim&t=a[A];long o=t.at;P.resize(nb);R.resize(nb);bool del=t.fl&4;
  for(int k=0;k<nb;k++){P[k]=del?V{}:b[k].pos;R[k]=del?Q{}:b[k].q;}
  int sf=i(o+84);long e;if(sf){int sec;if(t.nf>sf&&fr==t.nf-1){fr=0;sec=t.nf/sf+1;}else{sec=fr/sf;fr-=sec*sf;}long q=o+i(o+80)+8*sec;if(i(q))return 0;e=o+i(q+4);}else{if(i(o+52))return 0;e=o+i(o+56);}
  if(t.fl&0x40)return 1;
  for(;;){int bn=p[e],fl=p[e+1];int nx=g<short>(e+2);if(bn==255)break;long q=e+4;
   if(fl&2){uint16_t x=g<uint16_t>(q),y=g<uint16_t>(q+2),z=g<uint16_t>(q+4);Q r{(x-32768)/32768.f,(y-32768)/32768.f,((z&0x7fff)-16384)/16384.f,0};float w=1-r.x*r.x-r.y*r.y-r.z*r.z;r.w=sqrtf(w>0?w:0);if(z&0x8000)r.w=-r.w;R[bn]=r;q+=6;}
   if(fl&0x20){uint64_t v=g<uint64_t>(q);Q r{(int(v&0x1fffff)-1048576)/1048576.5f,(int(v>>21&0x1fffff)-1048576)/1048576.5f,(int(v>>42&0x1fffff)-1048576)/1048576.5f,0};float w=1-r.x*r.x-r.y*r.y-r.z*r.z;r.w=sqrtf(w>0?w:0);if(v>>63)r.w=-r.w;R[bn]=r;q+=8;}
   if(fl&1){auto h=[&](long z){uint16_t v=g<uint16_t>(z);int m=v&1023,x=v>>10&31;float r=x?ldexpf(1+m/1024.f,x-15):ldexpf(m/1024.f,-14);return v>>15?-r:r;};P[bn]={h(q),h(q+2),h(q+4)};q+=6;}
   if(fl&8){float r[3];for(int c=0;c<3;c++){int w=g<short>(q+2*c);r[c]=(w?val(q+w,fr)*b[bn].rs[c]:0)+(fl&0x10?0:b[bn].rot[c]);}R[bn]=euler(r[0],r[1],r[2]);q+=6;}
   if(fl&4){float r[3];float bp[3]={b[bn].pos.x,b[bn].pos.y,b[bn].pos.z};for(int c=0;c<3;c++){int w=g<short>(q+2*c);r[c]=(w?val(q+w,fr)*b[bn].ps[c]:0)+(fl&0x10?0:bp[c]);}P[bn]={r[0],r[1],r[2]};}
   if(!nx)break;e+=nx;}
  return 1;}
 void world(std::vector<V>&P,std::vector<Q>&R)const{for(int k=0;k<nb;k++)if(b[k].par>=0){P[k]=P[b[k].par]+rot(R[b[k].par],P[k]);R[k]=mul(R[b[k].par],R[k]);}}
 // root movement stored apart from the frames
 V move(int A,float fr,float*yaw=nullptr)const{const Anim&t=a[A];V r;float y=0;long o=t.at+i(t.at+24);int from=0;for(int k=0;k<t.nm;k++,o+=44){int end=i(o);float v0=f(o+8),v1=f(o+12),an=f(o+16);V dir=g<V>(o+20),pos=g<V>(o+32);(void)v0;(void)v1;(void)dir;
   if(fr>=end){r=pos;y=an;from=end;}else{float u=(fr-from)/(end-from);float d_=v0*u+.5f*(v1-v0)*u*u;r=r+dir*d_;y=y*(1-u)+an*u;break;}}if(yaw)*yaw=y;return r;}
};
