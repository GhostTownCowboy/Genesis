#pragma once
namespace scenery {
beyond::Signals signals;
QueueHandle_t sightings=nullptr;
bool enabled=true,scanning=false,standalone=false;
uint32_t wifiDue=0,animation=0;
uint8_t kind=0;
int oldX=-1,oldY=-1;
void begin(){
 signals.salt=esp_random();
 wifiDue=millis()+7000;
 enabled=!havePrefs||prefs.getBool("scenery",true);
 standalone=havePrefs&&prefs.getBool("roam",false);
 sightings=xQueueCreate(12,sizeof(uint32_t));
}
// Callback only queues salted, boot-local tags. The simulator runs on the main loop.
void heard(NimBLEAdvertisedDevice* d){
 if(!sightings)return;
 auto address=d->getAddress();
 uint32_t key=signals.tag(address.getNative(),1);
 xQueueSend(sightings,&key,0);
}
void observe(uint32_t tag,bool wifi,uint32_t now){
 if(!enabled||!saveOK||!w.count())return;
 unsigned e=signals.notice(tag,wifi,now);if(!e)return;
 kind=e;animation=now;
 journey.visits++;if(e==13||e==14||e==15||e==18)journey.animals++;
 journey.remember(e,w.day());
 if(e==19)beyond::discover(w,journey,0);
}
void poll(uint32_t now,bool allowed,bool window){
 uint32_t tag;
 if(sightings)for(int i=0;i<12&&xQueueReceive(sightings,&tag,0);i++)
  if(enabled)observe(tag,false,now);
 if(scanning){
  int n=WiFi.scanComplete();
  if(n==WIFI_SCAN_RUNNING)return;
  if(enabled&&allowed)for(int i=0;i<n&&i<48;i++){
   auto p=WiFi.BSSID(i);if(p)observe(signals.tag(p,2),true,now);
  }
  WiFi.scanDelete();scanning=false;
  return;
 }
 if(!enabled||!allowed||!window||int32_t(now-wifiDue)<0)return;
 wifiDue=now+30000;
 if(ESP.getFreeHeap()<65000||ESP.getMaxAllocHeap()<22000)return;
 if(WiFi.getMode()==WIFI_OFF){WiFi.persistent(false);WiFi.mode(WIFI_STA);}
 if(WiFi.scanComplete()==WIFI_SCAN_RUNNING)return;
 scanning=WiFi.scanNetworks(true,false,true,110)==WIFI_SCAN_RUNNING;
}
void erase(){
 if(oldX<0)return;
 for(int y=oldY/8;y<=(oldY+15)/8&&y<sim::H;y++)
  for(int x=oldX/8;x<=(oldX+23)/8&&x<sim::W;x++)cacheTile[y*sim::W+x]=0;
 oldX=-1;
}
void draw(){
 if(!kind)return;
 uint32_t t=millis()-animation;
 if(t>=9000||!enabled){kind=0;return;}
 const int x=t*296/9000;
 int y=kind==14||kind==15||kind==17?24:115;
 if(desk::shown&&y+16>=desk::top&&y<desk::top+64)y=desk::top<50?144:20;
 y+=int((t/350)%2);
 oldX=x;oldY=y;
 const int b=y+24;
 const bool flap=(t/240)%2;
 if(kind==14){
  for(int i=0;i<3;i++){
   int u=x+i*8,v=b+(i==1?1:7);
   lcd->fillRect(u,v+flap*3,3,2,white);lcd->fillRect(u+4,v+flap*3,3,2,white);lcd->fillRect(u+3,v+2,1,2,white);
  }
 }else if(kind==15){
  lcd->fillRect(x+4,b+4,flap?5:2,7,0xfe07);lcd->fillRect(x+10,b+4,flap?5:2,7,0xfba6);lcd->fillRect(x+9,b+5,1,8,bg);
 }else if(kind==13||kind==18){
  uint16_t fur=kind==13?0x8243:0xfac3;
  lcd->fillRect(x+1,b+4,15,8,fur);lcd->fillRect(x+13,b+2,8,8,fur);
  lcd->fillRect(x+13,b,3,3,fur);lcd->fillRect(x+18,b,3,3,fur);
  lcd->fillRect(x+18,b+4,2,2,bg);lcd->fillRect(x+18,b+7,5,3,0xfdf2);
  for(int i=0;i<4;i++)lcd->fillRect(x+i*4+1,b+11,3,2+2*((i+flap)%2),fur);
 }else if(kind==17){
  for(int i=0;i<3;i++){lcd->fillRect(x+8*i,b+8,6,3,0xeaa3);lcd->fillRect(x+8*i+2,b+4,2,5-flap,0xff48);}
 }else{
  lcd->fillRect(x+3,b+5,15,7,0xb323);lcd->fillRect(x+5,b+2,11,5,0xff72);
  lcd->fillRect(x+19,b+4,4,8,mint);lcd->fillRect(x+19,b,4,4,0xfdd1);
  for(int i=0;i<2;i++)lcd->fillCircle(x+6+9*i,b+12,3,bg);
 }
}
}
