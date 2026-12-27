#include "../src/display_profiles.h"
#include <cassert>
int main(){
 using namespace cyd;
 assert(selected(255)==STNormal && firstRun(255,false) && !firstRun(255,true));
 Profile p=STNormal;
 unsigned mask=0;
 for(unsigned i=0;i<4;i++){
  assert(selected(i)==p && !firstRun(i,false));
  mask|=1u<<((ili(p)?2:0)+inverted(p));
  p=next(p);
 }
 assert(mask==15 && p==STNormal);
 assert(released(15)==Ignore && released(100)==Cycle && released(1999)==Cycle && released(2000)==Save);
}
