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
bool full=false,renameFail=false,denyWrite=false;
struct SdFs{
 bool rename(String a,String b){if(renameFail||!sd.count(a)||sd.count(b))return false;sd[b]=sd[a];sd.erase(a);return true;}
 bool begin(int){return inserted;}
 bool exists(String k){return sd.count(k);}
 bool remove(String k){return sd.erase(k);}
};
struct FsFile{
 String k;size_t pos=0;
 bool open(String name,int flags){k=name;if(flags&O_CREAT){if(fail||((flags&O_EXCL)&&sd.count(k)))return false;sd[k].clear();}return sd.count(k);}
 size_t fileSize(){return sd[k].size();}
 size_t read(void *p,size_t n){assert(pos+n<=fileSize());memcpy(p,sd[k].data()+pos,n);pos+=n;return n;}
 size_t write(const void *p,size_t n){sd[k].append((const char*)p,n);return n;}
 bool sync(){return true;}void close(){}
};
struct{
 bool isKey(String k){return nvs.count(k);}
 size_t getBytesLength(String k){return isKey(k)?nvs[k].size():0;}
 size_t getBytes(String k,void *p,size_t n){auto l=getBytesLength(k);if(l>n||!l)return 0;memcpy(p,nvs[k].data(),l);return l;}
 size_t putBytes(String k,const void *p,size_t n){if(denyWrite||(full&&isKey(k)&&n>1000))return 0;nvs[k].assign((const char*)p,n);return n;}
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
 storageStop=nullptr;promoted=false;active=-1;saveOK=false;live={};journey={};havePrefs=true;newWorld=false;loadWorld();
}
int main(){
 Snapshot old={};old.world.start(0x509ee113);old.magic=0x474e0700;old.serial=71;
 for(int i=0;i<720;i++)old.world.step();
 old.check=checksum(old);assert(valid(old));
 sd["/GEN07A.SAV"]=String((char*)&old,sizeof old);sd["/other"]="keep";
 boot();assert(!w.named()&&worldName=="Oakhollow");assert(saveOK&&active==0&&w.seed==old.world.seed&&!memcmp(&w,&old.world,sizeof w));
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
 w.step();checkpoint();boot();assert(saveOK&&w.seed==seed);renewal::execute(false);boot();assert(saveOK&&w.seed!=seed);

 // Flash-only boot, a real time advance, then a full partition on replacement.
 sd.clear();nvs.clear();inserted=false;boot();assert(newWorld&&saveOK);
 assert(w.named());auto bornName=worldName;seed=w.seed;w.tech.era=4;w.tech.since[3]=1;
 for(unsigned j=0;j<5000;j++)w.step();
 journey.visits=42;checkpoint();assert(saveOK&&w.capacity()==50);
 full=true;w.step();checkpoint();assert(saveOK);full=false;
 auto savedTick=w.tick;boot();assert(w.tick==savedTick&&w.seed==seed);
 auto serial=live.serial;checkpoint();assert(saveOK&&live.serial==serial);
 denyWrite=true;w.step();checkpoint();assert(!saveOK&&*saveError);
 denyWrite=false;boot();assert(saveOK&&w.tick==savedTick);
 cfg.world=seed;strcpy(cfg.host,"example");prefs.putBytes("net",&cfg,sizeof cfg);
 auto flash=nvs;
 inserted=true;sd["/GEN09A.SAV"]="bad";boot();
 assert(!canWrite&&sd["/GEN09A.SAV"]=="bad"&&flash==nvs);
 sd.clear();sd["/GEN09A.SAV"]=String((char*)&old,sizeof old);
 beyond::Record other={};other.seal(old);sd["/GEN09A.SAV"]+=String((char*)&other,sizeof other);
 auto original=sd;boot();assert(saveOK&&w.seed==old.world.seed&&sd==original&&nvs==flash);
 sd.clear();fail=true;boot();assert(storageStop&&!saveOK&&flash==nvs);fail=false;
 inserted=false;boot();assert(saveOK&&w.seed==seed&&w.tick==savedTick);
 inserted=true;renameFail=true;boot();assert(storageStop&&!saveOK&&sd.count("/GENMOVE.TMP"));
 renameFail=false;boot();assert(w.named()&&worldName==bornName);assert(promoted&&saveOK&&!w.tech.compact&&w.capacity()==200);
 assert(w.seed==seed&&w.tick==savedTick&&journey.visits==42&&nvs["net"]==flash["net"]);
 assert(nvs["v7A"]==flash["v7A"]&&nvs["v7B"]==flash["v7B"]);
 w.step();checkpoint();boot();assert(!promoted&&w.tick==savedTick+1&&w.seed==seed);
 inserted=false;boot();assert(storageStop&&!canWrite&&!saveOK);
 inserted=true;auto originalSD=sd;sd.clear();boot();assert(storageStop&&sd.empty());
 sd=originalSD;boot();assert(saveOK&&w.tick==savedTick+1);
 for(int i=0;i<350000&&w.count()<=50;i++)w.step();
 assert(w.count()>50);checkpoint();boot();assert(w.count()>50&&saveOK);
 puts("Flash pressure, interrupted transfer, existing SD and missing SD tests passed");
}
