#include "../src/world.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace sim;
 for(int i=1;i<=8;i++){
  Snapshot s={};s.magic=0x474e0100;s.serial=1;
  World &w=s.world;w.start(i);
  assert(w.count()==12);
  for(int j=0;j<36000;j++){
   w.step();
   if(j%100==0){
    for(auto &p:w.people)if(p.health)assert(w.open(p.pos)&&p.health<=100);
    assert(w.count()<=50);
   }
  }
  printf("seed %d: %d alive, %d homes, %d food, %d bytes\n",i,w.count(),w.huts,w.food,int(sizeof s));
  assert(w.huts>=3&&w.count()>12);
  s.check=checksum(s);assert(valid(s));
  Snapshot t=s;t.world.step();w.step();assert(!memcmp(&t.world,&w,sizeof w));
  assert(!valid(t));
  Snapshot damaged=s;damaged.world.map[22]^=1;assert(!valid(damaged));
  World empty={};empty.start(i);for(auto &p:empty.people)p.health=0;empty.step();assert(empty.tick==0);
 }
}
