#include "../src/personality.h"
namespace prior {using sim::bias;}
#define sim prior
#include "v060.h"
#undef sim
#include "../src/world.h"
#include <cassert>
#include <cstdio>
template<class A> bool same7(const A &old,const sim::Snapshot &next){
 auto packed=next;sim::packSmall(packed);
 return !memcmp(&old,&packed.world,sizeof old);
}
int main(){
 prior::Snapshot old={};old.serial=112;old.magic=0x474e0500;
 old.world.start(0x509EE113);
 for(int i=0;i<35*3600;i++)old.world.step();
 old.world.visit(43,3,8191,7);
 old.check=prior::checksum(old);
 sim::Snapshot s={};memcpy(&s,&old,sizeof old);
 assert(sim::fromV5(&s,sizeof old,s)&&sim::valid(s));
 assert(same7(old.world,s));
 auto &w=s.world;
 assert(w.registry.total==old.world.registry.total&&w.seed==old.world.seed);
 printf("GEN05 -> GEN06: %zu -> %zu bytes. Y35, %d living, %u memorials\n",sizeof old,sizeof s,w.count(),w.registry.total);
 old.check++;assert(!sim::fromV5(&old,sizeof old,s));
 auto flash=s;flash.world.tech.compact=1;
 flash.world.tech.craft[49]=13;flash.world.tech.practice[49]=89;flash.check=sim::checksum(flash);
 auto buf=flash;sim::packSmall(buf);memset((char*)&buf+sim::smallSize,0xff,sizeof buf-sim::smallSize);
 assert(sim::unpackSmall(buf)&&!memcmp(&buf,&flash,sizeof buf));
 for(int i=0;i<36000;i++)w.step();
 assert(w.tech.era>=1&&w.inventions()>old.world.inventions()&&w.count()>50);
 assert(w.deaths()==w.registry.total);
 w.tech.era=4;w.unlock(20);w.visit(123,3,0,1);w.studyVisitor(123,21);assert(w.known(21)&&w.gift[w.met-1]==22);
 s.check=sim::checksum(s);assert(sim::valid(s));
}
