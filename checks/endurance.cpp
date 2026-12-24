#include "../src/world.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace sim;
 static_assert(sizeof(Snapshot)<9216,"Snapshot exceeds budget");
 for(unsigned seed=1;seed<=8;seed++){
  World a={};a.start(seed);a.wood=4363;
  for(int t=0;t<360000;t++)a.step();
  printf("100 years seed %u alive %d births %u deaths %u timber %u\n",seed,a.count(),a.births(),a.deaths(),a.wood);
  assert(a.count()>0&&a.count()<=int(a.capacity())&&12+a.births()==a.count()+a.deaths());
 }
}
