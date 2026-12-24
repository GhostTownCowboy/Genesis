#include <initializer_list>
#include "../src/world.h"
#include <cstdio>
#include <cassert>
int main(){
 for(unsigned seed:{0x509ee113u,1u,2u,3u,4u,5u,6u,7u,8u}){
  sim::World w={};w.start(seed);
  bool reach[sim::N]={};reach[sim::home]=true;
  for(int step=0;step<sim::N;step++)for(int i=0;i<sim::N;i++)if(reach[i])
   for(int dir=0;dir<4;dir++)reach[w.neighbor(i,dir)]=true;
  for(int i=0;i<sim::N;i++)if(reach[i]){int x=i;for(int steps=0;x!=sim::home&&steps<sim::N;steps++){x=w.route(x,sim::Camp);assert(w.open(x));}assert(x==sim::home);}
  w.start(seed);
  for(int y=1;y<=310;y++){
   for(int t=0;t<3600;t++)w.step();
   if(y==10||y==25||y==50||y==100||y==200||y==300){
    printf("%u Y%d tech %u era %d pop %d deaths %u food %d sites %x\n",seed,y,w.inventions(),w.tech.era,w.count(),w.deaths(),w.food,w.tech.buildings);fflush(stdout);
   }
   if(y==10)assert(w.inventions()>=4&&w.inventions()<=9);
   if(y==300)assert(w.inventions()>=85&&w.inventions()<100&&w.tech.era==4);
   assert(w.count()>0&&w.count()<=int(w.capacity()));
  }
 }
}
