#include "../src/personality.h"
namespace prior {using sim::bias;}
#define sim prior
#include "v040.h"
#undef sim
#include "../src/world.h"
#include <cassert>
#include <cstdio>
#include "compare.h"
int main(){
 prior::Snapshot original={};original.magic=0x474e0300;original.serial=555;
 auto &old=original.world;old.start(0x509ee113);
 old.wood=4548;old.food=368;old.tick=48700;old.age.discoveries=255;
 old.meet(77,3);old.depart();assert(old.age.leader);
 original.check=prior::checksum(original);
 sim::Snapshot current={};
 assert(sim::fromV3(&original,sizeof original,current));
 auto &w=current.world;
 assert(same7(old,current)&&current.serial==555&&sim::valid(current));
 original.check++;assert(!sim::fromV3(&original,sizeof original,current));
 assert(!w.eligible(11)&&w.eligible(8));
 w.visit(77,3,4096,7);assert(w.known(12)&&w.gift[0]==13&&w.met==1);
 unsigned n=w.events;w.visit(77,3,8191,3);assert(w.events==n&&w.story[0]==7&&!w.known(8));
 w.visit(w.seed,3,8191,7);w.visit(0,0,1,1);w.visit(22,0,8192,1);assert(w.met==1);
 for(unsigned i=8;i<12;i++){
  assert(w.eligible(i));w.visit(i,3,8191,4);assert(w.known(i)&&w.gift[i-7]==i+1);
 }
 for(int i=100;i<140;i++)w.visit(i,3,8191,7);
 assert(w.met==24&&w.inventions()==13);
 unsigned outcomes=0;
 for(int i=1;i<=120;i++){
  w.start(i);w.wood=500;w.age.discoveries=4096;
  for(int j=1;j<=50&&!w.landfall;j++){w.tick=j*300;w.ocean();}
  assert(w.landfall&&w.wood==494&&w.voyages==1);
  for(int j=0;j<120;j++){
   int p=w.sailTile();assert(p>=0&&p<sim::N&&w.map[p]==sim::Sea);
   if(j==51){current.check=sim::checksum(current);auto copy=current;assert(sim::valid(copy)&&copy.world.sailTile()==p);}
   w.tick++;
  }
  w.ocean();assert(!w.landfall&&w.sailTile()==-1);
  unsigned k=w.journal[(w.events-1)%12].kind;assert(k>=sim::CatchFish&&k<=sim::BootFish);
  outcomes|=1u<<(k-sim::CatchFish);
 }
 assert(outcomes==7);
 printf("GEN03 import, visitors, guild and 120 voyages passed, snapshot %zu bytes\n",sizeof current);
}
