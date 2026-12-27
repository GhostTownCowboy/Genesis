#include "../src/beyond.h"
#include <cassert>
#include <cstdio>
using namespace sim;
using namespace beyond;
int main(){
 Snapshot s={};s.magic=0x474e0700;s.serial=77;auto &w=s.world;
 unsigned regionsSeen=0;
 for(int seed=1;seed<=400;seed++){
  w.start(seed);Record r={};geography(w,r);regionsSeen|=1<<r.terrain;
  World copy=w;geography(copy,r);assert(!memcmp(copy.map,w.map,N));assert(w.map[home]==Camp);
  for(int y=0;y<H;y++){
   bool land=false,rock=false;
   for(int x=0;x<W;x++){
    int v=w.map[y*W+x];if(v==Sea)assert(!land);else land=true;
    if(v==Rock)rock=true;else assert(!rock);
   }
   assert(w.map[y*W]==Sea&&w.map[y*W+20]!=Sea&&w.map[y*W+20]!=Rock);
  }
  w.food=0;unsigned rng=w.rng;
  assert(intervene(w,r,true,3)&&w.food>0&&w.rng==rng);
  w.tick=3599;assert(!intervene(w,r,false,5));w.tick=3600;assert(intervene(w,r,false,0));
  assert(w.count()==12&&w.food>=1&&r.setbacks==1&&r.assists==1);
  r.seal(s);assert(r.validFor(s));r.recent[0]^=1;assert(!r.validFor(s));
 }
 assert(regionsSeen==62);
 Signals signals;unsigned now=0xfffffff0u;
 assert(signals.notice(1,true,now));assert(!signals.notice(2,false,now+1000));
 assert(!signals.notice(1,true,now+70000));assert(signals.notice(3,false,now+70000));
 for(unsigned seed=1;seed<=10;seed++){
  w.start(seed);Record r={};geography(w,r);
  for(unsigned day=0;day<3600;day++){
   if(day%360==0)assert(intervene(w,r,day%720==0,seed));
   for(int t=0;t<10;t++)w.step();
  }
  s.check=checksum(s);assert(valid(s)&&w.count()>=12&&w.count()==12+w.births()-w.deaths());
  printf("seed %u: region %u pop %d\n",seed,r.terrain,w.count());
 }
}
