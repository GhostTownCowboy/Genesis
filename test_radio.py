"""Compile the production radio paths against a strict GAP-mode mock."""
from pathlib import Path
import subprocess,tempfile,unittest

class Radio(unittest.TestCase):
 def test_mutual_contact(self):
  src=Path('src/network.h').read_text()
  send=src[src.index('bool advertising='):src.index('void startNetwork()')]
  recv=src[src.index(' if(inbox){',src.index('void serviceNetwork()')):src.index(' if(!cfg.host[0]||!saveOK')]
  code=r'''
#include "checks/mock_string.h"
#include "src/world.h"
#include <cassert>
#include <queue>
using namespace sim;
World w;
struct {bool ble=true;} cfg;
uint32_t esp_random(){return 123;}
constexpr int BLE_GAP_CONN_MODE_NON=0, BLE_HCI_ADV_TYPE_ADV_NONCONN_IND=3;
struct NimBLEUUID{std::string id;NimBLEUUID(const char* s):id(s){}};
struct NimBLEAdvertisementData{
 std::string bytes;
 void setFlags(int v){assert(v==6);}
 void setServiceData(NimBLEUUID uuid,std::string s){assert(uuid.id.size()==36&&s.size()+21<=31);bytes=s;}
 std::string getServiceData(NimBLEUUID){return bytes;}
};
using NimBLEAdvertisedDevice=NimBLEAdvertisementData;
namespace scenery{void heard(NimBLEAdvertisedDevice*){}}
struct NimBLEAdvertisedDeviceCallbacks{virtual void onResult(NimBLEAdvertisedDevice*)=0;};
struct NimBLEScanResults{};
struct Stack{
 int mode=-1;bool running=false,fail=false;
 NimBLEAdvertisementData packet;
 void stop(){running=false;}
 bool isAdvertising(){return running;}
 void setScanResponse(bool v){assert(!v);}
 void setAdvertisementType(int v){mode=v;}
 void setMinInterval(int){}
 void setMaxInterval(int){}
 void setAdvertisementData(NimBLEAdvertisementData d){packet=d;}
 bool start(){return running=mode==0&&!fail;}
 bool start(int seconds,void(*)(NimBLEScanResults),bool){assert(seconds==4);return !fail;}
} host;
struct NimBLEDevice{static Stack* getAdvertising(){return &host;}static Stack* getScan(){return &host;}};
uint32_t now=0,nextScan=0;
bool inbox=true;
std::queue<std::string> q;
void xQueueSend(bool,void *p,int){q.emplace((char*)p,8);}
bool xQueueReceive(bool,void *p,int){if(q.empty())return false;memcpy(p,q.front().data(),8);q.pop();return true;}
''' + send + '\nvoid poll(){\n' + recv + r'''
}
int main(){
 auto receive=[](NimBLEAdvertisedDevice d){static_cast<NimBLEAdvertisedDeviceCallbacks&>(listener).onResult(&d);poll();};
 World oak={},grey={};oak.start(0x509EE113);grey.start(0x6EE7CAED);
 w=oak;advertise();assert(advertising&&host.mode==0);auto first=host.packet;
 receive(first);assert(!w.met&&!receivedFrames);
 w=grey;receive(first);assert(w.met==1&&w.peers[0]==oak.seed&&w.story[0]);
 receive(first);assert(w.met==1);advertise();auto reply=host.packet;
 w=oak;receive(reply);assert(w.met==1&&w.peers[0]==grey.seed);
 assert(scansStarted==1&&receivedFrames==3);
 assert(radioSummary()=="TX on  Scans 1  RX 3");
 host.fail=true;now=nextScan;poll();assert(scanFailed&&!advertising&&nextScan-now<8000);
 assert(radioSummary()=="TX FAIL  Scan FAIL  RX 3");
 host.fail=false;now=nextScan;poll();assert(!scanFailed&&advertising&&scansStarted==2);
 World town={};town.start(0x12345678);town.nameMark=places::edition;
 World visitor={};visitor.start(0xabcdef01);
 for(int i=0;i<3;i++){
  w=town;advertise();auto frame=host.packet;
  w=visitor;receive(frame);visitor=w;
 }
 assert(visitor.met==1&&visitor.namedPeer(0)&&visitor.story[0]);
 assert(!oak.namedPeer(0));
}
'''
  with tempfile.TemporaryDirectory() as tmp:
   exe=tmp+'/radio'
   subprocess.run(['g++','-std=c++11','-I.','-x','c++','-','-o',exe],input=code,text=True,check=True)
   subprocess.run([exe],check=True)
