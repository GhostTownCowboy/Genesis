#pragma once
// The only reset commit point is a verified higher-serial save of the new seed.
// On power loss the marker can finish the same transaction, never start a third town.
namespace renewal {
struct Ticket {uint32_t oldId,newId;uint8_t sd,full,offline,spare;};
bool eraseKey(const char *key){return !prefs.isKey(key)||prefs.remove(key);}
bool rotate(const Ticket& t){
 if(t.full){
  for(auto k:{"sdHome","clock10","net","wifiOff","keeper","lastHost","touch","lcdMode","scenery","roam","oldSlot","tries","trialSeed"})
   if(!eraseKey(k))return false;
  return prefs.putUInt("fresh9",t.newId)==4;
 }
 RadioSettings next={};
 if(prefs.isKey("net")){
  if(prefs.getBytesLength("net")!=sizeof next||prefs.getBytes("net",&next,sizeof next)!=sizeof next)return false;
  if(next.world==t.oldId){
   next.world=t.newId;memset(next.token,0,sizeof next.token);
   if(next.host[0])for(int i=0;i<8;i++)snprintf(next.token+8*i,9,"%08x",esp_random());
   if(prefs.putBytes("net",&next,sizeof next)!=sizeof next)return false;
  }
 }
 return !t.offline||prefs.putUInt("wifiOff",t.newId)==4;
}
bool clearPrevious(const Ticket& t){
 char path[32];
 if(mounted){
  for(int v=1;v<=7;v++)for(char side: {'A','B'}){
   snprintf(path,sizeof path,"/GEN%02d%c.SAV",v,side);
   if(disk.exists(path)&&!disk.remove(path))return false;
  }
  for(char prefix:{'G','F'}){
   snprintf(path,sizeof path,"/%c%x.CSV",prefix,unsigned(t.oldId));
   if(disk.exists(path)&&!disk.remove(path))return false;
  }
 }
 if(!mounted||t.full){
  for(int v=2;v<=(mounted?7:6);v++)for(char side:{'A','B'}){
   snprintf(path,sizeof path,"v%d%c",v,side);
   if(!eraseKey(path))return false;
  }
 }
 return true;
}
bool finish(const Ticket& t){
 if(t.sd!=mounted||w.seed!=t.newId||!saveOK||active<0)return false;
 checkpoint();
 if(!saveOK||!clearPrevious(t)||!rotate(t))return false;
 return eraseKey("renew");
}
bool resume(){
 if(!havePrefs||!prefs.isKey("renew"))return true;
 Ticket t={};
 if(prefs.getBytes("renew",&t,sizeof t)!=sizeof t||t.sd!=mounted||active<0||!saveOK)return false;
 if(w.seed==t.oldId)return eraseKey("renew");
 if(!finish(t))return false;
 ESP.restart();return false;
}
bool archiveOnline(const Ticket& t){
 if(cfg.world!=t.oldId||!cfg.host[0]||strlen(cfg.token)!=64||wifiOff||!stationReady()||
    time(nullptr)<1700000000||ESP.getFreeHeap()<62000||ESP.getMaxAllocHeap()<22000)return false;
 WiFiClientSecure tls;tls.setCACert(roots);tls.setHandshakeTimeout(8);
 HTTPClient http;http.setConnectTimeout(6000);http.setTimeout(6000);
 if(!http.begin(tls,String("https://")+cfg.host+"/api/archive"))return false;
 http.addHeader("Content-Type","application/json");
 http.addHeader("Authorization",String("Bearer ")+cfg.token);
 char body[32];snprintf(body,sizeof body,"{\"id\":\"%08X\"}",unsigned(t.oldId));
 int code=http.POST(String(body));http.end();return code==200;
}
void execute(bool full){
 if(!havePrefs||!canWrite||!saveOK||active<0||prefs.isKey("trial")||prefs.isKey("renew")||
    !readSlot(active)||scratch.world.seed!=w.seed||scratch.serial!=live.serial){
  lcd->fillScreen(bg);label(10,90,"Reset blocked",white);
  label(10,126,"Check the original save and reboot.",grey,1);delay(2100);screen=3;dirty=true;return;
 }
 Ticket t={w.seed,0,uint8_t(mounted),uint8_t(full),uint8_t(wifiOff),0};
 do{t.newId=esp_random();}while(!t.newId||t.newId==t.oldId||!strcmp(places::Name(t.newId,true).text,places::Name(t.oldId,w.named()).text));
 lcd->fillScreen(bg);label(10,70,"Saving new world...",mint);
 if(prefs.putBytes("renew",&t,sizeof t)!=sizeof t){
  label(10,115,"Reset cancelled. Storage full.",white,1);delay(2000);screen=3;dirty=true;return;
 }
 w.start(t.newId);w.nameMark=places::edition;w.tech.compact=!mounted;journey={};beyond::geography(w,journey);
 checkpoint();
 if(saveOK){
  bool archivedOK=archiveOnline(t);
  label(10,110,archivedOK?"Past world archived online.":"Online archive not confirmed.",white,1);
  bool complete=finish(t);
  label(10,138,complete?"Complete. Restarting.":"Retrying cleanup on reboot.",grey,1);
 }else label(10,112,"Write failed. Checking saves on reboot.",white,1);
 delay(2400);ESP.restart();
}
}
