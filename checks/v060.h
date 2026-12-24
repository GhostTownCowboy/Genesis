#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "../src/personality.h"
namespace sim {
constexpr int W=40,H=22,N=W*H,home=11*W+20,limit=50;
enum Tile:uint8_t {Sea,Grass,Tree,Berry,Rock,Hut,Camp};
enum Job:uint8_t {Seek,Forage,Chop,Carry,Rest,Explore};
enum Event:uint8_t {Found,Build,Birth,Death,Lean,Recovery,Contact,Learn,Discovery,QuakeEvent,ForestFire,Blizzard,
 Depart0,Depart1,Depart2,Depart3,Victory0,Victory1,Victory2,Victory3,
 Retreat0,Retreat1,Retreat2,Retreat3,Hero,Legend,Flood,Drought,Fever,Denied,Premium,WarrantyCall,Visitor,Ruins,Relic,Lost,Launch,CatchFish,Salvage,BootFish,CustomFound,Farewell,Mentored,Crisis,Payout};
struct Person {
 uint32_t id,parent;
 uint16_t pos,ageDays;
 uint8_t hunger,energy,health,job,load,skill;
};
struct Note {uint32_t day,id; uint8_t kind;};
struct World {
 uint32_t seed,rng,tick,nextId,events;
 uint16_t food,wood,huts;
 uint8_t map[N];
 Person people[limit];
 Note journal[12];
 struct Work {uint16_t food,wood;} xp[limit];
 struct Sample {uint16_t food,wood;uint8_t pop;} series[24];
 uint32_t samples,peers[24],peak;
 uint8_t met,ideas;
 #include "age060.inc"
 // Indexed by peers[]. One story and one gift per world, even across reboots.
 uint8_t story[24],gift[24];
 uint32_t voyages,landfall;
 int sailTile()const{
  if(!landfall||day()>=landfall)return -1;
  // Leave the beach, follow open water, then retrace the route.
  int t=int(tick-(landfall-12)*10);
  int progress=t<60?t:119-t;
  if(progress<0)return -1;
  int y=11+(voyages%2?1:-1)*(progress>20?(progress-20)/5:0);
  int shore=0;
  while(shore+1<W&&map[y*W+shore+1]==Sea)shore++;
  int x=progress<20?shore*(20-progress)/20:0;
  return map[y*W+x]==Sea?y*W+x:-1;
 }
 void ocean(){
  if(landfall&&day()>=landfall){
   landfall=0;
   unsigned result=roll(10);
   if(result<6){food=food>65511?65535:food+24;log(CatchFish);}
   else if(result<9){wood=wood>65515?65535:wood+20;log(Salvage);}
   else log(BootFish);
  }
  if(!landfall&&known(12)&&day()%30==0&&count()>=4&&wood>=24&&roll(100)<40){
   wood-=6;voyages++;landfall=day()+12;log(Launch);
  }
 }
 unsigned taleCode()const{
  return voyages?7:known(11)?6:age.heroWins>=3?5:known(2)?4:age.storms?3:age.wins?2:1;
 }
 void visit(uint32_t other,uint8_t skills,unsigned mask,unsigned tale){
  if(!other||other==seed||!tale||tale>7||mask>8191||skills>3)return;
  meet(other,skills);
  for(unsigned i=0;i<met;i++)if(peers[i]==other){
   if(!story[i]){story[i]=tale;log(Visitor,other);}
   if(gift[i])return;
   for(unsigned k=0;k<13;k++)if((mask&(1u<<k))&&eligible(k)){
    gift[i]=k+1;age.discoveries|=1u<<k;
    log(Learn,other);log(Discovery,k);break;
   }
   return;
  }
 }
 #include "gen060.inc"
 int trait(const Person &p)const{return lineage[&p-people].nature;}
 void meet(uint32_t other,uint8_t gifts){
  if(other==seed)return;
  bool known=false;
  for(int i=0;i<met;i++)if(peers[i]==other)known=true;
  if(!known&&met>=24)return;
  if(!known){peers[met++]=other;log(Contact,other);}
  gifts &= 3;
  if(gifts&~ideas){ideas|=gifts;log(Learn,other);}
 }
 uint32_t roll(uint32_t n){
  rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng%n;
 }
 uint32_t day()const{return tick/10;}
 int count()const{int n=0;for(auto &p:people)n+=p.health>0;return n;}
 uint32_t births()const{return nextId>=12?nextId-12:0;}
 uint32_t deaths()const{uint32_t alive=count();return nextId>=alive?nextId-alive:0;}
 void log(uint8_t kind,uint32_t id=0){journal[events++%12]={day(),id,kind};
  if(kind>=Contact)age.records[age.entries++%24]={day(),id,kind};}
 void add(int years,uint32_t parent=0){
  for(auto &p:people)if(!p.health){
   xp[&p-people]={};p={};p.id=++nextId;p.parent=parent;p.ageDays=years*360;p.health=100;p.energy=90;
   p.pos=home;p.skill=roll(2);assignLine(p,true);if(parent)log(Birth,p.id);return;
  }
 }
 void start(uint32_t s){
  memset(this,0,sizeof(*this));seed=rng=s?s:1;food=48;
  int coast=5;
  for(int y=0;y<H;y++){
   coast+=int(roll(3))-1;if(coast<2)coast=2;if(coast>9)coast=9;
   for(int x=0;x<W;x++){
    int i=y*W+x,r=roll(100);
    map[i]=x<coast?Sea:x>34+int(roll(5))?Rock:r<18?Tree:r<25?Berry:Grass;
    if(abs(x-20)<4&&abs(y-11)<3)map[i]=Grass;
   }
  }
  map[home]=Camp;
  for(int i=0;i<12;i++){add(18+roll(22));people[i].pos=home+(i%4)-2+(i/4-1)*W;}
  peak=12;log(Found);
 }
 bool open(int i)const{return i>=0&&i<N&&map[i]!=Sea&&map[i]!=Rock;}
 int neighbor(int i,int d)const{
  int j=i+(d==0?1:d==1?-1:d==2?W:-W);
  return open(j)&&abs(j%W-i%W)<=1?j:i;
 }
 // All land between coast and cliffs is traversable. Breadth-first routing
 // avoids walking through water and shares a bounded scratch area.
 int route(int start,uint8_t target){
  static uint16_t queue[N],first[N];
  memset(first,255,sizeof(first));int head=0,tail=1;queue[0]=start;first[start]=start;
  int rot=roll(4);
  while(head<tail){
   int i=queue[head++];if(map[i]==target)return first[i];
   for(int k=0;k<4;k++){
    int j=neighbor(i,(k+rot)%4);
    if(first[j]!=65535)continue;
    first[j]=i==start?j:first[i];queue[tail++]=j;
   }
  }
  return -1;
 }
 void act(Person &p,int pop){
  if(!p.health)return;
  if(tick%10==0){
   if(p.id==age.leader){if(p.ageDays<65535)p.ageDays++;return;}
   if(p.ageDays<65535)p.ageDays++;
   p.hunger+=p.hunger<98?3:0;
   if(p.hunger>=98)p.health=p.health>4?p.health-4:0;
   else if(p.hunger<50&&p.health<100)p.health++;
   if(p.health&&p.ageDays>360*65&&roll(p.ageDays>360*100?700:5000)==0){p.health=0;remember(p,1);return;}
   if(!p.health){remember(p,2);return;}
  }
  if(p.id==age.leader)return;
  if(p.pos==home){
   auto &work=xp[&p-people];
   if(p.load==Berry){
    if(work.food<65535)work.food++;
    int harvest=3+(work.food>=12)+(int)(!!(ideas&1));
    int soil=temperament(0);
    if(roll(100)<unsigned(abs(soil)*harvest))harvest+=soil<0?-1:1;
    if(known(0)&&roll(100)<12)harvest++;
    food=food>65535-harvest?65535:food+harvest;
    if(work.food>=40)ideas|=1;
   }
   if(p.load==Tree){
    if(work.wood<65535)work.wood++;
    uint32_t total=wood+2+(work.wood>=12)+(int)(!!(ideas&2));
    int timber=temperament(1);
    if(roll(100)<unsigned(abs(timber)*3))total=timber<0?total-1:total+1;
    if(known(1)&&roll(100)<10)total++;
    wood=total>65535?65535:total;
    if(work.wood>=40)ideas|=2;
   }
   if(p.load)p.load=0;
   if(p.hunger>=24&&food){food--;p.hunger-=24;}
  }
  if(!p.load&&p.hunger<24&&p.ageDays>=25200&&custom(Retirement)&&food>pop*2){
   p.job=Rest;if(p.energy<100)p.energy++;return;
  }
  if(!p.load&&p.hunger<24&&stageOf(p)==1&&tick%5==0)return;
  if(!p.energy||(p.job==Rest&&p.energy<80)){
   p.job=Rest;p.energy+=(huts*4>=pop?16:10)+(known(6)?1:0)+(temperament(7)>2?1:temperament(7)<-2?-1:0);return;
  }
  if(trait(p)!=0||tick%4)p.energy--;
  if(p.ageDays<360*10){p.job=Explore;if(roll(trait(p)==1?2:4)==0)p.pos=neighbor(p.pos,roll(4));if(p.hunger<24)return;}
  if(p.load||(p.hunger>=24&&food)||p.ageDays<360*10){
   if(p.id==age.leader)return;
  if(p.pos==home){p.job=Rest;return;}
   p.job=Carry;int next=route(p.pos,Camp);if(next>=0)p.pos=next;return;
  }
  if(food>=pop*10&&wood>=pop*8){p.job=Explore;if(roll(trait(p)==1?2:4)==0)p.pos=neighbor(p.pos,roll(4));return;}
  if(p.job!=Forage&&p.job!=Chop){
   bool gather=wood>=pop*8||food<pop*3||(food<pop*10&&roll(100)<unsigned((p.skill?70:35)+(trait(p)==2?20:trait(p)==3?-20:0)));
   p.job=gather?Forage:Chop;
  }
  uint8_t wanted=p.job==Forage?Berry:Tree;
  if(map[p.pos]==wanted){p.load=wanted;map[p.pos]=Grass;p.job=Carry;return;}
  int next=route(p.pos,wanted);
  if(next>=0)p.pos=next;
  else{p.job=Explore;p.pos=neighbor(p.pos,roll(4));}
 }
 void step(){
  int pop=count();if(!pop)return;
  ++tick;
  bool low=food<pop;
  for(auto &p:people)act(p,pop);
  if(wood>=12&&huts*4<pop&&tick%60==0){
   for(int r=1;r<=5;r++){
    bool built=false;
    for(int i=0;i<N;i++)if(abs(i%W-20)+abs(i/W-11)==r&&map[i]==Grass){
     map[i]=Hut;wood-=12;huts++;log(Build,huts);built=true;break;
    }
    if(built)break;
   }
  }
  if(tick%10==0){
   for(int j=0;j<(int(day()%360)>=270+temperament(9)*2?1:4);j++){
    int i=roll(N);
    if((map[i]==Grass||(map[i]==Tree&&wood>=pop*8))&&abs(i%W-20)+abs(i/W-11)>4)
     map[i]=roll(3)==0?Tree:Berry;
   }
   if(day()%90==0&&roll(100)<unsigned(47+temperament(8))&&pop<limit&&food>pop*3&&huts*4>=pop){
    // Pick a family, then a parent. A big household cannot monopolize
    // births simply because it occupies the first slots in the array.
    uint8_t candidates[13]={},houses[13]={};
    unsigned n=0;
    for(int i=0;i<limit;i++){
     const Person &p=people[i];
     if(p.health&&p.id!=age.leader&&p.ageDays>=18*360&&p.ageDays<46*360){
      auto h=lineage[i].house;
      if(!candidates[h]++)houses[n++]=h;
     }
    }
    if(n){
     uint8_t chosen=houses[roll(n)];unsigned pick=roll(candidates[chosen]);
     for(int i=0;i<limit;i++){
      const Person &p=people[i];
      if(lineage[i].house==chosen&&p.health&&p.id!=age.leader&&p.ageDays>=18*360&&p.ageDays<46*360&&pick--==0){
       add(0,p.id);break;
      }
     }
    }
   }
  }
  if(tick%10==0&&count()){seasonEvents();ocean();traditions();}
  if(uint32_t(count())>peak)peak=count();
  if(tick%300==0)series[samples++%24]={food,wood,uint8_t(count())};
  if(low!=(food<pop))log(low?Recovery:Lean);
 }
};
struct Snapshot {uint32_t magic,serial;World world;uint32_t check;};
inline uint32_t checksum(const Snapshot &s){
 uint32_t v=2166136261u;auto b=(const uint8_t*)&s;
 for(size_t i=0;i<sizeof(s)-4;i++)v=(v^b[i])*16777619u;
 return v;
}
inline bool valid(const Snapshot &s){
 if(s.magic!=0x474e0500||!s.serial||s.check!=checksum(s)||s.world.map[home]!=Camp)return false;
 if(s.world.registry.customs>63)return false;
 for(auto &l:s.world.lineage)if(l.house>12||l.nature>3)return false;
 for(auto &m:s.world.registry.recent)if(m.house>12||m.honor>2||m.nature>3)return false;
 if(s.world.met>24)return false;
 for(unsigned i=0;i<s.world.met;i++)if(s.world.story[i]>7||s.world.gift[i]>13)return false;
 for(auto &e:s.world.journal)if(e.kind>Payout)return false;
 for(auto &e:s.world.age.records)if(e.kind>Payout)return false;
 if(s.world.age.quarry>4||s.world.age.discoveries>8191)return false;
 for(auto &p:s.world.people)if(p.health&&(p.pos>=N||p.job>Explore))return false;
 return true;
}

constexpr size_t v4Bytes=2900;
static_assert(offsetof(World,lineage)==v4Bytes-12,"v4 world prefix changed");
inline bool fromV4(const void* raw,size_t length,Snapshot& out){
 if(length!=v4Bytes)return false;
 auto b=(const uint8_t*)raw;
 uint32_t hash=2166136261u,expected,magic;
 memcpy(&magic,b,4);memcpy(&expected,b+length-4,4);
 for(size_t i=0;i<length-4;i++)hash=(hash^b[i])*16777619u;
 if(magic!=0x474e0400||hash!=expected)return false;
 memset(&out,0,sizeof out);memcpy(&out,raw,length-4);
 out.magic=0x474e0500;out.world.buildLines();out.check=checksum(out);
 return valid(out);
}
constexpr size_t v3Bytes=2844;
static_assert(offsetof(World,story)==v3Bytes-12,"v3 world prefix changed");
inline bool fromV3(const void* raw,size_t length,Snapshot& out){
 if(length!=v3Bytes)return false;
 auto b=(const uint8_t*)raw;
 uint32_t hash=2166136261u,expected,magic;
 memcpy(&magic,b,4);memcpy(&expected,b+length-4,4);
 for(size_t i=0;i<length-4;i++)hash=(hash^b[i])*16777619u;
 if(magic!=0x474e0300||hash!=expected)return false;
 memset(&out,0,sizeof out);memcpy(&out,raw,length-4);
 out.magic=0x474e0500;out.world.buildLines();out.check=checksum(out);
 return valid(out);
}
constexpr size_t previousBytes=2516;
static_assert(offsetof(World,age)==previousBytes-12,"v2 world prefix changed");
inline bool fromV2(const void* raw,size_t length,Snapshot& out){
 if(length!=previousBytes)return false;
 auto bytes=(const uint8_t*)raw;
 uint32_t magic,expected,hash=2166136261u;
 memcpy(&magic,raw,4);memcpy(&expected,bytes+length-4,4);
 for(size_t i=0;i<length-4;i++)hash=(hash^bytes[i])*16777619u;
 if(magic!=0x474e0200||hash!=expected)return false;
 memset(&out,0,sizeof out);memcpy(&out,raw,length-4);
 out.magic=0x474e0500;out.world.buildLines();out.check=checksum(out);
 return valid(out);
}
constexpr size_t legacyBytes=2064;
static_assert(offsetof(World,xp)==legacyBytes-12,"Legacy ABI mismatch");
inline bool upgrade(const void* raw,size_t length,Snapshot& out){
 if(length!=legacyBytes)return false;
 auto b=(const uint8_t*)raw;
 uint32_t hash=2166136261u,expected=0,magic=0;
 memcpy(&magic,b,4);memcpy(&expected,b+length-4,4);
 for(size_t i=0;i<length-4;i++)hash=(hash^b[i])*16777619u;
 if(magic!=0x474e0100||hash!=expected)return false;
 memset(&out,0,sizeof out);memcpy(&out,raw,length-4);
 out.magic=0x474e0500;out.world.peak=out.world.count();
 out.world.buildLines();out.check=checksum(out);return valid(out);
}
}
