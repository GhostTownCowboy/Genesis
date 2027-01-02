#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <NimBLEDevice.h>
#include "roots.h"
#include "scenery.h"

struct RadioSettings {
 char ssid[33],pass[64],host[97],token[65];
 uint32_t world;uint8_t ble;
} cfg={};
bool wifiOff=false;
String keeper;
String reportStatus="Disabled";
QueueHandle_t inbox=nullptr;
uint32_t nextScan=0,nextPost=0;
bool advertising=false,scanFailed=false;
uint32_t scansStarted=0,receivedFrames=0;
String radioSummary(){
 if(!cfg.ble)return "BLE off";
 if(!inbox)return "BLE queue failed";
 bool tx=advertising&&NimBLEDevice::getAdvertising()->isAdvertising();
 String line=tx?"TX on":"TX FAIL";
 if(scanFailed)line+="  Scan FAIL";
 else{line+="  Scans ";line+=String(scansStarted);}
 line+="  RX ";line+=String(receivedFrames);
 return line;
}
const char* serviceID="7c192512-36dc-4e5e-bce5-55dbd533b671";
struct Beacon {uint32_t seed;uint16_t year;uint8_t pop,ideas;};
static_assert(sizeof(Beacon)==8,"beacon size");
class Listener:public NimBLEAdvertisedDeviceCallbacks{
 void onResult(NimBLEAdvertisedDevice* d) override{
  auto data=d->getServiceData(NimBLEUUID(serviceID));
  if(data.empty()){scenery::heard(d);return;}
  if(data.size()!=sizeof(Beacon))return;
  Beacon b;memcpy(&b,data.data(),sizeof b);
  if(b.seed&&b.pop&&b.pop<=200&&((b.ideas==0xc0&&b.year>=13&&b.year<100)||b.ideas<=3||(b.ideas>=0x20&&b.ideas<=0x23)||((b.ideas&0xe0)==0x80&&b.year<=8191)))xQueueSend(inbox,&b,0);
 }
};
static Listener listener;
void advertise(){
 auto a=NimBLEDevice::getAdvertising();
 a->stop();a->setScanResponse(false);
 // NimBLE 1.4.3 takes a GAP connectivity mode here. HCI packet type 3 is invalid.
 a->setAdvertisementType(BLE_GAP_CONN_MODE_NON);
 a->setMinInterval(320);a->setMaxInterval(480); // 200 to 300 ms
 Beacon b={w.seed,uint16_t(1+w.day()/360),uint8_t(w.count()),w.ideas};
 // Alternate legacy and lore packets. Both fit the 31-byte advertisement.
 static unsigned phase=0,cursor=0;
 phase=(phase+1)%3;
 bool lore=phase==1;
 if(phase==2){
  // Alternate advanced subjects with a native specialty when available.
  static bool rare=false;rare=!rare;
  if(rare){
   unsigned column=esp_random()%10;
   for(int j=0;j<10;j++){
    unsigned k=order7[((column+j)%10)*10+9];
    if(w.known(k)){b.ideas=0xc0;b.year=k;break;}
   }
  }
  for(unsigned j=0;b.ideas!=0xc0&&j<87;j++){
   unsigned k=13+cursor;cursor=(cursor+1)%87;
   if(w.known(k)){b.ideas=0xc0;b.year=k;break;}
  }
 }
 if(lore){b.year=uint16_t(w.age.discoveries);b.ideas=0x80|(w.taleCode()<<2)|w.ideas;}
 // The standard lore and study frames stay compatible with older boards.
 if(w.named()&&b.ideas<=3)b.ideas|=0x20;
 NimBLEAdvertisementData data;
 data.setFlags(6);
 data.setServiceData(NimBLEUUID(serviceID),std::string((char*)&b,sizeof b));
 a->setAdvertisementData(data);advertising=b.pop&&a->start();
}
void startNetwork(){
 if(!havePrefs||!canWrite||!saveOK||prefs.getBytesLength("net")!=sizeof cfg)return;
 if(prefs.getBytes("net",&cfg,sizeof cfg)!=sizeof cfg||cfg.world!=w.seed){cfg=RadioSettings{};return;}
 keeper=prefs.getString("keeper","");
 wifiOff=prefs.getUInt("wifiOff",0)==w.seed&&w.seed!=0;
 if(cfg.ssid[0]&&!wifiOff){
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid,cfg.pass);configTime(0,0,"pool.ntp.org","time.cloudflare.com");desk::zone();
  if(cfg.host[0])reportStatus="Waiting";
 }
 if(cfg.ble){
  inbox=xQueueCreate(8,sizeof(Beacon));if(!inbox)return;
  NimBLEDevice::init("Genesis");
  auto scan=NimBLEDevice::getScan();
  scan->setInterval(100);scan->setWindow(60);
  scan->setActiveScan(false);scan->setMaxResults(0);
  scan->setAdvertisedDeviceCallbacks(&listener,true);
  advertise();nextScan=millis()+3000;
 }
}
#include "fields.h"
void menuButton(int x,int y,int width,String title){
 refresh::box(x,y,width,36,6,blue);
 int size=int(title.length())*12<=width-8?2:1;
 label(x+(width-int(title.length())*6*size)/2,y+(36-8*size)/2,title,mint,size);
}
#include "portal.h"
#include "ota.h"
#include "device_setup.h"
#include "recovery.h"
StationRecovery station;
bool stationReady(){
 return WiFi.status()==WL_CONNECTED&&uint32_t(WiFi.localIP())!=0;
}
void maintainStation(uint32_t now){
 if(inPortal||panel::active())return;
 bool enabled=!wifiOff&&cfg.ssid[0];
 switch(station.poll(now,enabled,enabled&&stationReady())){
 case StationRecovery::PowerDown:
  WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);WiFi.mode(WIFI_OFF);
  break;
 case StationRecovery::Rejoin:
 case StationRecovery::PowerUp:
  WiFi.persistent(false);WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);
  WiFi.setAutoReconnect(true);WiFi.begin(cfg.ssid,cfg.pass);
  break;
 case StationRecovery::Restored:
  configTime(0,0,"pool.ntp.org","time.cloudflare.com");desk::zone();
  if(cfg.host[0]){reportStatus="Waiting";nextPost=now+3000;}
  break;
 default:break;
 }
 if(enabled&&!station.online&&cfg.host[0]&&reportStatus!="Offline")reportStatus="Offline";
}
void networkPanel(){
 bool online=stationReady();
 label(8,29,online?"Wi-Fi online":wifiOff||!cfg.ssid[0]?"Wi-Fi off":"Wi-Fi waiting",mint);
 if(!online&&station.down){int32_t left=station.due-millis();label(218,33,"Retry "+String(left>0?(left+999)/1000:0)+" s",grey,1);}
 if(online)label(223,33,String(WiFi.RSSI())+" dBm",white,1);
 label(8,53,cfg.ssid[0]?String(cfg.ssid):String("Choose Wi-Fi to get started"),white,1);
 label(8,68,"Upload "+reportStatus+"  /  Met "+String(w.met)+(w.met?"  Last #"+String(w.peers[w.met-1],HEX):String("")),grey,1);
 menuButton(6,86,150,"Choose WiFi");menuButton(163,86,151,wifiOff||!cfg.ssid[0]?"Turn on":"Turn off");
 menuButton(6,129,308,"Observatory");
 menuButton(6,172,150,cfg.ble?"BLE off?":"BLE on?");menuButton(163,172,151,"Advanced");
}
void confirmPanel(){
 label(10,40,screen==6?(cfg.ble?"Disable BLE?":"Enable BLE?"):"Forget Wi-Fi?",mint);
 label(10,79,screen==7?"Clears Wi-Fi and Observatory credentials.":cfg.ble?"Nearby encounters will stop.":"Shares ID, age, people count, lore and skills.",white,1);
 label(10,105,"Your world will save and restart.",grey,1);
 menuButton(8,162,147,"Cancel");menuButton(164,162,148,"Confirm");
}
void changeRadio(){
 checkpoint();
 if(!havePrefs||!saveOK||!canWrite){reportStatus="Save failed";screen=5;return;}
 RadioSettings c=cfg;c.world=w.seed;
 if(screen==6)c.ble=!cfg.ble;
 else{c=RadioSettings{};c.world=w.seed;c.ble=cfg.ble;}
 if(prefs.putBytes("net",&c,sizeof c)==sizeof c){if(screen==7){prefs.remove("keeper");prefs.remove("lastHost");prefs.remove("wifiOff");}ESP.restart();return;}
 screen=5;reportStatus="Write failed";
}
bool decodePart(const String &arg,char *to,size_t cap){
 if(arg.length()%2||arg.length()/2>=cap)return false;
 for(unsigned i=0;i<arg.length();i+=2){
  if(!isxdigit(arg[i])||!isxdigit(arg[i+1]))return false;
  to[i/2]=strtoul(arg.substring(i,i+2).c_str(),nullptr,16);
  if(!to[i/2])return false;
 }
 return true;
}
bool configure(String line){
 if(!havePrefs||!line.startsWith("G2|"))return false;
 RadioSettings c={};c.world=w.seed;int pos=3;
 char* fields[]={c.ssid,c.pass,c.host,c.token};
 size_t sizes[]={sizeof c.ssid,sizeof c.pass,sizeof c.host,sizeof c.token};
 for(int i=0;i<4;i++){
  int end=line.indexOf('|',pos);if(end<0||!decodePart(line.substring(pos,end),fields[i],sizes[i]))return false;
  pos=end+1;
 }
 c.ble=line.substring(pos)=="1";
 for(char *p=c.host;*p;p++)if(!isalnum(*p)&&*p!='.'&&*p!='-')return false;
 for(char *p=c.token;*p;p++)if(!isxdigit(*p))return false;
 if(c.host[0]&&(!c.ssid[0]||strlen(c.token)!=64))return false;
 if(c.pass[0]&&strlen(c.pass)<8)return false;
 checkpoint();
 if(!saveOK||prefs.putBytes("net",&c,sizeof c)!=sizeof c)return false;
 prefs.remove("wifiOff");return true;
}
void serviceNetwork(){
 static String line;
 while(Serial.available()){
  char c=Serial.read();
  if(c=='\n'){
   if(configure(line)){Serial.println("GENESIS SAVED");Serial.flush();delay(180);ESP.restart();}
   else Serial.println("GENESIS REJECTED");
   line="";
  }else if(c!='\r'&&line.length()<540)line+=c;
 }
 uint32_t now=millis();
 maintainStation(now);
 bool roam=!wifiOff&&!stationReady()&&(cfg.ssid[0]||scenery::standalone);
 bool gap=!station.cycling&&(!station.down||int32_t(station.due-now)>4000);
 bool radioGap=!inbox||(!NimBLEDevice::getScan()->isScanning()&&int32_t(nextScan-now)>2400);
 bool scanningBefore=scenery::scanning;
 scenery::poll(now,roam,gap&&radioGap);
 if(scanningBefore&&!scenery::scanning&&!cfg.ssid[0]&&(!scenery::standalone||!scenery::enabled))WiFi.mode(WIFI_OFF);
 if(inbox){
  Beacon peer;
  for(int n=0;n<8&&xQueueReceive(inbox,&peer,0);n++)if(w.count()){
   if(peer.seed==w.seed)continue;
   receivedFrames++;
   if(peer.ideas==0xc0)w.studyVisitor(peer.seed,peer.year);
   else if(peer.ideas&128)w.visit(peer.seed,peer.ideas&3,peer.year,(peer.ideas>>2)&7);
   else{
    w.meet(peer.seed,peer.ideas&3);
    if(peer.ideas&0x20)w.markPeer(peer.seed);
   }
  }
  if(int32_t(now-nextScan)>=0){
   advertise();
   scanFailed=!NimBLEDevice::getScan()->start(4,(void(*)(NimBLEScanResults))nullptr,false);
   if(!scanFailed)scansStarted++;
   // Retry failures promptly. Shorter discovery intervals until first contact.
   nextScan=now+((scanFailed||!advertising)?5500u:w.met?20000u:8500u)+esp_random()%2500u;
  }
 }
 if(!cfg.host[0]||!saveOK||!station.online||int32_t(now-nextPost)<0)return;
 if(time(nullptr)<1700000000){reportStatus="Need clock";nextPost=now+5000;return;}
 nextPost=now+60000;
 if(ESP.getFreeHeap()<62000||ESP.getMaxAllocHeap()<22000){reportStatus="Low heap";return;}
 char payload[224];
 snprintf(payload,sizeof payload,"{\"id\":\"%08X\",\"tick\":%u,\"population\":%d,\"food\":%u,\"wood\":%u,\"huts\":%u,\"births\":%u,\"met\":%u,\"peak\":%u,\"ideas\":%u}",w.seed,w.tick,w.count(),w.food,w.wood,w.huts,w.births(),w.met,w.peak,w.ideas);
 String report(payload);report.remove(report.length()-1);
 report+=",\"firmware\":\"" GEN_VERSION "\"";
 if(w.named())report+=",\"naming\":1";
 report+=",\"keeper\":\""+keeper+"\",\"peers\":[";
 for(int i=0;i<w.met;i++){
  char id[12];snprintf(id,sizeof id,"\"%08X\"",w.peers[i]);
  if(i)report+=",";report+=id;
 }
 report+="],\"age\":[";
 const auto &a=w.age;
 Note latest=a.entries?a.records[(a.entries-1)%24]:Note{};
 char data[140];
 snprintf(data,sizeof data,"%u,%u,%u,%u,%u,%u,%u,%u,%u]}",a.discoveries,a.storms,a.trips,a.wins,a.hero,a.heroWins,unsigned(latest.kind),latest.id,latest.day);
 report+=data;
 report.remove(report.length()-1);
 report+=",\"lore\":[";
 for(unsigned i=0;i<w.met;i++){
  if(i)report+=",";
  report+=String(unsigned(w.story[i]*16+(w.gift[i]<=13?w.gift[i]:0)));
 }
 report+="],\"voyages\":"+String(w.voyages)+",\"kin\":[";
 const auto c=w.census();
 const auto &r=w.registry;
 const uint32_t values[]={r.deepest,c.biggest,c.biggest?uint32_t(c.members[c.biggest]):0u,c.longest,c.depth[c.longest],c.eldest,
   unsigned(c.eldestDays/360),r.total?r.yearsSum/r.total:0u,r.record.id,unsigned(r.record.days/360),
   r.legend.id,r.legend.date/360,r.customs,r.total};
 for(unsigned i=0;i<14;i++){if(i)report+=",";report+=String(values[i]);}
 report+="],\"progress\":[";
 const auto &g=w.tech;
 uint32_t fields[]={g.era,w.capacity(),g.buildings,g.extra[0],g.extra[1],g.extra[2],
   g.since[0],g.since[1],g.since[2],g.since[3],g.points*100u/w.cost()};
 for(unsigned i=0;i<11;i++){if(i)report+=",";report+=String(fields[i]);}
 unsigned roles[14]={};
 for(int i=0;i<limit;i++)if(w.people[i].health)roles[g.craft[i]]++;
 for(auto n:roles){report+=",";report+=String(n);}
 report+="],\"lifespan\":";report+=String(w.projectedLife());
 report+=",\"gifts\":[";
 for(int i=0;i<w.met;i++){if(i)report+=",";report+=String(w.gift[i]);}
 const auto &soc=w.civic;
 const uint32_t town[]={soc.regime,soc.leader,soc.since,soc.policy,soc.happiness,soc.trust,soc.faith,soc.crime,soc.corruption,
   soc.elections,soc.thefts,soc.scandals,soc.protests,soc.festivals,soc.last,soc.subject,soc.lastDay};
 report+="],\"society\":[";
 for(unsigned i=0;i<17;i++){if(i)report+=",";report+=String(town[i]);}
 report+="],\"beyond\":[";
 unsigned extra[]={journey.assists,journey.setbacks,journey.lastDay,journey.lastEffect,journey.visits,journey.animals,journey.terrain,journey.recent[0],journey.days[0]};
 for(int i=0;i<9;i++){if(i)report+=",";report+=String(extra[i]);}
 report+="],\"museum\":[";
 bool comma=false;
 for(int i=0;i<6;i++){
  const auto &f=journey.finds[i];if(!f.found)continue;
  if(comma)report+=",";comma=true;
  report+="[";report+=String(i);report+=",";report+=String(f.found);report+=",";
  report+=String(f.finder);report+=",";report+=String(f.solved);report+=",";report+=String(f.solver);report+="]";
 }
 report+="]}";
 WiFiClientSecure tls;tls.setCACert(roots);tls.setHandshakeTimeout(12);
 HTTPClient http;http.setTimeout(8000);http.setConnectTimeout(8000);
 if(!http.begin(tls,String("https://")+cfg.host+"/api/report")){reportStatus="URL error";return;}
 http.addHeader("Content-Type","application/json");
 http.addHeader("Authorization",String("Bearer ")+cfg.token);
 int result=http.POST(report);
 reportStatus=result<0?obsFailure(tls,result):String(result);
 http.end();
 if(result==200){reportStatus="OK";nextPost=millis()+900000;}
}
