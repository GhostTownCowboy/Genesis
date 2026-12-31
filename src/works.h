#pragma once
#include "world.h"
// A project's gates are all monotone. Restore the same skyline directly from
// existing saves, even after an upgrade or an extended period offline.
namespace works {
struct Landmark {const char *name; unsigned field,level; const char *tale,*art;};
static const Landmark catalog[]={
 {"Hanging Orchards",0,6,"The last pear is left for the birds.","0100020001110002111211001111100001010000111110000101000122222100"},
 {"House of Healing",1,5,"For the first time, a fever ward stands empty.","0002200000122100011221101111111101111110011221100112211001100110"},
 {"Lantern Strait",3,6,"Every dusk, a keeper lights the way home.","0002200000222200201221020022220000111100001221000111111002222220"},
 {"Star Tower",5,6,"The clouds tick. The astronomers have noticed.","0000002000000220000021100002110000211000000110000010010001000010"},
 {"Grand Exchange",6,5,"One turnip now buys futures in two turnips.","0002200000222200022222202222222201011010010110100111111022222222"},
 {"Hall of Echoes",7,6,"A lost lullaby returns in a child's voice.","0000222000222220002000200020002000200220012001101110000001000000"},
 {"People's Archive",8,5,"Every family gets a page. Even the Pikes.","0000000022200222111221111001100110011001100110011112211100022000"},
 {"Warranty Office",9,5,"The roof fell in. Roofs are excluded.","0222220002111120021111200211112002111120022222200002200000200200"}
};
struct Gate {unsigned years,ideas;};
static const Gate gates[]={{5,62},{15,64},{30,66},{50,68},{75,71},{110,74},{150,77},{200,80}};
struct Plan {
 unsigned offset,years,ideas;
 bool kingdom;
 unsigned levels[8];
 explicit Plan(const sim::World &w) {
  offset=(w.seed^(w.seed>>8)^(w.seed>>16))&7;
  kingdom=w.tech.era==4;
  years=kingdom&&w.day()>=w.tech.since[3]?(w.day()-w.tech.since[3])/360:0;
  ideas=w.inventions();
  for(unsigned i=0;i<8;i++)levels[i]=w.fieldLevel(catalog[i].field);
 }
 unsigned id(unsigned slot)const{return (slot+offset)%8;}
 bool done(unsigned slot)const{
  unsigned k=id(slot);
  return kingdom&&years>=gates[slot].years&&ideas>=gates[slot].ideas&&levels[k]>=catalog[k].level;
 }
 unsigned total()const{unsigned n=0;for(unsigned i=0;i<8;i++)n+=done(i);return n;}
 unsigned next()const{for(unsigned i=0;i<8;i++)if(!done(i))return i;return 0;}
};
}
