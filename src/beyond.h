#pragma once
#include "world.h"
namespace beyond {
// A sealed extension keeps the entire GEN07 simulation ABI and checksum intact.
struct Find {
 // Stored dates are one-based so day zero is representable.
 uint32_t found,finder,solved,solver;
};
struct Record {
 uint32_t seed,serial,assists,setbacks,lastDay,visits,animals;
 uint32_t days[6];
 uint8_t recent[6],lastEffect,terrain;
 Find finds[6];
 uint32_t check;
 uint32_t digest(unsigned size=offsetof(Record,check))const{
  uint32_t v=2166136261u;
  auto b=(const uint8_t*)this;
  for(unsigned i=0;i<size;i++)v=(v^b[i])*16777619u;
  return v;
 }
 bool import9(){
  uint32_t saved;memcpy(&saved,&finds[0],4);
  if(saved!=digest(60))return false;
  finds[0]={};
  for(int i=5;i>=0;i--)if(recent[i]==19){finds[0].found=days[i]+1;break;}
  check=digest();return true;
 }
 void seal(const sim::Snapshot &s){seed=s.world.seed;serial=s.serial;check=digest();}
 bool validFor(const sim::Snapshot &s)const{
  if(seed!=s.world.seed||serial!=s.serial||check!=digest()||lastDay>s.world.day()||terrain>5||lastEffect>12||animals>visits)return false;
  for(int i=0;i<6;i++)if(recent[i]>20||days[i]>s.world.day())return false;
  for(const auto &f:finds){
   if(f.found>s.world.day()+1||f.solved>s.world.day()+1||f.finder>s.world.nextId||f.solver>s.world.nextId)return false;
   if((!f.found&&(f.finder||f.solved))||bool(f.solved)!=bool(f.solver)||(f.solved&&f.solved<f.found+8640))return false;
  }
  return true;
 }
 void remember(uint8_t kind,uint32_t day){
  for(int i=5;i;i--){recent[i]=recent[i-1];days[i]=days[i-1];}
  recent[0]=kind;days[0]=day;
 }
 unsigned wait(uint32_t day)const{
  if(!lastEffect)return 0;
  uint32_t elapsed=day>=lastDay?day-lastDay:0;
  return elapsed>=360?0:360-elapsed;
 }
};
static_assert(sizeof(Record)==160&&offsetof(Record,finds)==60,"record ABI");
static const char* const stories[]={
 "The trail is quiet.",
 "A raven dropped a farming page.",
 "A passing cart lost a sack of grain.",
 "A carpenter donated spare boards.",
 "A traveling healer opened a tent.",
 "A stranger repaired the water wheel.",
 "A huge turnip rolled into the square.",
 "A stranger lit the pantry. Small fire.",
 "Termites claimed a few planks.",
 "Geese ate the research notes.",
 "A midnight drum kept everyone up.",
 "A cart lost a wheel and some food.",
 "A surprise audit cost a few boards.",
 "A bear walked through town.",
 "A flock crossed the rooftops.",
 "A butterfly visited the camp.",
 "A merchant offered one spoon.",
 "Distant campfires lit the hills.",
 "A fox vanished into the trees.",
 "A traveler left a tiny brass key.",
 "A caravan passed on the horizon."
};
static const char* const regions[]={"Original coast","Pine coast","Meadow bay","Highland sound","Orchard cove","Broken headlands"};
inline unsigned plus(unsigned n,unsigned v){return n>65535-v?65535:n+v;}
inline unsigned loss(unsigned n){return n<2?0:1+n/20>12?12:1+n/20;}
inline bool intervene(sim::World &w,Record &r,bool good,unsigned dice){
 int pop=w.count();if(!pop||r.wait(w.day()))return false;
 unsigned e=good?1+dice%6:7+dice%6;
 if(good){
  if(w.food<pop*2)e=dice%2?2:6;
  if(e==4){bool sick=false;for(auto &p:w.people)if(p.health&&p.health<100)sick=true;if(!sick)e=1;}
  if(e==1&&(w.tech.points>=w.cost()||w.inventions()==100))e=3;
 }else if(((e==7||e==11)&&w.food<2)||((e==8||e==12)&&w.wood<2)||(e==9&&!w.tech.points))e=10;
 switch(e){
 case 1:w.insight(18);break;
 case 2:case 6:w.food=plus(w.food,6+pop/3);break;
 case 3:w.wood=plus(w.wood,8);break;
 case 4:for(auto &p:w.people)if(p.health&&p.health<100)p.health=p.health>92?100:p.health+8;break;
 case 5:w.food=plus(w.food,5);w.wood=plus(w.wood,3);break;
 case 7:case 11:w.food-=loss(w.food);break;
 case 8:case 12:w.wood-=loss(w.wood);break;
 case 9:w.tech.points-=w.tech.points>8?8:w.tech.points;break;
 case 10:for(auto &p:w.people)if(p.health&&p.energy>5)p.energy-=5;break;
 }
 if(good)r.assists++;else r.setbacks++;
 r.lastDay=w.day();r.lastEffect=e;r.remember(e,w.day());return true;
}
// Independent draw stream. Never advance world RNG for scenery.
inline uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
inline void geography(sim::World &w,Record &r){
 using namespace sim;
 uint32_t seed=mix(w.seed);
 r.terrain=1+seed%5;
 int shore=4,cliff=36;
 for(int y=0;y<H;y++){
  uint32_t h=mix(seed+y);
  shore+=int(h%5)-2;cliff+=int((h>>8)%5)-2;
  if(shore<2)shore=2;
  if(shore>9)shore=9;
  if(cliff<31)cliff=31;
  if(cliff>39)cliff=39;
  int water=shore,edge=cliff;
  if(r.terrain==2)water=2+(11-abs(y-11))*2/3;
  if(r.terrain==3)edge-=4;
  if(r.terrain==4)water=2+abs(y-11)/2;
  if(r.terrain==5)water=2+int(h%9);
  for(int x=0;x<W;x++){
   int i=y*W+x;unsigned n=mix(seed^uint32_t(i*997))%100;
   unsigned trees=r.terrain==1?31:r.terrain==2?13:18;
   unsigned berries=r.terrain==4?14:9;
   w.map[i]=x<water?Sea:x>=edge?Rock:n<trees?Tree:n<trees+berries?Berry:Grass;
   if(abs(x-20)<4&&abs(y-11)<3)w.map[i]=Grass;
  }
 }
 w.map[home]=Camp;w.map[home-4]=Tree;w.map[home+4]=Berry;
}
struct Signals{
 uint32_t cache[96]={},salt=0,until=0;
 uint8_t cursor=0;
 bool cooling=false;
 uint32_t tag(const uint8_t *addr,uint32_t source)const{
  uint32_t h=salt^source;
  for(int i=0;i<6;i++)h=(h^addr[i])*16777619u;
  return mix(h)|1;
 }
 unsigned notice(uint32_t key,bool wifi,uint32_t now){
  for(auto id:cache)if(id==key)return 0;
  cache[cursor]=key;cursor=(cursor+1)%96;
  if(cooling&&int32_t(now-until)<0)return 0;
  cooling=true;until=now+60000;
  const uint8_t ap[]={13,14,17,20},ble[]={15,16,18,19};
  return (wifi?ap:ble)[key>>30];
 }
};
}

