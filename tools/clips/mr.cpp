#define NOMAIN
#include "compose.cpp"
int main(){R.load("x/models/players/_humanoid/pal_f9.gla");Clip s1,st;s1.load("c/st_stand1.clip");st.load("c/st_staffst.clip");for(auto&f:s1.f)armfrom(f,st.f[0],true,0,0,st.f[0]);s1.save("st2/maul_rest.clip");}
