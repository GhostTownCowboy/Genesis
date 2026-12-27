#include "../src/world.h"
#define sim old7
#include "v070/world.h"
#undef sim
#include <cstdio>
#include <cassert>
int main(){
 old7::Snapshot old={};old.magic=0x474e0600;old.serial=55;old.world.start(0x509ee113);
 for(int i=0;i<95*3600;i++)old.world.step();
 old.check=old7::checksum(old);
 sim::Snapshot s={};memcpy(&s,&old,sizeof old);assert(sim::migrate6(&s,sizeof old,s));
 auto &w=s.world;assert(!memcmp(&w,&old.world,sizeof old.world)&&s.serial==55);
 old.check++;assert(!sim::migrate6(&old,sizeof old,s));
 printf("Year 96 migration, %d citizens, %zu bytes\n",w.count(),sizeof s);
 w.unlock(87);w.unlock(79);w.unlock(78);w.unlock(91);
 for(int i=0;i<40*3600;i++)w.step();
 assert(w.civic.elections>=10&&w.civic.regime==3&&w.living(w.civic.leader));
 s.check=sim::checksum(s);assert(sim::valid(s));
 auto copy=w;for(int i=0;i<3000;i++){w.step();copy.step();}assert(!memcmp(&copy,&w,sizeof w));
 old.world.start(4);old.world.tech.compact=1;old.check=old7::checksum(old);
 old7::packSmall(old);memcpy(&s,&old,old7::smallSize);
 assert(sim::unpackSmall(s,true)&&w.count()==12);
}
