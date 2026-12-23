#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <NimBLEDevice.h>
#include "roots.h"

struct RadioSettings {
 char ssid[33],pass[64],host[97],token[65];
 uint32_t world;uint8_t ble;
} cfg={};
String keeper;
String reportStatus="Disabled";
QueueHandle_t inbox=nullptr;
uint32_t nextScan=0,nextPost=0;
bool advertising=false;
const char* serviceID="7c192512-36dc-4e5e-bce5-55dbd533b671";
struct Beacon {uint32_t seed;uint16_t year;uint8_t pop,ideas;};
static_assert(sizeof(Beacon)==8,"beacon size");
class Listener:public NimBLEAdvertisedDeviceCallbacks{
 void onResult(NimBLEAdvertisedDevice* d) override{
  auto data=d->getServiceData(NimBLEUUID(serviceID));
  if(data.size()!=sizeof(Beacon))return;
  Beacon b;memcpy(&b,data.data(),sizeof b);
  if(b.seed&&b.pop&&b.pop<=50&&b.ideas<=3)xQueueSend(inbox,&b,0);
 }
};
static Listener listener;
void advertise(){
 auto a=NimBLEDevice::getAdvertising();
 a->stop();a->setScanResponse(false);a->setAdvertisementType(BLE_HCI_ADV_TYPE_ADV_NONCONN_IND);
 Beacon b={w.seed,uint16_t(1+w.day()/360),uint8_t(w.count()),w.ideas};
 NimBLEAdvertisementData data;
 data.setFlags(6);
 data.setServiceData(NimBLEUUID(serviceID),std::string((char*)&b,sizeof b));
 a->setAdvertisementData(data);advertising=b.pop&&a->start();
}
void startNetwork(){
 if(!havePrefs||!canWrite||!saveOK||prefs.getBytesLength("net")!=sizeof cfg)return;
 if(prefs.getBytes("net",&cfg,sizeof cfg)!=sizeof cfg||cfg.world!=w.seed){cfg=RadioSettings{};return;}
 keeper=prefs.getString("keeper","");
 if(cfg.ssid[0]){
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid,cfg.pass);configTime(0,0,"pool.ntp.org","time.cloudflare.com");
  if(cfg.host[0])reportStatus="Waiting";
 }
 if(cfg.ble){
  inbox=xQueueCreate(8,sizeof(Beacon));if(!inbox)return;
  NimBLEDevice::init("Genesis");
  auto scan=NimBLEDevice::getScan();
  scan->setActiveScan(false);scan->setMaxResults(0);
  scan->setAdvertisedDeviceCallbacks(&listener,true);
  advertise();nextScan=millis()+3000;
 }
}
#include "fields.h"
void menuButton(int x,int y,int width,String title){
 st.fillRoundRect(x,y,width,36,6,blue);
 label(x+(width-int(title.length())*12)/2,y+10,title,mint);
}
#include "portal.h"
#include "ota.h"
void networkPanel(){
 label(10,31,"Network",mint);
 label(10,57,!cfg.ssid[0]?"Wi-Fi off":WiFi.status()==WL_CONNECTED?"Wi-Fi online":"Wi-Fi waiting");
 label(10,81,"Upload "+reportStatus+"   Met "+String(w.met),grey,1);
 label(10,96,String("BLE ")+(advertising?"broadcast":cfg.ble?"waiting":"off")+"   Skills: "+(w.ideas&1?"Harvest ":"")+(w.ideas&2?"Timber":""),white,1);
 if(w.met)label(10,111,"Last contact #"+String(w.peers[w.met-1],HEX),grey,1);
 menuButton(8,126,304,"Wi-Fi phone setup");
 menuButton(8,171,147,cfg.ble?"BLE off?":"BLE on?");
 menuButton(164,171,148,"Forget WiFi");
}
void confirmPanel(){
 label(10,40,screen==6?(cfg.ble?"Disable BLE?":"Enable BLE?"):"Forget Wi-Fi?",mint);
 label(10,79,screen==7?"Clears Wi-Fi and Observatory credentials.":cfg.ble?"Nearby encounters will stop.":"Shares world ID, age, population and skills.",white,1);
 label(10,105,"Your world will save and restart.",grey,1);
 menuButton(8,162,147,"Cancel");menuButton(164,162,148,"Confirm");
}
void changeRadio(){
 checkpoint();
 if(!havePrefs||!saveOK||!canWrite){reportStatus="Save failed";screen=5;return;}
 RadioSettings c=cfg;c.world=w.seed;
 if(screen==6)c.ble=!cfg.ble;
 else{c=RadioSettings{};c.world=w.seed;c.ble=cfg.ble;}
 if(prefs.putBytes("net",&c,sizeof c)==sizeof c){if(screen==7){prefs.remove("keeper");prefs.remove("lastHost");}ESP.restart();return;}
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
 return saveOK&&prefs.putBytes("net",&c,sizeof c)==sizeof c;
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
 if(inbox){
  Beacon peer;
  while(xQueueReceive(inbox,&peer,0))if(w.count())w.meet(peer.seed,peer.ideas);
  if(int32_t(now-nextScan)>=0){
   advertise();
   NimBLEDevice::getScan()->start(4,(void(*)(NimBLEScanResults))nullptr,false);
   nextScan=now+20000+esp_random()%5000;
  }
 }
 if(!cfg.host[0]||!saveOK||WiFi.status()!=WL_CONNECTED||int32_t(now-nextPost)<0)return;
 if(time(nullptr)<1700000000){reportStatus="Need clock";return;}
 nextPost=now+60000;
 if(ESP.getFreeHeap()<62000||ESP.getMaxAllocHeap()<22000){reportStatus="Low heap";return;}
 char payload[600];
 snprintf(payload,sizeof payload,"{\"id\":\"%08X\",\"tick\":%u,\"population\":%d,\"food\":%u,\"wood\":%u,\"huts\":%u,\"births\":%u,\"met\":%u,\"peak\":%u,\"ideas\":%u}",w.seed,w.tick,w.count(),w.food,w.wood,w.huts,w.births(),w.met,w.peak,w.ideas);
 String report(payload);report.remove(report.length()-1);
 report+=",\"keeper\":\""+keeper+"\",\"peers\":[";
 for(int i=0;i<w.met;i++){
  char id[12];snprintf(id,sizeof id,"\"%08X\"",w.peers[i]);
  if(i)report+=",";report+=id;
 }
 report+="]}";
 WiFiClientSecure tls;tls.setCACert(roots);tls.setHandshakeTimeout(6);
 HTTPClient http;http.setTimeout(5000);http.setConnectTimeout(4500);
 if(!http.begin(tls,String("https://")+cfg.host+"/api/report")){reportStatus="URL error";return;}
 http.addHeader("Content-Type","application/json");
 http.addHeader("Authorization",String("Bearer ")+cfg.token);
 int result=http.POST(report);http.end();
 reportStatus=String(result);
 if(result==200){reportStatus="OK";nextPost=millis()+900000;}
}
