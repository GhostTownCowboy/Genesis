import http.client,importlib,os,subprocess,tempfile,threading,unittest
from pathlib import Path
from unittest.mock import patch

class SocietyTests(unittest.TestCase):
 def test_guide_and_reports(self):
  with tempfile.TemporaryDirectory() as td,patch.dict(os.environ,GENESIS_DB=td+'/db',OPEN_REGISTRATION='true'):
   import observatory.server as srv
   importlib.reload(srv)
   with srv.LimitedServer(('127.0.0.1',0),srv.Handler) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    try:
     def get(route):
      c=http.client.HTTPConnection(*server.server_address,timeout=5)
      c.request('GET',route)
      res=c.getresponse();self.assertEqual(res.status,200)
      body=res.read();c.close();return body
     self.assertIn(b'href="/guide"',get('/'))
     page=get('/guide')
     self.assertEqual(page,get('/guide/?v=8'))
     self.assertIn(b'Field guide',page)
     self.assertEqual(get('/guide-icons.png'),Path('docs/guide-icons.png').read_bytes())
     self.assertIn(b'guide-icons.png',page)
     s=[3,1,30,2,70,80,0,5,9,1,0,0,0,0,3,1,30]
     w=dict(id='509EE113',tick=300,population=12,food=150,wood=255,huts=3,births=0,met=0,peak=12,ideas=3,
            progress=[0,50]+[0]*9+[12]+[0]*13,age=[0,0,0,0,0,0,49,1,30],society=s)
     self.assertEqual(srv.store('a'*64,w.copy()),200)
     self.assertIn(b'society',get('/stats.json'))
     for i,x in [(0,4),(1,13),(2,31),(3,-1),(4,101),(5,True),(14,6),(15,100),(16,29)]:
      malformed=s.copy();malformed[i]=x
      self.assertEqual(srv.store('a'*64,dict(w,society=malformed)),400)
    finally:server.shutdown()
 def test_station(self):
  # Exercise production recovery code with a fake station, including missing DHCP.
  net=Path('src/network.h').read_text()
  snippet=net[net.index('StationRecovery station;'):net.index('void networkPanel()')]
  code='''#include "src/recovery.h"
#include <cassert>
#include <string>
constexpr int WIFI_STA=1,WIFI_OFF=0,WL_CONNECTED=3;
bool inPortal=false,wifiOff=false;
namespace panel {bool busy=false;bool active(){return busy;}}
std::string reportStatus;
unsigned nextPost=0,ntp=0;
namespace desk{void zone(){}}
void configTime(int,int,const char*,const char*){ntp++;}
struct Config {const char *ssid="home",*pass="password",*host="test";}cfg;
struct Fake{
 int state=WL_CONNECTED,ip=1,starts=0,power=1;
 int status(){return state;}
 int localIP(){return ip;}
 void mode(int i){power=i;}
 void setAutoReconnect(bool){}
 void persistent(bool flag){assert(!flag);}
 void disconnect(bool,bool erase){assert(!erase);}
 void begin(const char *s,const char *p){assert(s==cfg.ssid&&p==cfg.pass);starts++;}
}WiFi;
'''+snippet+'''
int main(){
 maintainStation(0);assert(ntp==1);
 WiFi.ip=0;maintainStation(1);maintainStation(15001);assert(WiFi.starts==1);
 WiFi.state=0;maintainStation(35001);maintainStation(75001);assert(WiFi.power==0);
 maintainStation(75501);assert(WiFi.power==1&&WiFi.starts==3);
 WiFi.state=3;WiFi.ip=42;maintainStation(76000);
 assert(nextPost==79000&&ntp==2&&station.online);
 WiFi.state=0;maintainStation(77000);
 panel::busy=true;maintainStation(99000);panel::busy=false;
 inPortal=true;maintainStation(110000);inPortal=false;
 wifiOff=true;maintainStation(160000);
 wifiOff=false;cfg.ssid="";maintainStation(220000);
 assert(WiFi.starts==3&&ntp==2);
}'''
  with tempfile.TemporaryDirectory() as td:
   subprocess.run(['g++','-std=c++11','-x','c++','-','-o',td+'/wifi'],input=code.encode(),check=True)
   subprocess.run([td+'/wifi'],check=True)
