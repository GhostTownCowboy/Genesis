#include "src/beyond.h"
#include <map>
#include <string>
#include <cassert>
#include <cstdio>
#include <fcntl.h>
using namespace sim;
using String=std::string;
std::map<String,String> sd,nvs;
bool inserted=true,mounted=false,newWorld=false,oldPresent=false,fail=false;
struct SdFs{
 bool begin(int){return inserted;}
 bool exists(String k){return sd.count(k);}
 bool remove(String k){return sd.erase(k);}
};
struct FsFile{
 String k;size_t pos=0;
 bool open(String name,int flags){k=name;if(flags&O_CREAT){if(fail)return false;sd[k].clear();}return sd.count(k);}
 size_t fileSize(){return sd[k].size();}
 size_t read(void *p,size_t n){assert(pos+n<=fileSize());memcpy(p,sd[k].data()+pos,n);pos+=n;return n;}
 size_t write(const void *p,size_t n){sd[k].append((const char*)p,n);return n;}
 bool sync(){return true;}void close(){}
};
struct{
 bool isKey(String k){return nvs.count(k);}
 size_t getBytesLength(String k){return isKey(k)?nvs[k].size():0;}
 size_t getBytes(String k,void *p,size_t n){auto l=getBytesLength(k);if(l>n||!l)return 0;memcpy(p,nvs[k].data(),l);return l;}
 size_t putBytes(String k,const void *p,size_t n){nvs[k].assign((const char*)p,n);return n;}
 bool remove(String k){return nvs.erase(k);}
 unsigned getUInt(String k,unsigned d){getBytes(k,&d,4);return d;}
 size_t putUInt(String k,unsigned v){return putBytes(k,&v,4);}
}prefs;
#define SdSpiConfig(...) 0
struct {void begin(int,int,int,int){}}SPI;
struct {void printf(const char*,...){}}Serial;
struct {void restart(){}}ESP;
struct Display{void fillScreen(int){}}display,*lcd=&display;
void label(int,int,String,int,int=2){}void delay(int){}
enum {white,grey,bg,mint};
unsigned millis(){return 1;}unsigned esp_random(){static unsigned r=999;return ++r;}
void archiveLog(){}void saveRegistry(){}bool importPrevious(int){return false;}bool importOld(){return false;}
#include "production.inc"
void boot(){
 active=-1;saveOK=false;live={};journey={};havePrefs=true;newWorld=false;loadWorld();
}
int main(){
 Snapshot old={};old.world.start(0x509ee113);old.magic=0x474e0700;old.serial=71;
 for(int i=0;i<720;i++)old.world.step();
 old.check=checksum(old);assert(valid(old));
 sd["/GEN07A.SAV"]=String((char*)&old,sizeof old);sd["/other"]="keep";
 boot();assert(saveOK&&active==0&&w.seed==old.world.seed&&!memcmp(&w,&old.world,sizeof w));
 // Emulate v0.9's exact 60-byte prefix plus its 4-byte checksum.
 journey.remember(19,11);journey.visits=1;
 auto oldRecord=[](){
  uint32_t h=journey.digest(60);
  return String((char*)&journey,60)+String((char*)&h,4);
 };
 sd[pathFor(active)]=String((char*)&live,sizeof live)+oldRecord();
 boot();assert(saveOK&&journey.finds[0].found==12&&!journey.finds[0].finder&&w.seed==old.world.seed);
 assert(beyond::intervene(w,journey,true,1));checkpoint();boot();
 assert(saveOK&&journey.finds[0].found==12&&journey.assists==1&&journey.wait(w.day())==360);
 checkpoint();sd[pathFor(active)].back()^=1;boot();assert(saveOK&&journey.assists==1);
 cfg.world=w.seed;strcpy(cfg.host,"test");prefs.putBytes("net",&cfg,sizeof cfg);nvs["touch"]="keep";
 fail=true;renewal::execute(false);fail=false;boot();assert(renewal::resume()&&w.seed==old.world.seed);
 renewal::Ticket t={w.seed,56,1,0,0,0};prefs.putBytes("renew",&t,sizeof t);
 inserted=false;auto before=nvs;boot();assert(!renewal::resume()&&before==nvs);
 inserted=true;boot();w.start(t.newId);journey={};beyond::geography(w,journey);checkpoint();
 boot();assert(!renewal::resume());boot();assert(renewal::resume()&&w.seed==56&&journey.assists==0&&readSlot(0)&&readSlot(1));
 assert(!sd.count("/GEN07A.SAV")&&sd["/other"]=="keep"&&nvs["touch"]=="keep");
 prefs.getBytes("net",&cfg,sizeof cfg);assert(cfg.world==56&&strlen(cfg.token)==64);
 renewal::execute(true);boot();assert(saveOK&&w.seed!=56&&!nvs.count("net")&&!nvs.count("touch"));
 inserted=false;boot();assert(saveOK&&w.tech.compact);auto seed=w.seed;
 nvs[pathFor(active)].resize(smallSize);nvs[pathFor(active)]+=oldRecord();
 boot();assert(saveOK&&w.seed==seed);
 nvs[pathFor(active)].resize(smallSize);boot();assert(saveOK&&w.seed==seed);
 checkpoint();boot();assert(saveOK&&w.seed==seed);renewal::execute(false);boot();assert(saveOK&&w.seed!=seed);
}