namespace beyond {
// Historical records are independent of the simulation's random stream.
inline uint32_t witness(const sim::World& w,unsigned i,uint32_t after=0){
 uint32_t pick=0,best=0;
 for(const auto &p:w.people)if(p.health&&p.id>after){
  uint32_t score=mix(w.seed^(i*733u)^p.id);
  if(!pick||score>best){best=score;pick=p.id;}
 }
 return pick;
}
inline void discover(const sim::World& w,Record& r,unsigned i){
 if(i>=6||r.finds[i].found)return;
 uint32_t finder=witness(w,i);
 if(finder)r.finds[i]={w.day()+1,finder,0,0};
}
inline void review(const sim::World& w,Record& r){
 if(!w.count())return;
 unsigned latest=0;
 for(unsigned i=0;i<6;i++){
  Find &f=r.finds[i];if(!f.found)continue;
  if(f.found>latest)latest=f.found;
  if(!f.solved&&w.day()+1-f.found>=(24+i*3)*360){
   // Prefer a resident born after discovery. Never invent a family link.
   unsigned youngest=0;
   for(const auto &p:w.people)if(p.health&&p.ageDays>=16*360&&p.ageDays<w.day()+1-f.found&&p.id!=f.finder&&p.id>youngest)youngest=p.id;
   if(youngest){f.solved=w.day()+1;f.solver=youngest;}
  }
 }
 if(w.day()+1<latest+(latest?12*360:180))return;
 unsigned start=mix(w.seed+w.day()/360)%6;
 for(unsigned j=0;j<6;j++){
  unsigned i=(start+j)%6;
  if(!r.finds[i].found){discover(w,r,i);break;}
 }
}
}
