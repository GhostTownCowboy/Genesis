#define sim oldsim
#include "v1.h"
#undef sim
#include "../src/world.h"
#include <cassert>
int main(){
 oldsim::Snapshot old={}; old.magic=0x474e0100;old.serial=44;old.world.start(3);
 for(int i=0;i<360;i++)old.world.step();
 old.check=oldsim::checksum(old);
 sim::Snapshot s={};assert(sim::upgrade(&old,sizeof old,s));
 assert(!memcmp(&s.world,&old.world,sizeof old.world));assert(sim::valid(s));
 assert(s.world.day()==36&&s.world.huts==3);
 for(int j=0;old.world.nextId==12&&j<36000;j++)old.world.step();
 old.check=oldsim::checksum(old);assert(old.world.nextId>12);assert(sim::upgrade(&old,sizeof old,s));
 assert(s.world.people[12].id==13&&s.world.people[12].parent==old.world.people[12].parent&&s.world.people[12].parent);
 s.world.step(); old.check++; assert(!sim::upgrade(&old,sizeof old,s));
}
