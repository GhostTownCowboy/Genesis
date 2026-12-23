#define sim previous
#include "v035.h"
#undef sim
#include "../src/world.h"
#include <cassert>
#include <cstdio>
int main(){
 previous::Snapshot old={};old.magic=0x474e0200;old.serial=701;
 old.world.start(0x509EE113);
 for(int j=0;j<2000;j++)old.world.step();
 old.world.meet(12,3);old.world.wood=4548;old.check=previous::checksum(old);
 sim::Snapshot s={};
 assert(sim::fromV2(&old,sizeof old,s)&&sim::valid(s));
 assert(s.serial==701&&!memcmp(&old.world,&s.world,sizeof old.world));
 old.check^=1;assert(!sim::fromV2(&old,sizeof old,s));
 auto &a=s.world;printf("Oakhollow %s, %zu bytes\n",sim::epithet(a.seed),sizeof s);
 for(int k=0;k<8;k++)printf("%d ",a.temperament(k));
 puts("");
 for(int n=1;n<=4096;n++)for(int k=0;k<8;k++)assert(abs(sim::bias(n,k))<=5);
 a.food=500;a.depart();assert(a.age.leader&&a.age.trips==1);
 s.check=sim::checksum(s);sim::Snapshot second=s;
 for(int i=0;i<130;i++){a.step();second.world.step();}
 assert(!a.age.leader&&!memcmp(&a,&second.world,sizeof a));
 for(int j=0;j<13;j++)a.findIdea();
 assert(a.inventions()==13);
 int pop=a.count();a.disaster();assert(a.count()==pop);
 for(int t=0;t<36000;t++)a.step();
 assert(a.age.trips>1&&a.age.storms&&a.age.hero&&a.age.wins<=a.age.trips);
 printf("%u trips, %u wins, %u storms, %u hero wins\n",a.age.trips,a.age.wins,a.age.storms,a.age.heroWins);
 s.check=sim::checksum(s);assert(sim::valid(s));a.age.hero++;assert(!sim::valid(s));
}
