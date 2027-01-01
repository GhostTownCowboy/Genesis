#pragma once
#include "keypad.h"
#include "obs_tls.h"
// Full-screen dialogs use a separate input path so keyboard taps cannot hit map controls.
namespace panel {
enum View { Welcome=9, Networks, Credentials, Keys, Joining, Connected, Observatory, Advanced, Power };
enum Field { Name, Password, Keeper, Host };
Field field=Name;
String ssid,password,nick,host,edit,message;
bool visible=false,upper=false,marks=false,sharing=false,secure=false,trial=false;
int page=0,count=0;
uint32_t started=0;
bool active(){return screen>=Welcome&&screen<=Power;}
void go(View v,String info=""){screen=v;message=info;dirty=true;}
void tileButton(int x,int y,int width,int height,String title,bool highlight=false,int size=2){
 refresh::box(x+1,y+1,width-3,height-3,5,highlight?mint:blue);
 label(x+(width-6*size*int(title.length()))/2,y+(height-8*size)/2,title,highlight?bg:white,size);
}
void title(String name){
 label(9,10,name,mint);
 if(message.length())label(9,35,message.substring(0,50),0xff92,1);
}
void pairButtons(String a,String b){
 tileButton(4,196,154,42,a);tileButton(161,196,155,42,b,true);
}
String shorten(String s,unsigned n){return s.length()>n?s.substring(0,n-2)+"..":s;}
void clearDraft(){
 password="";edit="";visible=false;ssid="";message="";secure=false;
}
void restore(){
 if(!trial)return;
 trial=false;
 WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);
 if(!wifiOff&&cfg.ssid[0]){
  WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(cfg.ssid,cfg.pass);
 }else WiFi.mode(WIFI_OFF);
}
void leave(){
 restore();clearDraft();screen=5;dirty=true;
}
bool saveFirst(){
 if(!havePrefs||!canWrite){message="Storage unavailable";return false;}
 checkpoint();
 if(!saveOK){message=*saveError?saveError:"World save failed";return false;}
 return true;
}
void scan(){
 restore();clearDraft();
 lcd->fillScreen(bg);label(10,65,"Scanning 2.4 GHz...",mint);
 WiFi.persistent(false);WiFi.mode(WIFI_STA);
 WiFi.scanDelete();count=WiFi.scanNetworks(false,false);page=0;
 go(Networks,count<0?"Scan failed. Retry or enter manually.":!count?"No networks found. Try Manual.":String(count)+" results   /   "+String(1+page/4)+" of "+String((count+3)/4));
}
void endScan(){
 WiFi.scanDelete();
 if(wifiOff||!cfg.ssid[0])WiFi.mode(WIFI_OFF);
}
void beginEdit(Field f){
 field=f;upper=false;visible=false;marks=false;
 edit=f==Name?ssid:f==Password?password:f==Keeper?nick:host;
 go(Keys);
}
void showObs(){
 nick=keeper;sharing=cfg.host[0];
 host=sharing?String(cfg.host):prefs.getString("lastHost","observatory.idchq.com");
 go(Observatory);
}
void probe(){
 if(!pad::hostname(host.c_str())){message="Enter a hostname only, e.g. example.org";return;}
 if(wifiOff||WiFi.status()!=WL_CONNECTED){message="Connect Wi-Fi first";return;}
 if(time(nullptr)<1700000000){message="Waiting for network clock";return;}
 if(ESP.getFreeHeap()<62000){message="Low RAM. Try disabling BLE.";return;}
 lcd->fillScreen(bg);label(12,88,"Testing HTTPS...",mint);
 IPAddress ip;
 if(WiFi.hostByName(host.c_str(),ip)!=1){message="DNS lookup failed";return;}
 WiFiClientSecure tls;tls.setCACert(roots);tls.setHandshakeTimeout(12);
 HTTPClient h;h.useHTTP10(true);h.setTimeout(8000);h.setConnectTimeout(8000);
 // A public read never transmits a device token or creates a public report.
 if(!h.begin(tls,String("https://")+host+"/stats.json")){message="Invalid URL";return;}
 int result=h.GET();
 if(result==200){
  char prefix[11]={};
  bool match=h.getStream().readBytes(prefix,10)==10&&!strncmp(prefix,"{\"worlds\":",10);
  message=match?"Stats reachable. No data sent.":"Unexpected server reply";
 }else if(result<0)message=obsFailure(tls,result);
 else message="Stats HTTP "+String(result);
 h.end();
}
void saveObs(){
 nick.trim();host.trim();host.toLowerCase();
 if(sharing&&!cfg.ssid[0]){message="Set up Wi-Fi first";return;}
 if(sharing&&!pad::hostname(host.c_str())){message="Use host only, e.g. observatory.idchq.com";return;}
 if(!saveFirst())return;
 RadioSettings temp=cfg;temp.world=w.seed;
 String old=cfg.host[0]?String(cfg.host):prefs.getString("lastHost","");
 if(sharing){
  if(!host.equalsIgnoreCase(old)||strlen(temp.token)!=64){
   if(wifiOff||WiFi.status()!=WL_CONNECTED){message="Connect Wi-Fi to create your device key";return;}
   for(unsigned i=0;i<8;i++)snprintf(temp.token+8*i,9,"%08x",esp_random());
  }
  host.toCharArray(temp.host,sizeof temp.host);
 }else{
  if(cfg.host[0]&&prefs.putString("lastHost",cfg.host)!=strlen(cfg.host)){message="Storage error";return;}
  memset(temp.host,0,sizeof temp.host);
 }
 if(nick.length()?prefs.putString("keeper",nick)!=nick.length():(prefs.isKey("keeper")&&!prefs.remove("keeper"))){message="Name save failed";return;}
 if(prefs.putBytes("net",&temp,sizeof temp)!=sizeof temp){
  if(keeper.length())prefs.putString("keeper",keeper);else prefs.remove("keeper");
  message="Settings save failed";return;
 }
 ESP.restart();
}
void join(){
 if(!ssid.length()||ssid.length()>32){message="Enter a network name";return;}
 if(password.length()<8&&(secure||password.length())){message="Password must be 8 to 63 characters";return;}
 trial=true;WiFi.persistent(false);WiFi.mode(WIFI_STA);
 WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);delay(150);
 WiFi.begin(ssid.c_str(),password.c_str());started=millis();go(Joining);
}
bool online(){
 return WiFi.status()==WL_CONNECTED&&WiFi.SSID()==ssid&&uint32_t(WiFi.localIP())!=0;
}
void pollJoin(){
 if(screen!=Joining)return;
 if(online()){go(Connected);return;}
 if(millis()-started<20000)return;
 int status=WiFi.status();restore();
 go(Credentials,status==WL_NO_SSID_AVAIL?"Network missing. Check name and signal.":status==WL_CONNECT_FAILED?"Join failed. Check password.":"Timeout. Check password, signal or DHCP.");
}
void commitWiFi(){
 if(!online()){restore();go(Credentials,"Connection lost. Test again.");return;}
 if(!saveFirst())return;
 RadioSettings temp=cfg;temp.world=w.seed;
 memset(temp.ssid,0,sizeof temp.ssid);memset(temp.pass,0,sizeof temp.pass);
 ssid.toCharArray(temp.ssid,sizeof temp.ssid);password.toCharArray(temp.pass,sizeof temp.pass);
 if(prefs.putBytes("net",&temp,sizeof temp)!=sizeof temp){message="Network save failed";return;}
 if(prefs.isKey("wifiOff")&&!prefs.remove("wifiOff")){message="Saved. Enable Wi-Fi after restart";return;}
 clearDraft();ESP.restart();
}
void keyLine(){
 lcd->fillRect(0,0,320,59,bg);
 label(6,5,field==Name?"Wi-Fi name":field==Password?"Password":field==Keeper?"Keeper":"Hostname",mint);
 label(139,10,String(edit.length())+"/"+String(field==Name?32:field==Password?63:field==Keeper?24:96),grey,1);
 if(field!=Password)tileButton(185,0,64,29,"Clear",false,1);
 if(field==Password)tileButton(185,0,64,29,visible?"Hide":"Show",visible,1);
 tileButton(250,0,70,29,"Cancel",false,1);
 String display=edit;
 if(field==Password&&!visible)for(unsigned i=0;i<display.length();i++)display.setCharAt(i,'*');
 if(display.length()>24)display=display.substring(display.length()-24);
 label(6,34,display+"_",white);
}
void drawKeys(){
 keyLine();
 for(int r=0;r<4;r++)for(int c=0;c<10;c++)
  tileButton(c*32,60+r*35,32,35,String(pad::key(c,r,upper,marks)));
 tileButton(0,200,61,40,marks?"ABC":"#+=");
 tileButton(61,200,62,40,"Caps",upper);
 tileButton(123,200,75,40,"Space");
 tileButton(198,200,54,40,"Del");
 tileButton(252,200,68,40,"Done",true);
}
void keyTap(int x,int y){
 bool cancel=y<30&&x>=250;
 if(cancel||(y>=200&&x>=252)){
  if(!cancel){
   if(field==Name){if(ssid!=edit){password="";secure=false;}ssid=edit;}
   if(field==Password)password=edit;
   if(field==Keeper)nick=edit;
   if(field==Host)host=edit;
  }
  edit="";visible=false;
  go(field==Name||field==Password?Credentials:Observatory);return;
 }
 if(y<30&&x>=185){if(field==Password)visible=!visible;else edit="";}
 else if(y>=200&&x<123){
  if(x<61)marks=!marks;else{marks=false;upper=!upper;}
  dirty=true;return;
 }else if(y>=200&&x>=198){
  if(edit.length())edit.remove(edit.length()-1);
 }else{
  char c=y>=200?' ':pad::at(x,y,upper,marks);
  unsigned maxLen=field==Name?32:field==Password?63:field==Keeper?24:96;
  if(c&&edit.length()<maxLen&&(field!=Keeper||pad::keeperChar(c))&&(field!=Host||pad::hostChar(c)))edit+=c;
 }
 keyLine();
}
void draw(){
 lcd->fillScreen(bg);
 switch(screen){
 case Keys: drawKeys();break;
 case Welcome:
  title("Welcome to Genesis");
  label(10,57,mounted?"Connect for updates and online features.":"Flash: 50 residents max. Sync supported.",white,1);
  label(10,74,mounted?"Reporting is optional. Your world runs offline.":"Power off and add blank FAT32 SD to grow.",grey,1);
  tileButton(7,103,306,50,"Connect to Wi-Fi",true);
  tileButton(7,166,306,50,"Continue offline");break;
 case Networks:
  title("Choose Wi-Fi");
  tileButton(223,3,94,30,"Rescan",false,1);
  for(int i=0;i<4&&page+i<count;i++){
   int j=page+i,y=48+37*i;
   lcd->fillRoundRect(5,y,310,34,5,blue);
   label(11,y+9,shorten(WiFi.SSID(j),18));
   label(236,y+5,WiFi.encryptionType(j)==WIFI_AUTH_OPEN?"Open":"Secured",mint,1);
   label(236,y+18,String(WiFi.RSSI(j))+" dBm",grey,1);
  }
  tileButton(2,198,75,41,"Back");tileButton(77,198,84,41,"Manual");
  tileButton(161,198,76,41,"Prev");tileButton(237,198,82,41,"Next");break;
 case Credentials:
  title("Connect to Wi-Fi");
  label(10,52,"NETWORK NAME",grey,1);
  tileButton(5,64,310,40,ssid.length()?shorten(ssid,24):String("Enter name"));
  label(10,112,"PASSWORD / OPEN NETWORKS LEAVE BLANK",grey,1);
  tileButton(5,124,310,42,password.length()?String(password.length())+" characters":String("Enter password"));
  label(10,176,"Test first. Saved Wi-Fi stays until you confirm.",grey,1);
  pairButtons("Cancel","Test");break;
 case Joining:
  title("Testing Wi-Fi");
  label(10,68,shorten(ssid,24));label(10,104,"Waiting for a network address (20 seconds).",grey,1);
  tileButton(5,196,310,42,"Cancel");break;
 case Connected:
  title("Wi-Fi connected");
  label(10,65,shorten(ssid,24));label(10,94,WiFi.localIP().toString(),mint);
  label(10,126,"Signal "+String(WiFi.RSSI())+" dBm");
  label(10,168,"Save restarts Genesis. Cancel restores old Wi-Fi.",grey,1);
  pairButtons("Cancel","Save");break;
 case Observatory:
  title("Observatory");
  tileButton(5,49,310,34,sharing?"Publish: ON":"Publish: OFF",sharing);
  tileButton(5,85,310,34,nick.length()?"Keeper: "+nick:String("Keeper: Anonymous"),false,1);
  tileButton(5,121,310,34,"Host: "+shorten(host,41),false,1);
  label(9,159,"Public name, world ID, stats and encounters.",grey,1);
  label(9,173,cfg.host[0]&&sharing&&!host.equalsIgnoreCase(cfg.host)?"New host replaces your device key.":"Test reads stats only. Save restarts Genesis.",0xff92,1);
  tileButton(4,196,100,42,"Cancel");tileButton(107,196,102,42,"Test");tileButton(212,196,104,42,"Save",true);break;
 case Advanced:
  title("Advanced");
  tileButton(5,54,310,44,"Phone setup");
  tileButton(5,104,310,44,"Forget Wi-Fi");
  label(10,163,"Forget clears Wi-Fi and Observatory credentials.",grey,1);
  tileButton(5,196,310,42,"Back");break;
 case Power:
  title(wifiOff?"Enable Wi-Fi?":"Disable Wi-Fi?");
  label(10,70,"Credentials stay saved. The board will restart.",white,1);
  label(10,94,"BLE settings are independent.",grey,1);
  pairButtons("Cancel","Confirm");break;
 }
 dirty=false;
}
void back(){
 if(screen==Keys){keyTap(280,10);return;}
 if(screen==Networks)endScan();
 if(screen==Welcome){screen=0;dirty=true;return;}
 leave();
}
void tapHere(Point p){
 int x=p.x,y=p.y;
 if(x<0||x>=320||y<0||y>=240)return;
 if(screen==Keys){keyTap(x,y);return;}
 dirty=true;
 switch(screen){
 case Welcome:
  if(y>=103&&y<153)scan();
  else if(y>=166&&y<216)back();
  break;
 case Networks:
  if(y<34&&x>=223){endScan();scan();}
  else if(y>=198){
   if(x<77)back();
   else if(x<161){endScan();beginEdit(Name);}
   else{
    if(x<237&&page>=4)page-=4;
    if(x>=237&&page+4<count)page+=4;
    if(count>0)message=String(count)+" results   /   "+String(1+page/4)+" of "+String((count+3)/4);
   }
  }else if(y>=48&&y<196){
   int j=page+(y-48)/37;
   if(j<count){
    ssid=WiFi.SSID(j);secure=WiFi.encryptionType(j)!=WIFI_AUTH_OPEN;
    endScan();go(Credentials,secure?"Secured network":"Open network. Traffic may be visible.");
   }
  }
  break;
 case Credentials:
  if(y>=64&&y<104)beginEdit(Name);
  else if(y>=124&&y<166)beginEdit(Password);
  else if(y>=196){if(x<160)leave();else join();}
  break;
 case Joining:
  if(y>=196){restore();go(Credentials,"Test cancelled");}break;
 case Connected:
  if(y>=196){if(x<160)leave();else commitWiFi();}break;
 case Observatory:
  if(y>=49&&y<83){sharing=!sharing;message="";}
  else if(y>=85&&y<119)beginEdit(Keeper);
  else if(y>=121&&y<155)beginEdit(Host);
  else if(y>=196){if(x<106)leave();else if(x<211)probe();else saveObs();}
  break;
 case Advanced:
  if(y>=54&&y<98)openPortal();
  else if(y>=104&&y<148)screen=7;
  else if(y>=196)leave();
  break;
 case Power:
  if(y>=196){
   if(x<160)leave();
   else if(saveFirst()){
    if(prefs.putUInt("wifiOff",wifiOff?0:w.seed)==4)ESP.restart();
    else message="Settings save failed";
   }
  }
  break;
 }
}
}
