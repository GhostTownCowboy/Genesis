// Drive the production touchscreen handlers without a board. No radio or flash access.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <string>
#include <map>
#include <vector>
struct String:std::string {
 using std::string::string;
 String()=default;
 String(std::string v):std::string(v){}
 String(char v):std::string(1,v){}
 String(unsigned long v):std::string(std::to_string(v)){}
 String(int v):std::string(std::to_string(v)){}
 void toCharArray(char *p,size_t n)const{snprintf(p,n,"%s",c_str());}
 void setCharAt(size_t i,char c){at(i)=c;}
 void remove(size_t i){erase(i);}
 String substring(unsigned a,unsigned b=999)const{return substr(a,b-a);}
 void trim(){while(!empty()&&back()==' ')pop_back();while(!empty()&&front()==' ')erase(0,1);}
 void toLowerCase(){for(char &c:*this)c=tolower(c);}
 bool equalsIgnoreCase(String other)const{String s=*this;s.toLowerCase();other.toLowerCase();return s==other;}
};
struct Point{int x,y;};
int screen=0;
bool wifiOff=false,dirty=false,canWrite=true,saveOK=true,havePrefs=true;
uint32_t now=1;
uint32_t millis(){return now;}
void delay(unsigned n){now+=n;}
uint32_t esp_random(){return ++now;}
void checkpoint(){}
void openPortal(){}
String keeper,roots;
struct World{uint32_t seed=42;}w;
struct RadioSettings{char ssid[33],pass[64],host[97],token[65];uint32_t world;uint8_t ble;}cfg={},saved={};
struct Preferences{
 int writes=0;std::map<std::string,String> kv;
 String getString(String key,String def){return kv.count(key)?kv[key]:def;}
 size_t putString(String key,String v){kv[key]=v;return v.length();}
 bool isKey(String key){return kv.count(key);}
 bool remove(String key){return kv.erase(key);}
 size_t putUInt(String key,unsigned v){kv[key]=String((int)v);return 4;}
 size_t putBytes(String,const void* ptr,size_t n){writes++;memcpy(&saved,ptr,n);return n;}
} prefs;
struct Esp{void restart(){}int getFreeHeap(){return 90000;}}ESP;
enum {bg,blue,mint,white,grey,WIFI_OFF,WIFI_STA,WL_CONNECTED,WL_CONNECT_FAILED,WL_NO_SSID_AVAIL,WIFI_AUTH_OPEN};
struct Display{
 void fillScreen(int){}
 void fillRect(int,int,int,int,int){}
 void fillRoundRect(int x,int y,int a,int b,int,int){assert(x>=0&&y>=0&&x+a<=320&&y+b<=240);}
}st;
std::vector<String> shown;
void label(int x,int y,String text,int=white,int size=2){
 assert(x>=0&&y>=0&&x+int(text.size())*6*size<=320&&y+size*8<=240);
 shown.push_back(text);
}
struct Address{operator uint32_t(){return 1;}String toString(){return "192.168.1.42";}};
using IPAddress=Address;
int mockDNS=1,mockGet=200,mockTLS=0;
struct Radio{
 int hostByName(const char*,IPAddress&){return mockDNS;}
 int state=0;String network;
 void setAutoReconnect(bool){}
 void persistent(bool){}
 void disconnect(bool,bool){state=0;}
 void mode(int){}
 void begin(String name,String){network=name;}
 void scanDelete(){}
 int scanNetworks(bool,bool){return 18;}
 String SSID(int i=-1){return i<0?network:String("Wireless-")+String(i);}
 int RSSI(int=-1){return -57;}
 int encryptionType(int){return 123;}
 int status(){return state;}
 Address localIP(){return {};}
}WiFi;
struct WiFiClientSecure{int lastError(char*,size_t){return mockTLS;}void setCACert(String){}void setHandshakeTimeout(int){}};
struct HTTPClient{
 void setTimeout(int){}void setConnectTimeout(int){}
 bool begin(WiFiClientSecure&,String){return true;}
 void useHTTP10(bool){}
 int GET(){return mockGet;}
 HTTPClient& getStream(){return *this;}
 int readBytes(char*p,int n){memcpy(p,"{\"worlds\":",n);return n;}
 void end(){}
};
#include "../src/device_setup.h"
static void verifyEditor(panel::Field f, const char *prompt){
 using namespace panel;
 beginEdit(f);
 auto check=[&](const char *firstKey){
  shown.clear();draw();
  auto has=[](const char *s){return std::find(shown.begin(),shown.end(),s)!=shown.end();};
  assert(has(prompt)&&has("Cancel")&&has("Done")&&has("Space")&&has("Del"));
  assert(has(f==Password?"Show":"Clear"));
  assert(has(firstKey));
  for(int row=0;row<4;row++)for(int col=0;col<10;col++){
   char key[]={pad::key(col,row,upper,marks),0};
   assert(has(key));
  }
 };
 check("q");
 tapHere({80,216});check("Q");
 tapHere({25,216});check("!");
 tapHere({280,15});assert(screen!=Keys);
}
int main(){
 using namespace panel;
 verifyEditor(Keeper,"Keeper");
 verifyEditor(Host,"Hostname");
 verifyEditor(Name,"Wi-Fi name");
 verifyEditor(Password,"Password");
 strcpy(cfg.ssid,"Saved");
 go(Welcome);draw();tapHere({130,125});draw();
 assert(screen==Networks&&count==18);
 tapHere({295,215});draw();assert(page==4);
 tapHere({100,57});draw();assert(ssid=="Wireless-4"&&secure);
 tapHere({120,146});draw();assert(screen==Keys);
 for(int i=0;i<8;i++)tapHere({16+i*32,70});
 assert(edit=="12345678");
 shown.clear();draw();assert(std::find(shown.begin(),shown.end(),"********_")!=shown.end());assert(std::find(shown.begin(),shown.end(),"12345678_")==shown.end());
 tapHere({201,16});assert(visible);
 tapHere({287,224});draw();assert(!visible&&password=="12345678");
 tapHere({221,212});draw();assert(screen==Joining);
 WiFi.state=WL_CONNECT_FAILED;now+=21000;pollJoin();draw();
 assert(screen==Credentials&&prefs.writes==0&&WiFi.SSID()=="Saved");
 tapHere({221,212});WiFi.state=WL_CONNECTED;pollJoin();draw();
 assert(screen==Connected&&!prefs.writes);
 tapHere({27,220});assert(!prefs.writes&&WiFi.SSID()=="Saved");
 ssid="Home";password="87654321";join();WiFi.state=WL_CONNECTED;pollJoin();
 saveOK=false;commitWiFi();assert(!prefs.writes);saveOK=true;commitWiFi();
 assert(prefs.writes==1&&!strcmp(saved.ssid,"Home")&&!strcmp(saved.pass,"87654321"));
 cfg=saved;showObs();draw();probe();assert(message=="Stats reachable. No data sent."&&prefs.writes==1);
 mockDNS=0;probe();assert(message=="DNS lookup failed");mockDNS=1;
 mockGet=-1;mockTLS=-0x2700;probe();assert(message=="Cert verify failed");
 mockTLS=0;mockGet=-11;probe();assert(message=="Read timeout");
 mockGet=403;probe();assert(message=="Stats HTTP 403");mockGet=200;
 sharing=true;nick="Cowboy";saveObs();assert(strlen(saved.token)==64&&prefs.kv["keeper"]=="Cowboy");
 cfg=saved;String key=cfg.token;sharing=false;saveObs();assert(!saved.host[0]);
 cfg=saved;showObs();sharing=true;saveObs();assert(key==saved.token);
 cfg=saved;host="new.example.org";saveObs();assert(key!=saved.token);
 go(Advanced);draw();go(Power);draw();tapHere({211,218});assert(prefs.isKey("wifiOff"));
 beginEdit(Host);tapHere({205,11});assert(!edit.length());back();assert(host=="new.example.org");
}
