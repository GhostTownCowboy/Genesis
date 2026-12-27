// Drive the real display setup against a scripted GPIO0 and recording LCD.
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>
using String=std::string;
String number(int x){return std::to_string(x);}
#define String(x) number(x)
struct Panel {
 bool inverted=false;
 void begin(int hz){assert(hz==27000000);}
 void init(int w,int h){assert(w==240&&h==320);}
 void setRotation(int r){assert(r==1);}
 void invertDisplay(bool v){inverted=v;}
 void setTextWrap(bool){}
 void fillScreen(int){}
 void fillRect(int x,int y,int w,int h,int){assert(x>=0&&x+w<=320&&y>=0&&y+h<=240);}
}stPanel,iliPanel,*lcd;
constexpr int BL=21,LOW=0,HIGH=1,bg=0,mint=1,white=2,grey=3;
bool dirty=false,havePrefs=true;
uint32_t lastTick=0,clockMs=0;
uint32_t millis(){return clockMs;}
void delay(unsigned n){clockMs+=n;assert(clockMs<90000);}
void digitalWrite(int,int){}
std::vector<std::pair<unsigned,unsigned>> presses;
int digitalRead(int pin){
 assert(pin==0);
 for(auto p:presses)if(clockMs>=p.first&&clockMs<p.second)return 0;
 return 1;
}
struct {int mode=-1,writes=0;int putUChar(String key,uint8_t p){assert(key=="lcdMode");writes++;mode=p;return 1;}}prefs;
struct {void printf(const char*,const char*){}}Serial;
void label(int x,int y,String s,int,int size=2){assert(x>=0&&y>=0&&x+6*size*s.size()<=320&&y+8*size<=240);}
#include "../src/display_ui.h"
int main(){
 for(unsigned i=0;i<4;i++){
  displayMode=cyd::STNormal;clockMs=0;presses.clear();
  for(unsigned j=0;j<i;j++)presses.push_back({100+j*500,200+j*500});
  presses.push_back({100+i*500,2250+i*500});
  chooseDisplay(true);
  assert(prefs.mode==int(i)&&prefs.writes==int(i+1)&&displayMode==i);
  assert(lcd==((i==1||i==2)?&iliPanel:&stPanel));
  assert(lcd->inverted==(i>=2));
 }
 presses={{100,200}};clockMs=0;
 chooseDisplay();
 assert(displayMode==cyd::STInverted&&lcd==&stPanel&&lcd->inverted&&prefs.writes==4);
}
