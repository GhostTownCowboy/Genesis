#ifndef limitForTest
#define limitForTest 360000
#endif
#include "../src/personality.h"
namespace prior {using sim::bias;}
#define sim prior
#include "v051.h"
#undef sim
#include "../src/world.h"
#include <cassert>
#include <cstdio>
#include "compare.h"
int main(){
 prior::Snapshot old={};old.serial=112;old.magic=0x474e0400;
 old.world.start(0x509EE113);
 while(old.world.day()<7200&&old.world.count())old.world.step();
 old.check=prior::checksum(old);
 sim::Snapshot s={};assert(sim::fromV4(&old,sizeof old,s));
 auto &w=s.world;
 assert(same7(old.world,s)&&s.serial==112&&sim::valid(s));
 assert(w.registry.deepest>=2&&w.registry.total==0);
 printf("Synthetic Y21 # %X population %d, generation %d, %zu bytes\n",w.seed,w.count(),w.registry.deepest,sizeof s);
 old.check++;assert(!sim::fromV4(&old,sizeof old,s));
 auto copy=w;
 for(int i=0;i<500;i++){copy.step();w.step();}
 assert(!memcmp(&copy,&w,sizeof w));
 for(int i=0;i<limitForTest;i++){
  w.step();
  if(i%36000==0){
   auto c=w.census();int total=0;for(auto n:c.members)total+=n;
   if(i%360000==0){unsigned live=0;for(int j=1;j<=12;j++)live+=c.members[j]!=0;
   printf("Year %u: %u living lines, largest %u of %d\n",w.day()/360,live,c.members[c.biggest],w.count());}
   assert(total==w.count()&&total>0);
   assert(w.deaths()==w.registry.total);
   s.check=sim::checksum(s);assert(sim::valid(s));
  }
 }
 printf("Year %u, %d alive, %u memorials, generation %u, customs %u\n",w.day()/360+1,w.count(),w.registry.total,w.registry.deepest,w.registry.customs);
 assert(w.registry.customs==63&&w.registry.total>0);
 w.start(31);w.registry.customs=63;w.xp[0].wood=42;
 w.add(0,1);assert(w.lineage[12].house==1&&w.lineage[12].generation==2&&w.xp[12].wood==4);
 w.age.hero=1;w.age.heroWins=4;
 w.people[0].health=0;w.remember(w.people[0],1);
 w.add(0,13);assert(w.lineage[0].house==1&&w.lineage[0].generation==3);
 assert(w.registry.legend.id==1&&w.registry.recent[0].woodXP==42);
 w.people[12].parent=99;w.buildLines();assert(!w.lineage[12].house&&!w.lineage[0].house);
}
