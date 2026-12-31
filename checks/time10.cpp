#include "../src/beyond.h"
#include <cassert>
#include <cstdio>
#include <ctime>
#include <string>
uint32_t fakeMs=0,cacheTile[880]={};time_t utc=0;
time_t testTime(time_t*){return utc;}
#define time testTime
uint32_t millis(){return fakeMs;}
bool dirty=false,inspectMode=false,havePrefs=false;
const int mint=1,BL=21,bg=2;
int output=255;
void analogWrite(int,int v){output=v;}
struct {int getBytesLength(const char*){return 0;}int getBytes(const char*,void*,unsigned){return 0;}}prefs;
struct Image{
 uint16_t mem[64];
 uint16_t* getBuffer(){return mem;}
}tile;
struct GFXcanvas1:Image{
 GFXcanvas1(int,int){}
 void fillScreen(int){}void setTextWrap(bool){}void setTextColor(int){}void setTextSize(int){}
 void setCursor(int x,int y){assert(x>=0&&y>=0);}
 void print(const char*){}bool getPixel(int,int){return false;}
};
#include "../src/desk.h"
#undef time
int main(){
 using namespace desk;
 init();prepare();assert(!shown);
 opt.mode=2;fakeMs=29999;prepare();assert(!shown);
 fakeMs++;prepare();assert(shown&&strstr(previous,"Waiting"));
 opt.zone=2;zone();utc=1798549500;prepare();assert(strstr(previous,"7:05")&&strstr(previous,"AM"));
 opt.hours=1;opt.seconds=1;opt.dim=3;utc-=3600;prepare();assert(strstr(previous,"06:05:00")&&output==26);
 for(auto &v:cacheTile)v=1;
 utc++;prepare();int changed=0;for(auto v:cacheTile)changed+=!v;
 assert(changed>0&&changed<25);
 for(auto &v:cacheTile)v=1;
 dirty=true;prepare();for(auto v:cacheTile)assert(v==1);
 assert(dismiss()&&output==255);prepare();assert(!shown);
 fakeMs+=30000;prepare();assert(shown);inspectMode=true;prepare();assert(!shown);
 inspectMode=false;fakeMs+=30000;
 opt.zone=1;zone();
 struct tm spring={};spring.tm_year=126;spring.tm_mon=2;spring.tm_mday=8;spring.tm_hour=6;spring.tm_min=59;
 utc=timegm(&spring);prepare();assert(strstr(previous,"01:59:00"));
 utc+=60;prepare();assert(strstr(previous,"03:00:00"));
 for(unsigned i=0;i<zoneCount;i++){opt.zone=i;zone();prepare();assert(valid(opt));}
 for(unsigned n=1;n<=10;n++){
  sim::World w={};w.start(n);beyond::Record r={};
  for(int d=0;d<130*360;d+=30){
   w.tick=d*10;
   // An adult born 17 years before the review.
   w.people[0].ageDays=17*360;w.people[0].id=++w.nextId;
   for(int i=1;i<12;i++)w.people[i].ageDays=65*360;
   unsigned before=w.rng;
   beyond::review(w,r);assert(w.rng==before);
  }
  for(auto &f:r.finds)assert(f.found&&f.finder&&f.solved>=f.found+8640&&f.solver>f.finder);
 }
 puts("Desk clock, DST, automatic dimming and all six mystery timelines passed");
}
