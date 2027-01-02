#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_ILI9341.h>
#include <SdFat.h>
#include <Preferences.h>

#ifdef GEN_WIDE
#include "wide.h"
wide::View wideLCD;
wide::View *lcd=&wideLCD;
#else
inline bool bootReleased(){return digitalRead(0);}
SPIClass lcdBus(HSPI);
Adafruit_ST7789 stPanel(&lcdBus, 15, 2, -1);
Adafruit_ILI9341 iliPanel(&lcdBus, 2, 15, -1);
Adafruit_SPITFT *lcd;

constexpr int BL=21, LEDS[]={4,16,17}, CS=33, CLK=25, DIN=32, DOUT=39;
#endif
Preferences prefs;
constexpr uint16_t bg=0x08e4, mint=0x5718, white=0xffff, grey=0xad97, blue=0x19cb;
bool mounted=false,newWorld=false;
unsigned long last=0, downAt=0;
#include "refresh.h"
void label(int x,int y,String s,uint16_t c=white,int size=2){
 if(refresh::text(x,y,s,c,size))return;
 refresh::reset();
 lcd->setTextSize(size);lcd->setTextColor(c);lcd->setCursor(x,y);lcd->print(s);
}
int stage=0;
#include "world.h"
#include "beyond.h"
#include "family_archive.h"
using namespace sim;
#ifdef GEN_WIDE
struct Point{int x,y;};
bool calibrated=true;
Point mapPoint(Point p){return p;}
bool touch(Point &p){
 if(wide::finger.origin!=wide::Hit::Map)return false;
 p={wide::finger.x,wide::finger.y};return true;
}
#else
// Independent software SPI for the XPT2046 keeps the two hardware buses free.
uint8_t transfer8(uint8_t v){
 uint8_t b=0;
 for(int i=7;i>=0;--i){
  digitalWrite(DIN,(v>>i)&1);digitalWrite(CLK,HIGH);delayMicroseconds(1);
  b=(b<<1)|digitalRead(DOUT);digitalWrite(CLK,LOW);delayMicroseconds(1);
 }
 return b;
}
int sample(int cmd){
 digitalWrite(CS,LOW);transfer8(cmd);delayMicroseconds(5);
 int a=transfer8(0);int b=transfer8(0);digitalWrite(CS,HIGH);
 return ((a<<8)|b)>>3;
}
struct Point{int x,y;};
Point corners[3];
bool calibrated=false;
bool touch(Point &p){
 if(sample(0xb0)<120)return false;
 int x=0,y=0;
 for(int i=0;i<5;++i){x+=sample(0xd0);y+=sample(0x90);}
 p={x/5,y/5};return sample(0xb0)>=120;
}
long determinant(){
 auto a=corners[0],b=corners[1],c=corners[2];
 return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
Point mapPoint(Point p){
 auto a=corners[0],b=corners[1],c=corners[2];
 float d=determinant();
 return {int(22+275.0f*((p.x-a.x)*(c.y-a.y)-(p.y-a.y)*(c.x-a.x))/d),
 int(51+131.0f*((b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x))/d)};
}
#endif
void target(){refresh::reset();
 lcd->fillRect(0,36,320,169,bg);
 int x=stage==1?297:22,y=stage==2?182:51;
 lcd->drawCircle(x,y,12,mint);lcd->fillCircle(x,y,3,white);
 label(35,95,"Tap target "+String(stage+1)+" of 3");
 label(52,124,"Lift between taps",grey);
}
Snapshot live={},scratch={};
beyond::Record journey={},candidateRecord={};
World &w=live.world;
SdFs disk;
bool havePrefs=false,canWrite=false,saveOK=false,dirty=true;
int active=-1,screen=0,rate=1,selected=-1;
uint32_t lastSave=0,lastTick=0,lastFrame=0;
String device,worldName;
const char *saveError="";
const char *storageStop=nullptr;
bool promoted=false;
bool flashPresent(){return havePrefs&&(prefs.isKey("v7A")||prefs.isKey("v7B"));}
const char* pathFor(int slot){return mounted?(slot?"/GEN09B.SAV":"/GEN09A.SAV"):(slot?"v7B":"v7A");}
uint32_t archived=0;
bool archiveOK=true;
void archiveLog(){
 static uint32_t retry=0;
 if(!mounted||!canWrite||archived==w.events||(!archiveOK&&int32_t(millis()-retry)<0))return;
 retry=millis()+30000;
 FsFile file;
 String path="/G"+String(w.seed,HEX)+".CSV";
 if(!file.open(path.c_str(),O_CREAT|O_APPEND|O_WRONLY)){archiveOK=false;return;}
 if(w.events-archived>12)archived=w.events-12;
 while(archived<w.events){
  auto &e=w.journal[archived%12];
  char line[100];int len=snprintf(line,sizeof line,"%u,%u,%u,%u,%d,%u,%u\n",archived+1,e.day,e.kind,e.id,w.count(),w.food,w.wood);
  if(file.write(line,len)!=size_t(len))break;
  archived++;
 }
 archiveOK=file.sync()&&archived==w.events;file.close();
}
bool registryOK=true;
uint32_t recorded=0;
void saveRegistry(){
 if(!mounted||!saveOK||!canWrite||recorded==w.registry.total)return;
 FsFile f;
 String name="/F"+String(w.seed,HEX)+".CSV";
 registryOK=f.open(name.c_str(),O_RDWR|O_CREAT)&&flushRegistry(f,w,havePrefs&&prefs.getUInt("sdHome",0)==w.seed);
 f.close();
 if(registryOK)recorded=w.registry.total;
}
bool oldPresent=false;
static uint8_t *const migrationBuffer=(uint8_t*)&scratch;
bool importPrevious(int version){

 auto raw=migrationBuffer;
 const size_t bytes=version==6?(mounted?v6Bytes:4508):version==5?v5Bytes:version==4?v4Bytes:version==3?v3Bytes:previousBytes;
 for(int i=0;i<2;i++){
  const char* path=version==6?(mounted?(i?"/GEN06B.SAV":"/GEN06A.SAV"):(i?"v6B":"v6A")):version==5?(mounted?(i?"/GEN05B.SAV":"/GEN05A.SAV"):(i?"v5B":"v5A")):version==4?(mounted?(i?"/GEN04B.SAV":"/GEN04A.SAV"):(i?"v4B":"v4A")):version==3?(mounted?(i?"/GEN03B.SAV":"/GEN03A.SAV"):(i?"v3B":"v3A")):mounted?(i?"/GEN02B.SAV":"/GEN02A.SAV"):(i?"v2B":"v2A");
  bool ok=false;
  if(mounted){
   if(!disk.exists(path))continue;
   oldPresent=true;
   FsFile f;if(!f.open(path,O_RDONLY))continue;
   ok=f.fileSize()==bytes&&f.read(raw,bytes)==bytes;f.close();
  }else if(havePrefs&&prefs.isKey(path)){
   oldPresent=true;
   ok=prefs.getBytesLength(path)==bytes&&prefs.getBytes(path,raw,bytes)==bytes;
  }
  if(ok&&(version==6?(mounted?migrate6(raw,bytes,scratch):unpackSmall(scratch,true)):version==5?fromV5(raw,bytes,scratch):version==4?fromV4(raw,bytes,scratch):version==3?fromV3(raw,bytes,scratch):fromV2(raw,bytes,scratch))&&scratch.serial>live.serial)live=scratch;
 }
 return live.serial!=0;
}
bool importOld(){
 auto raw=migrationBuffer;
 if(disk.exists("/GEN02A.SAV")||disk.exists("/GEN02B.SAV"))return false;
 for(auto path:{"/GEN01A.SAV","/GEN01B.SAV"}){
  FsFile f;
  if(!f.open(path,O_RDONLY))continue;
  bool good=f.fileSize()==legacyBytes&&f.read(raw,legacyBytes)==legacyBytes;
  f.close();
  if(good&&upgrade(raw,legacyBytes,scratch)&&scratch.serial>live.serial)live=scratch;
 }
 return live.serial!=0;
}
constexpr size_t flashBytes=smallSize+sizeof(beyond::Record);
static_assert(flashBytes<sizeof scratch,"compact record size");
bool readSlot(int slot,bool old=false,const char *stageFile=nullptr){
 const char *key=old?(slot?"/GEN07B.SAV":"/GEN07A.SAV"):pathFor(slot);
 candidateRecord={};bool v9=false;
 if(mounted){
  FsFile f;if(!f.open(stageFile?stageFile:key,O_RDONLY))return false;
  v9=!old&&f.fileSize()==sizeof scratch+64;
  size_t ext=v9?64:sizeof candidateRecord;
  bool ok=f.fileSize()==sizeof scratch+(old?0:ext)&&f.read(&scratch,sizeof scratch)==sizeof scratch;
  if(ok&&!old)ok=f.read(&candidateRecord,ext)==ext;
  f.close();if(!ok)return false;
 }else{
  if(!havePrefs)return false;
  size_t len=prefs.getBytesLength(key);old=len==smallSize;
  v9=len==smallSize+64;
  if((!old&&!v9&&len!=flashBytes)||prefs.getBytes(key,&scratch,len)!=len)return false;
  if(!old)memcpy(&candidateRecord,(uint8_t*)&scratch+smallSize,len-smallSize);
  if(!unpackSmall(scratch))return false;
 }
 if(v9&&!candidateRecord.import9())return false;
 return valid(scratch)&&(old||candidateRecord.validFor(scratch));
}
bool sameRecord(){
 return !memcmp(&scratch,&live,sizeof live)&&!memcmp(&candidateRecord,&journey,sizeof journey);
}
bool writeFlash(const char *key){
 scratch=live;packSmall(scratch);
 memcpy((uint8_t*)&scratch+smallSize,&journey,sizeof journey);
 return prefs.putBytes(key,&scratch,flashBytes)==flashBytes;
}
void checkpoint(){
 lastSave=millis();saveError="";
 if(!canWrite){saveError="Storage locked";saveOK=false;return;}
 // An unchanged, verified checkpoint is sufficient for settings changes.
 if(!mounted&&active>=0&&saveOK&&!prefs.isKey("renew")&&readSlot(active)&&sameRecord())return;
 int slot=active==0?1:0;
 live.serial++;live.check=checksum(live);journey.seal(live);
 const char* key=pathFor(slot);
 bool ok=false;
 if(mounted){
  FsFile f;
  if(f.open(key,O_CREAT|O_TRUNC|O_WRONLY)){
   ok=f.write(&live,sizeof live)==sizeof live&&f.write(&journey,sizeof journey)==sizeof journey&&f.sync();f.close();
  }
 }else{
  ok=writeFlash(key);
  // Preferences may require space for a third blob when replacing the older
  // checkpoint. Only reclaim a verified older copy of this exact town.
  if(!ok&&active>=0&&readSlot(slot)&&scratch.world.seed==w.seed&&scratch.serial<live.serial-1&&
     readSlot(active)&&scratch.world.seed==w.seed&&scratch.serial==live.serial-1&&
     !prefs.isKey("renew")&&prefs.remove(key))ok=writeFlash(key);
 }
 saveOK=ok&&readSlot(slot)&&sameRecord();
 if(saveOK){active=slot;saveRegistry();}
 else{
  saveError=mounted?(ok?"SD verification failed":"SD write failed"):
                    (ok?"Flash verification failed":"Flash write failed. Check space.");
  live.serial--;live.check=checksum(live);journey.seal(live);
 }
 dirty=true;
}

// Called only after checking all supported SD save generations. The flash
// slots remain untouched. The marker prevents a stale fork on card removal.
void moveFlashToSD(){
 const char *temp="/GENMOVE.TMP";
 const char *dest=pathFor(0);
 bool staged=disk.exists(temp);
 storageStop="SD transfer paused";canWrite=saveOK=false;
 mounted=false;
 int source=-1;
 for(int i=0;i<2;i++){
  if(!readSlot(i)||scratch.serial<=live.serial)continue;
  live=scratch;journey=candidateRecord;source=i;
 }
 mounted=true;
 if(source<0||!w.tech.compact||!w.seed||live.serial==UINT32_MAX){storageStop="Flash save unreadable";return;}
 if(prefs.isKey("sdHome")&&(!staged||prefs.getUInt("sdHome",0)!=w.seed)){
  storageStop="Insert original SD";return;
 }
 char path[32];
 for(char prefix:{'F','G'}){
  snprintf(path,sizeof path,"/%c%x.CSV",prefix,unsigned(w.seed));
  if(disk.exists(path)){storageStop="SD has town history";return;}
 }
 w.tech.compact=0;
 live.serial++;live.check=checksum(live);journey.seal(live);
 if(!staged){
  FsFile f;
  if(!f.open(temp,O_CREAT|O_EXCL|O_WRONLY)){storageStop="Cannot create SD save";return;}
  bool ok=f.write(&live,sizeof live)==sizeof live&&f.write(&journey,sizeof journey)==sizeof journey&&f.sync();
  f.close();
  if(!ok){disk.remove(temp);storageStop="SD transfer write failed";return;}
 }
 if(!readSlot(0,false,temp)||!sameRecord()){
  storageStop="Check GENMOVE.TMP";return;
 }
 if(!prefs.isKey("sdHome")&&prefs.putUInt("sdHome",w.seed)!=4){
  storageStop="Flash marker failed";return;
 }
 if(disk.exists(dest)||disk.exists(pathFor(1))||!disk.rename(temp,dest)){
  storageStop="SD rename failed";return;
 }
 if(!readSlot(0)||!sameRecord()){storageStop="SD verification failed";return;}
 active=0;saveOK=canWrite=promoted=true;storageStop=nullptr;
 archived=w.events;lastSave=millis();
}
void loadWorld(){
#ifdef GEN_WIDE
 SPI.begin(12,13,11,-1);
 mounted=disk.begin(SdSpiConfig(255,SHARED_SPI,SD_SCK_MHZ(4),&SPI));
#else
 SPI.begin(18,19,23,5);
 mounted=disk.begin(SdSpiConfig(5,SHARED_SPI,SD_SCK_MHZ(4),&SPI));
#endif
 device=mounted?"SD":havePrefs?"FLASH":"RAM";
 canWrite=mounted||havePrefs;

 if(!mounted&&havePrefs&&prefs.isKey("sdHome")){
  storageStop="Insert original SD";saveOK=canWrite=false;return;
 }
 bool existing=false;
 for(int i=0;i<2;i++){
  if(mounted?disk.exists(pathFor(i)):(havePrefs&&prefs.isKey(pathFor(i))))existing=true;
  if(readSlot(i)&&scratch.serial>live.serial){live=scratch;journey=candidateRecord;active=i;}
 }

 if(havePrefs&&prefs.isKey("renew")){
  worldName=places::Name(w.seed,w.named()).text;archived=w.events;
  saveOK=active>=0;canWrite=saveOK;
  return; // resume verifies the original medium and seed before any writes
 }
 bool migrated=false;
 if(mounted&&active<0&&!existing){
  for(int i=0;i<2;i++){
   if(disk.exists(i?"/GEN07B.SAV":"/GEN07A.SAV"))existing=true;
   if(readSlot(i,true)&&scratch.serial>live.serial){live=scratch;migrated=true;}
  }
 }
 if(active<0&&!existing&&!migrated){
  migrated=importPrevious(6);
  if(!migrated&&!oldPresent)migrated=importPrevious(5);
  if(!migrated&&!oldPresent)migrated=importPrevious(4);
  if(!migrated&&!oldPresent)migrated=importPrevious(3);
  if(!migrated&&!oldPresent)migrated=importPrevious(2);
  if(!migrated&&!oldPresent&&mounted)migrated=importOld();
  existing=oldPresent;
 }
 if(havePrefs&&prefs.isKey("trial")&&((active<0&&!migrated)||!mounted||prefs.getUInt("trialSeed",0)!=w.seed)){
  canWrite=false;saveOK=false;device="TRIAL LOCK";return;
 }
 if(mounted&&active<0&&!existing&&!migrated){
  if(!havePrefs){storageStop="Cannot check internal flash";saveOK=canWrite=false;return;}
  if(disk.exists("/GEN01A.SAV")||disk.exists("/GEN01B.SAV"))existing=true;
  if(!existing&&(flashPresent()||disk.exists("/GENMOVE.TMP")||(havePrefs&&prefs.isKey("sdHome")))){
   moveFlashToSD();
   if(storageStop)return;
  }
 }
 if(migrated){
  archived=w.events;w.tech.compact=!mounted;
  checkpoint();
 }else if(active<0){
  if(mounted&&(disk.exists("/GEN01A.SAV")||disk.exists("/GEN01B.SAV")))existing=true;
  if(existing){canWrite=false;device="RAM LOCK";}
  newWorld=!existing&&havePrefs;
  live.magic=0x474e0700;w.start(esp_random());w.nameMark=places::edition;beyond::geography(w,journey);w.tech.compact=!mounted;checkpoint();
 }else {saveOK=true;archived=w.events;saveRegistry();}
 archiveLog();
 worldName=places::Name(w.seed,w.named()).text;
 Serial.printf("Genesis 0.11.3 seed %08X tick %u store %s\n",w.seed,w.tick,device.c_str());
}
String personById(uint32_t id){
 uint32_t h=id*2654435761u+w.seed;
 return String(heroFirst(h))+heroLast(h)+" #"+String(id);
}
String citizenName(const Person &p){return personById(p.id);}
GFXcanvas16 tile(8,8);
uint32_t cacheTile[N];
struct Occupancy {int16_t cells[N];};
// Landmark sprites are visual overlays. Keep the underlying terrain traversable.
int landmark(int i){
 int x=i%W,y=i/W;
 if(y==11&&w.built(2)&&x>0&&w.map[i]!=Sea&&w.map[i-1]==Sea)return 2;
 if(x>=16&&x<=24&&(y==4||y==18)&&!(x%2)){
  const uint8_t ids[]={0,1,3,4,6,7,8,9,10,0};
  int j=ids[(x-16)/2+(y==18?5:0)];
  if(w.built(j)&&w.map[i]!=Hut)return j;
 }
 return w.built(5)&&((y==11&&x<30&&x>9)||(x==20&&y>4&&y<18))&&w.map[i]==Grass?5:-1;
}
void civic(int j,bool night){
 uint16_t stone=night?0x73af:0xdf3a,roof=night?0x8250:0xc207;
 if(j==5){tile.fillRect(0,2,8,4,stone);tile.drawFastHLine(1,4,3,grey);return;}
 if(j==0){for(int x=0;x<8;x+=2){tile.drawFastVLine(x,1,7,0x9322);tile.drawFastVLine(x,2,4,0xff05);}return;}
 if(j==2){for(int y=1;y<7;y+=2)tile.drawFastHLine(0,y,8,0xbca9);tile.drawFastVLine(2,0,8,0x6204);return;}
 if(j==1){tile.fillCircle(4,4,3,stone);tile.fillCircle(4,4,2,0x24be);return;}
 if(j==10){tile.fillRect(3,1,2,6,stone);tile.fillRect(1,6,6,2,grey);tile.drawPixel(3,0,0xff05);return;}
 tile.fillRect(1,3,6,5,stone);tile.fillTriangle(0,3,4,0,7,3,j==9?0x42bf:roof);
 tile.fillRect(3,5,2,3,0x3104);
 if(j==6){tile.fillRect(1,3,6,5,white);tile.drawFastVLine(4,3,5,0xf800);tile.drawFastHLine(2,5,5,0xf800);}
 if(j==4||j==9)for(int x=1;x<8;x+=2)tile.drawFastVLine(x,3,j==4?2:5,white);
 if(j==8)for(int x=0;x<8;x+=6){tile.fillRect(x,1,2,7,stone);tile.drawPixel(x,0,stone);}
 if(j==3)tile.fillRect(1,0,2,4,grey);
}
#include "legend.h"
void paintTile(int i,int kind,int frame,bool night,bool shore,bool sailing,bool grave,int site,int phase,bool gathers,int era){
  uint32_t h=(i*2654435761u)^w.seed;
  uint16_t grass=night?0x19e7:((h>>12)%3==0?0x75a9:0x6d68);
  tile.fillScreen(grass);
  tile.drawPixel(h%7,(h>>6)%7,night?0x2b08:0x960c);
  if(kind==Sea){
   tile.fillScreen(night?0x0929:0x2496);
   if(i%7==0)tile.drawFastHLine(frame+1,3,4,night?0x228f:0x86fa);
   if(shore){tile.drawFastVLine(6,0,8,0x9f5d);tile.drawFastVLine(7,0,8,0xff16);}
   if(sailing){
    tile.drawFastVLine(3,0,6,0x6204);
    tile.fillTriangle(4,0,4,4,7,4,white);
    tile.fillTriangle(2,2,2,4,0,4,0xff92);
    tile.drawFastHLine(0,5,8,0xfa20);tile.drawFastHLine(1,6,6,0x9204);
    tile.drawFastHLine(2,7,4,0x86fa);
   }
  }else if(kind==Tree){
   tile.drawFastHLine(1,7,6,0x39e4);tile.fillRect(3,5,2,3,0x6204);tile.fillTriangle(0,6,4,0,7,6,0x1226);
   tile.fillTriangle(1,4,4,0,5,4,night?0x1b08:0x2c29);
  }else if(kind==Berry){
   tile.fillCircle(3,4,3,0x2326);tile.fillRect(2,2,2,2,0xfaad);tile.drawPixel(5,5,0xff51);
  }else if(kind==Rock){
   tile.fillTriangle(0,7,4,0,7,7,0x52cc);tile.fillTriangle(0,7,4,0,4,7,0x94b1);tile.fillTriangle(2,3,4,0,6,3,0xdefc);tile.drawPixel(4,1,white);
  }else if(kind==Hut){
   tile.fillRect(1,3,6,5,0xff36);tile.drawFastHLine(1,7,6,0x39e4);tile.fillRect(3,5,2,3,0x6204);tile.fillRect(5,0,1,3,0x50e3);tile.fillTriangle(0,3,4,0,7,3,0xb1e4);tile.drawLine(0,3,4,0,0xf469);tile.drawPixel(5,5,night?0xff00:0x2496);tile.drawFastHLine(1,7,6,0x8ae3);
  }else if(kind==Camp){
   tile.fillCircle(4,4,3,0x6204);tile.fillTriangle(2,5,4,frame,6,5,0xfa20);tile.fillRect(3,4,2,2,0xffc0);
  }
  if(kind==Hut&&era){
   tile.fillRect(1,4,6,4,era>=3?0xbdf6:0xff32);
   tile.fillRect(3,5,2,3,0x3104);tile.drawPixel(5,5,night?0xff20:0x2cfc);
   if(era>=2)tile.fillTriangle(0,3,4,0,7,3,era==4?0x4258:0xf262);
  }
  if(site>=0)civic(site,night);
  if(grave){
   tile.fillRect(0,0,8,8,night?0x1127:0x42e7);
   tile.fillRect(1,6,6,1,grey);tile.fillRect(2,2,4,4,0xc618);
   tile.fillRect(3,1,2,4,0xc618);tile.drawPixel(6,5,0xff92);
  }
  if(phase>=0){
   int y=phase==0?3:phase==1?2:1;
   tile.fillRect(2,y,4,7-y,0x1083);tile.fillRect(3,y,2,2,0xff16);
   tile.fillRect(2,y+2,4,5-y,phase==1?0x3edf:gathers?0xfba6:0x87ff);
   if(phase==3){tile.fillRect(2,0,4,2,white);tile.drawFastVLine(6,4,4,0x9204);}
   tile.drawPixel(2+frame*3,7,0x0841);
  }
}
void sampleTile(int id,bool night=false){
 const int kinds[]={Sea,Sea,Grass,Tree,Berry,Rock,Camp};
 const int phases[]={0,1,2,2,3};
 paintTile(14,id<7?kinds[id]:id<12?Hut:id==29?Sea:Grass,0,night,id==1,id==29,id==23,
  id>=12&&id<=22?id-12:-1,id>=24&&id<29?phases[id-24]:-1,id==26,id>=7&&id<12?id-7:0);
}
void refresh::glyph(int id,int x,int y,int scale,int offset,Adafruit_GFX &target){
 sampleTile(id);
 for(int r=0;r<8;r++)for(int c=0;c<8;c++)target.fillRect(x+c*scale,y+r*scale-offset,scale,scale,tile.getBuffer()[8*r+c]);
}
void icon8(int id,int x,int y,int scale){
 if(refresh::room())refresh::buf->ops[refresh::count++]={int16_t(x),int16_t(y),int16_t(scale),int16_t(8*scale),uint16_t(id),0,255};
 else refresh::glyph(id,x,y,scale,0,*lcd);
}
int tileInfo(int i){
 if(w.registry.total&&i>=home+6*W-1&&i<=home+6*W+1)return 23;
 if(w.sailTile()==i)return 29;
 int j=landmark(i);
 if(j>=0)return 12+j;
 if(w.map[i]==Hut)return 7+w.tech.era;
 if(w.map[i]==Camp)return 6;
 if(w.map[i]==Sea)return i%W<39&&w.map[i+1]!=Sea?1:0;
 return w.map[i]+1;
}
namespace scenery {void erase();void draw();}
#include "desk.h"
void landscape(){
 desk::prepare();
 scenery::erase();
 auto &occupied=transient::acquire<Occupancy>().cells;
 memset(occupied,-1,sizeof occupied);
 for(int j=0;j<limit;j++)if(w.people[j].health&&w.people[j].id!=w.age.leader)occupied[w.people[j].pos]=j;
 int boat=w.sailTile();
 bool night=w.tick%10>=8;
 for(int i=0;i<N;i++){
  int k=occupied[i],kind=w.map[i],frame=(millis()/450+i)%2;
  int phase=k>=0?w.stageOf(w.people[k]):0;
  bool grave=w.registry.total&&i>=home+6*W-1&&i<=home+6*W+1;
  int site=landmark(i);
  uint32_t code=1+kind+16*(k+1)+4096*night+8192*((k>=0||kind==Camp||(kind==Sea&&i%7==0))?frame:0)
    +16384*phase+65536*grave+131072*(i==boat)+262144*(site+1)+4194304*w.tech.era+33554432u*(k>=0&&w.people[k].skill);
  if(cacheTile[i]==code)continue;
  cacheTile[i]=code;
  paintTile(i,kind,frame,night,i%W<39&&w.map[i+1]!=Sea,i==boat,grave,site,k>=0?phase:-1,k>=0&&w.people[k].skill,w.tech.era);
  desk::paint(i);
  lcd->drawRGBBitmap((i%W)*8,24+(i/W)*8,tile.getBuffer(),8,8);
 }
 scenery::draw();
}
const char* jobs[]={"Idle","Foraging","Logging","Returning","Resting","Exploring"};
const char* seasons[]={"Spring","Summer","Autumn","Winter"};
String saveText(){return device+(saveOK?" OK":canWrite?" FAIL":" ONLY");}
#ifdef GEN_WIDE
const char* displayNames[]={"S3 RGB 800x480 beta"};
constexpr int displayMode=0;
void chooseDisplay(){
 refresh::reset();lcd->fillScreen(bg);label(12,42,"Wide beta",mint);
 label(12,90,"Fixed RGB and capacitive touch",white,1);
 label(12,120,"Use the BOOT pad on the right.",white,1);
 delay(1500);dirty=true;
}
#else
#include "display_ui.h"
#endif
#include "network.h"
#include "chronicle.h"
#include "keeper_reset.h"
#include "keeper_ui.h"
constexpr int diagnosticsPage=18;
void render(){
 if(screen==0&&!refresh::mapVisible)memset(cacheTile,0,sizeof cacheTile);
 int pop=w.count();
#ifdef GEN_WIDE

#else
 digitalWrite(4,pop&&w.food>=pop);digitalWrite(16,!pop||w.food<pop);
 if(!pop)digitalWrite(4,HIGH);
#endif
 if(screen==0){landscape();refresh::mapVisible=true;}else desk::shown=false;
 if(dirty||millis()-last>950){
  last=millis();
  bool skipBody=!dirty&&!refresh::invalid&&screen==2&&(bookPage==indexPage||bookPage==indexPage+1);
  refresh::begin();
  refresh::rect(0,0,320,24,bg);
  label(5,worldName.length()>10?8:4,worldName,mint,worldName.length()>10?1:2);
  label(134,8,"Y"+String(w.day()/360+1)+" D"+String(w.day()%360+1)+" "+seasons[(w.day()/90)%4],white,1);
  label(236,8,saveText(),saveOK?mint:0xfba6,1);
  if(screen==0){
   uint16_t wc=WiFi.status()==WL_CONNECTED?mint:cfg.ssid[0]&&!wifiOff?0xff92:blue;
   for(int k=0;k<3;k++)refresh::rect(289+3*k,14-3*k,2,3+3*k,wc);
   label(300,8,"B",advertising?mint:cfg.ble?0xff92:blue,1);
   if(offered)label(311,8,"!",0xff92,1);
  }
  if(screen==0){
   refresh::rect(0,200,320,40,bg);
   label(6,205,inspectMode?String("INSPECT  Tap a tile  /  Map cancels"):pop?String(eras7[w.tech.era])+" "+String(pop)+"/"+String(w.capacity())+"  Food "+String(w.food)+"  Wood "+String(w.wood)+"  H "+String(w.huts):String("Civilization extinct"),white,1);
  }else if(!skipBody){
   refresh::rect(0,24,320,196,bg);
   if(screen==1){
    if(selected<0||!w.people[selected].health){
     selected=-1;for(int i=0;i<limit;i++)if(w.people[i].health){selected=i;break;}
    }
    if(selected>=0){
     auto &p=w.people[selected];
     String first=citizenName(p);first=first.substring(0,first.indexOf(' '));
     label(10,32,first+" "+w.surname(w.lineage[selected].house),mint);
     label(212,36,"Age "+String(p.ageDays/360),white,1);
     const char* traits[]={"Hardy","Curious","Thrifty","Crafty"};
     auto &skill=w.xp[selected];
     String job=p.id==w.age.leader?"Away":p.ageDays>=25200&&w.custom(World::Retirement)&&p.job==Rest?"Retired":jobs[p.job];
     label(10,56,job+"  /  "+traits[w.trait(p)]+"  /  "+(w.tech.craft[selected]?roles7[w.tech.craft[selected]-1]:"Apprentice"),grey,1);
     int values[]={p.health,p.energy,p.hunger};const char* keys[]={"Health","Energy","Hunger"};
     for(int i=0;i<3;i++){
      int y=76+18*i;label(10,y,keys[i],white,1);refresh::rect(70,y,200,8,blue);
      refresh::rect(70,y,values[i]*2,8,i==2?0xfba6:mint);label(280,y,String(values[i]),white,1);
     }
     const char* stages[]={"Child","Teen","Adult","Elder"};
     label(10,135,String(stages[w.stageOf(p)])+" #"+String(p.id)+"  Gen "+(w.lineage[selected].generation?String(w.lineage[selected].generation):String("?"))+"  Children "+String(w.children(p.id)),grey,1);
     label(232,149,"Tap: Tree",mint,1);
     label(10,149,p.parent?"Parent: "+personById(p.parent):String("Founding citizen"),white,1);
     label(10,162,"Food XP "+String(skill.food)+"  Wood XP "+String(skill.wood)+"  Trade XP "+String(w.tech.practice[selected]),grey,1);
     menuButton(6,177,94,"Prev");
     menuButton(107,177,106,w.living(p.parent)?"Parent":"Oldest");
     menuButton(220,177,94,"Next");
    }else label(12,44,"No survivors");
   }
   if(screen==2)chronicle();
   if(screen==19)drawTree();
   if(screen==3){
    label(10,32,"System",mint);
    label(220,36,"v" GEN_VERSION,grey,1);
    label(10,61,"World #"+String(w.seed,HEX),white,1);
    label(171,61,"Save "+String(live.serial),white,1);
    label(10,80,saveText(),saveOK?mint:0xfba6,1);
    label(115,80,WiFi.status()==WL_CONNECTED?"Wi-Fi online":wifiOff||!cfg.ssid[0]?"Wi-Fi off":"Wi-Fi joining",white,1);
    label(246,80,cfg.ble?"BLE on":"BLE off",white,1);
    String upload=!registryOK?String("Family archive error"):archiveOK?"Upload  "+reportStatus:String("SD log error");
    label(10,98,upload.substring(0,50),archiveOK&&registryOK?grey:0xfba6,1);
    panel::tileButton(5,113,151,32,"Network");panel::tileButton(163,113,151,32,offered?"Update!":"Updates");
    panel::tileButton(5,147,151,32,"Trends");panel::tileButton(163,147,151,32,"Diagnostics");
    panel::tileButton(5,181,151,33,"Keeper",true);panel::tileButton(163,181,151,33,"Clock");
   }
   if(screen==diagnosticsPage){
    label(10,32,"Diagnostics",mint);
    const char* rows[]={"Free heap","Minimum heap","Largest block"};
    uint32_t sizes[]={ESP.getFreeHeap(),ESP.getMinFreeHeap(),ESP.getMaxAllocHeap()};
    for(int i=0;i<3;i++){
     label(10,62+i*25,rows[i],grey,1);
     label(182,58+i*25,String(sizes[i]/1024)+" KiB",white);
    }
    label(10,130,radioSummary(),mint,1);
    label(10,145,*saveError?saveError:mounted?(archiveOK?"SD journal ready":"SD journal error"):"Flash: 50 max. Blank SD upgrades on boot.",*saveError?0xfba6:grey,1);
    menuButton(6,177,151,"Back");menuButton(163,177,151,"Display");
    label(10,160,displayNames[displayMode],mint,1);
    label(182,160,refresh::strip.getBuffer()?"UI buffered":"UI direct",grey,1);
   }
  }
  if(care::activePage())care::draw();
  if(screen==4){
   label(10,32,"Population & stores",mint);
   label(10,56,"Peak "+String(w.peak)+"   Births "+String(w.births())+"   Deaths "+String(w.deaths()),white,1);
   int n=w.samples>24?24:w.samples;
   const char* keys[]={"People","Food","Wood"};
   const int values[]={pop,w.food,w.wood};
   const uint16_t colors[]={mint,0xff26,0xfba6};
   for(int k=0;k<3;k++){
    int y=76+36*k;
    label(10,y,keys[k],colors[k],1);label(10,y+11,String(values[k]),white,2);
    int vals[25],high=1;
    for(int i=0;i<=n;i++){
     const auto &v=w.series[(w.samples-n+i)%24];
     vals[i]=i==n?values[k]:k==0?v.pop:k==1?v.food:v.wood;
     if(vals[i]>high)high=vals[i];
    }
    refresh::rect(87,y+26,222,1,blue);
    for(int i=0;i<=n;i++){
     int height=(vals[i]*25+high-1)/high;
     if(height)refresh::rect(302-(n-i)*9,y+26-height,6,height,colors[k]);
    }
   }
   label(10,191,n?"30-day history + now | Each row scaled":"First sample after 30 days",grey,1);
  }
  if(screen==8)updatePanel();
  if(screen==5)networkPanel();
  if(screen==6||screen==7)confirmPanel();
  const int tab=screen==19?1:screen>3?3:screen;
  const char* tabs[]={"Map","People","Log","System"};
  for(int i=0;i<5;i++){
   refresh::rect(i*64,220,63,20,i==tab?mint:blue);
   refresh::rect(i*64+63,220,1,20,bg);
   String t=i==4?(rate?String(rate)+"x":String("Pause")):String(i==3&&offered?"Update":tabs[i]);
   label(i*64+32-3*t.length(),226,t,i==tab?bg:white,1);
  }
  refresh::finish(screen==0,skipBody);
  dirty=false;
 }
}
void nextPerson(int direction=1){
 for(int i=0;i<limit;i++){selected=(selected+limit+direction)%limit;if(w.people[selected].health)return;}
}
void tap(Point q){
 if(q.x<0||q.y<0||q.x>=320||q.y>=240||(q.y>=215&&q.y<220))return;
 if(q.y>=220){
  inspectMode=false;
  if(q.x>=256){rate=rate==1?6:rate==6?24:rate==24?0:1;lastTick=millis();}
  else{screen=q.x/64;if(screen==2){bookPage=indexPage;storyChoice=-1;}}
 }else if(screen==0){
  if(inspectMode&&q.y>=24&&q.y<200){
   inspected=tileInfo((q.y-24)/8*W+q.x/8);inspectMode=false;screen=2;bookPage=20;dirty=true;return;
  }
  inspectMode=false;
  if(q.y>=200||q.y<24){screen=2;bookPage=16;dirty=true;return;}
  if(w.registry.total&&q.y>=152&&q.y<174&&q.x>=145&&q.x<183){screen=2;bookPage=12;stoneOffset=0;dirty=true;return;}
  if(q.y>=24&&q.y<200&&w.map[((q.y-24)/8)*W+q.x/8]==Sea){screen=2;bookPage=9;storyChoice=-1;dirty=true;return;}
  int best=17*17;
  for(int i=0;i<limit;i++){
   auto &p=w.people[i];if(!p.health||p.id==w.age.leader)continue;
   int x=q.x-4-(p.pos%W)*8,y=q.y-28-(p.pos/W)*8;
   if(x*x+y*y<best){best=x*x+y*y;selected=i;screen=1;}
  }
 }else if(screen==1){
  if(q.y>=127&&q.y<175&&selected>=0&&w.people[selected].health){
   treeFocus=w.people[selected].id;screen=19;
  }else if(q.y>=175&&q.x>=104&&q.x<216&&selected>=0){
   auto parent=w.living(w.people[selected].parent);
   if(parent)selected=int(parent-w.people);
   else for(int i=0;i<limit;i++)if(w.people[i].health&&
     (!w.people[selected].health||w.people[i].ageDays>w.people[selected].ageDays))selected=i;
  }else nextPerson(q.y>=175&&q.x<104?-1:1);
 }
 else if(screen==19){
  if(q.y>=175){
   if(q.x>=104&&q.x<216){
    int i=w.slotOf(treeFocus);if(i>=0)selected=i;screen=1;
   }else{
    uint32_t id=q.x<104?recordedParent(treeFocus):firstChild(treeFocus);
    if(id)treeFocus=id;
   }
  }
 }
 else if(screen==2){turnBook(q);if(inspectMode)screen=0;}
 else if(screen==3){
  if(q.y>=113&&q.y<145)screen=q.x<160?5:8;
  if(q.y>=147&&q.y<179)screen=q.x<160?4:diagnosticsPage;
  if(q.y>=181&&q.y<214){desk::draft=desk::opt;desk::failed=false;screen=q.x<160?care::Menu:care::ClockPage;}
 }
 else if(care::activePage())care::tapHere(q);
 else if(screen==diagnosticsPage){if(q.y>=177){if(q.x<160)screen=3;else chooseDisplay();}}
 else if(screen==8){if(q.y>=162&&q.y<=198){if(q.x<160){lcd->fillScreen(bg);label(12,90,"Checking...",mint);checkRelease();}else if(offered)installRelease();else screen=3;}}

 else if(screen==4)screen=3;
 else if(screen==5){
  if(q.y>=86&&q.y<122){
   if(q.x<160||!cfg.ssid[0]){if(!scenery::scanning)panel::scan();else reportStatus="Scan busy";}else panel::go(panel::Power);
  }else if(q.y>=129&&q.y<165)panel::showObs();
  else if(q.y>=172&&q.y<208){if(q.x<160)screen=6;else panel::go(panel::Advanced);}
 }else if(screen>=6&&q.y>=162&&q.y<=198){
  if(q.x<160)screen=5;else changeRadio();
 }
 dirty=true;
}
void setup(){
 Serial.begin(115200);
#ifdef GEN_WIDE
 if(!wide::begin()){
  Serial.println("Wide beta: PSRAM, expander, GT911 or RGB failed");
  while(true)delay(500);
 }
 lcd->setTextWrap(false);
 havePrefs=prefs.begin("genesis01",false);
#else
 pinMode(0,INPUT_PULLUP);
 for(int pin:LEDS){pinMode(pin,OUTPUT);digitalWrite(pin,HIGH);}
 pinMode(BL,OUTPUT);pinMode(CS,OUTPUT);digitalWrite(CS,HIGH);
 pinMode(CLK,OUTPUT);digitalWrite(CLK,LOW);pinMode(DIN,OUTPUT);digitalWrite(DIN,LOW);pinMode(DOUT,INPUT);
 lcdBus.begin(14,12,13,15);
 havePrefs=prefs.begin("genesis01",false);
 uint8_t stored=havePrefs?prefs.getUChar("lcdMode",255):255;
 displayMode=cyd::selected(stored);
 bool existing=havePrefs&&(prefs.isKey("touch")||prefs.isKey("trial"));
 if(cyd::firstRun(stored,existing))chooseDisplay(true);
 else{
  beginDisplay(displayMode);
  if(havePrefs&&stored>=cyd::Count)prefs.putUChar("lcdMode",uint8_t(displayMode));
 }
#endif
 label(88,89,"G E N E S I S",mint);label(98,122,"Opening world...",grey,1);
 checkTrial(false);
 loadWorld();
 checkTrial(true);
 if(storageStop){
  lcd->fillScreen(bg);label(9,36,"Storage paused",0xff92);
  label(9,84,storageStop,white,1);
  label(9,110,"Power off. Check the card and restart.",grey,1);
  label(9,132,"Keep your saves. Do not factory reset.",grey,1);
  while(true)delay(500);
 }
 if(promoted){
  lcd->fillScreen(bg);label(10,60,"Town moved to SD",mint);
  label(10,102,"Same world. Normal era limits restored.",white,1);
  label(10,124,"Keep this card in the board.",grey,1);delay(3000);
 }
 if(!renewal::resume()){
  lcd->fillScreen(bg);label(10,65,"Reset paused",0xfba6);
  label(10,104,"Check original storage and power cycle.",white,1);
  while(true)delay(500);
 }
 desk::init();
 scenery::begin();
 startNetwork();
 if(saveOK&&havePrefs&&prefs.isKey("fresh9")&&prefs.getUInt("fresh9",0)==w.seed){
  newWorld=true;prefs.remove("fresh9");
 }
 if(newWorld&&saveOK&&!cfg.ssid[0])screen=panel::Welcome;
#ifdef GEN_WIDE
 calibrated=true;
#else
 calibrated=havePrefs&&prefs.getBytes("touch",corners,sizeof corners)==sizeof corners&&labs(determinant())>=1000000;
 if(!bootReleased())calibrated=false;
 if(!calibrated){lcd->fillScreen(bg);label(10,8,"Touch setup",mint);target();label(14,213,"BOOT skips touch setup",grey,1);}
#endif
 lastTick=lastSave=millis();
}
void loop(){
 if(inPortal){portalLoop();return;}
 static bool skip=false,pressedBoot=false;
 static uint32_t touched=0;
 static bool touchHeld=false;
 // Recovery also works during initial touch calibration and setup dialogs.
 static uint32_t heldSince=0;
 #ifdef GEN_WIDE
 wide::poll();
 if(wide::finger.blocked){downAt=heldSince=0;pressedBoot=false;}
#endif
 if(bootReleased())heldSince=0;
 else if(!heldSince)heldSince=millis();
 else if(screen!=care::NewTown&&screen!=care::Factory&&millis()-heldSince>=7000){
  downAt=heldSince=0;pressedBoot=false;
  chooseDisplay();
  if(!calibrated){skip=false;stage=0;label(10,8,"Touch setup",mint);target();}
  touched=millis();return;
 }
 if(calibrated&&(screen==care::NewTown||screen==care::Factory)){
  // Entering a confirmation screen cannot reuse a press already in progress.
  static bool ready=false;
  static uint32_t pressed=0,opened=0;
  if(!opened){opened=millis();pressed=0;ready=false;downAt=heldSince=0;}
  if(dirty)render();
#ifdef GEN_WIDE
  if(wide::finger.blocked){ready=false;pressed=0;return;}
#endif
  if(!bootReleased()){
   if(ready&&!pressed)pressed=millis();
   if(pressed)refresh::rect(10,146,int(300u*(millis()-pressed>3000?3000:millis()-pressed)/3000),5,mint);
  }else if(pressed){
   uint32_t elapsed=millis()-pressed;pressed=opened=0;ready=false;heldSince=0;
   if(elapsed>=3000&&elapsed<7000)renewal::execute(screen==care::Factory);
   else {screen=care::Menu;dirty=true;}
  }else{
   Point p;
   if(!touch(p))ready=true;
   else if(ready&&mapPoint(p).y>=165){screen=care::Menu;dirty=true;opened=0;touchHeld=true;touched=millis();}
  }
  if(opened&&millis()-opened>30000){screen=care::Menu;dirty=true;opened=0;heldSince=0;}
  lastTick=millis();delay(15);return;
 }
 if(panel::active()&&calibrated){
  static bool locked=true;
  static uint32_t released=0;

  static uint32_t interaction=0;
  if(!interaction)interaction=millis();
  if(millis()-interaction>=300000UL){
   if(screen==panel::Networks)panel::endScan();
   panel::leave();screen=0;lastTick=millis();interaction=0;
   locked=true;released=0;pressedBoot=false;return;
  }
  panel::pollJoin();
  if(dirty){refresh::reset();panel::draw();}
  Point raw;
  if(!bootReleased())pressedBoot=true;
  else if(pressedBoot){pressedBoot=false;panel::back();locked=true;released=0;}
  else if(touch(raw)){
   released=0;
   if(!locked){interaction=millis();locked=true;panel::tapHere(mapPoint(raw));}
  }else{
   if(!released)released=millis();
   if(millis()-released>=65)locked=false;
  }
  if(!panel::active()){interaction=0;locked=true;released=0;dirty=true;touched=lastTick=millis();}
  delay(8);return;
 }
 serviceNetwork();archiveLog();
 if(!care::activePage()&&!wifiOff&&updateKey[0]&&cfg.ssid[0]&&WiFi.status()==WL_CONNECTED&&time(nullptr)>1700000000&&int32_t(millis()-checkAt)>=0)checkRelease();
 delay(8);uint32_t now=millis();

 if(!bootReleased()){if(!downAt)downAt=now;return;}
 if(downAt){
  uint32_t duration=now-downAt;downAt=0;
  if(duration>=35){
   desk::wake();
   if(!calibrated&&!skip){refresh::reset();skip=true;screen=0;}
#ifdef GEN_WIDE

#else
   else if(duration>=4000){calibrated=false;skip=false;stage=0;lcd->fillScreen(bg);target();return;}
#endif
   else if(duration>=1300){rate=0;checkpoint();screen=3;}
   else {inspectMode=false;screen=(screen+1)%4;}
   dirty=true;lastTick=now;
  }
 }
 Point raw;
 if(touch(raw)){
  bool fresh=!touchHeld&&(!touched||now-touched>(calibrated?60u:220u));
  touchHeld=true;touched=now;
  if(fresh&&!skip){
   if(!calibrated){
#ifdef GEN_WIDE
    calibrated=true;
#else
    corners[stage++]=raw;
    if(stage==3){
     if(labs(determinant())>=1000000){
      calibrated=true;if(havePrefs)prefs.putBytes("touch",corners,sizeof corners);
      dirty=true;lastTick=now;
     }else stage=0;
    }
    if(!calibrated)target();
#endif
   }else {
    desk::wake();Point hit=mapPoint(raw);
    if(screen!=0||hit.y>=220||!desk::dismiss())tap(hit);
   }
  }
 }else if(now-touched>=45)touchHeld=false;
 if(!calibrated&&!skip)return;
 if(panel::active())return;
 if(inPortal)return;
 if(care::activePage()&&millis()-touched>120000){screen=0;dirty=true;}
 if(care::activePage()){if(dirty||millis()-last>950)render();lastTick=millis();return;}
 now=millis();if(rate&&now-lastTick>=1000u/rate){lastTick=now;w.step();if(w.tick%300==0)beyond::review(w,journey);}
 if(rate&&canWrite&&millis()-lastSave>=(mounted?300000UL:900000UL))checkpoint();
 if(dirty||millis()-lastFrame>=100){lastFrame=now;render();}
}
