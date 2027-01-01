// Steps of a clip, the same measure for BF2 and for the weight mode. Input per frame: hips centre, ball and sole of both feet, in leg lengths, z from the floor.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdio>
struct SF{double hx,hy,hz,bx[2],by[2],low[2],pit[2],yaw[2];};   // world
struct Step{int a,b,s;double len,up,at,w0,w1,pmin,pmax,pland,turn,hz0,hz1;};
inline std::vector<Step> steps(const std::vector<SF>&F){std::vector<Step>o;int N=F.size();for(int s=0;s<2;s++){std::vector<double>v(N,0);for(int i=0;i<N;i++){int p=std::max(0,i-1),q=std::min(N-1,i+1);if(q>p)v[i]=hypot(F[q].bx[s]-F[p].bx[s],F[q].by[s]-F[p].by[s])/(q-p);}
  for(int i=0;i<N;){auto mv=[&](int j){return F[j].low[s]>.035||v[j]>.025;};if(!mv(i)){i++;continue;}int e=i;while(e<N&&mv(e))e++;int a=i-1,b=e;i=e;if(a<0||b>=N)continue;double L=hypot(F[b].bx[s]-F[a].bx[s],F[b].by[s]-F[a].by[s]);if(L<.12)continue;
   Step t{a,b,s,L,0,0,0,0,99,-99,0,0,0,0};for(int j=a;j<=b;j++){if(F[j].low[s]>t.up){t.up=F[j].low[s];t.at=double(j-a)/(b-a);}t.pmin=std::min(t.pmin,F[j].pit[s]);t.pmax=std::max(t.pmax,F[j].pit[s]);}
   auto w=[&](int j){int q=1-s;double dx=F[j].bx[s]-F[j].bx[q],dy=F[j].by[s]-F[j].by[q],d=dx*dx+dy*dy;return d<.04?NAN:((F[j].hx-F[j].bx[q])*dx+(F[j].hy-F[j].by[q])*dy)/d;};t.w0=w(a);t.w1=w(b);t.pland=F[b-1].pit[s];t.turn=remainder(F[b].yaw[s]-F[a].yaw[s],360.);t.hz0=F[a].hz;t.hz1=F[b].hz;o.push_back(t);}}return o;}
struct Sum{std::vector<double>v[11];void add(const Step&t,double dbl){double x[]={t.len,t.up,t.up/t.len,t.at,t.w0,t.w1,t.pmin,t.pmax,t.pland,double(t.b-t.a),dbl};for(int k=0;k<11;k++)if(!std::isnan(x[k]))v[k].push_back(x[k]);}
 static void head(){printf("%-22s %4s |%-17s|%-17s|%-17s|%-17s|%-17s|%-17s|%-17s|%-17s|%-17s|%-17s\n","","n"," length"," lift"," lift/length"," top at"," weight, lift-off"," weight, landing"," toes down"," toes up"," pitch landing"," frames");}
 void row(const char*n){auto q=[](std::vector<double>v,double p){if(v.empty())return double(NAN);std::sort(v.begin(),v.end());return v[size_t(p*(v.size()-1)+.5)];};printf("%-22s %4zu |",n,v[0].size());for(int k=0;k<10;k++){const char*f=k>5?"%5.0f %5.0f %5.0f|":"%5.2f %5.2f %5.2f|";printf(f,q(v[k],.1),q(v[k],.5),q(v[k],.9));}puts("");}};
