#include "mock_string.h"
#include "../src/world.h"
#include <cassert>
using namespace sim;
World w;
constexpr int HEX=16,DEC=10,grey=1,mint=2,white=3,blue=4,bg=5;
struct Paint{void fillRect(int x,int y,int width,int height,int){assert(x>=0&&x+width<=320&&y+height<=215);}} st; auto *lcd=&st;
void label(int x,int y,String text,int=white,int size=2){
 assert(x>=0&&y>=0&&x+int(text.length())*6*size<=320&&y+8*size<=215);
}
void menuButton(int x,int y,int width,String title){assert(x>=0&&x+width<=320&&y+36<=215&&title.length()*12<=unsigned(width));}
String personById(uint32_t id){
 uint32_t h=id*2654435761u+w.seed;
 return String(heroFirst(h))+heroLast(h)+" #"+String(id);
}
#include "../src/legend.h"
void icon8(int id,int x,int y,int scale){assert(id>=0&&id<30&&x+8*scale<=320&&y+8*scale<=175);}
String radioSummary(){return "TX FAIL  Scans 10000  RX 100000";}
namespace refresh {void rect(int x,int y,int w,int h,int c){lcd->fillRect(x,y,w,h,c);}}
#include "../src/chronicle.h"
int main(){
 w.start(0x509ee113);w.add(0,1);treeFocus=13;drawTree();assert(recordedParent(13)==1&&firstChild(1)==13);w.age.discoveries=8191;w.age.hero=12;w.age.heroWins=3;
 w.visit(94,3,8191,6);for(int k=6;k<=44;k++)w.log(k,k==8?2:12);
 for(int j=0;j<14;j++){
  assert(bookPage==j);chronicle();
  if(j==1){
   bookPage=2;for(int i=13;i<100;i++)w.unlock(i);
   for(int f=0;f<10;f++){
    for(int k=0;k<10;k++){turnBook({30+160*(k%2),55+18*(k/2)});assert(storyChoice==order7[f*10+k]);chronicle();}
    turnBook({280,190});
   }
   turnBook({10,37});assert(bookPage==16);chronicle();turnBook({141,190});assert(bookPage==17);chronicle();
   bookPage=1;j++;
  }
  if(j==7)for(int k=0;k<4;k++){turnBook({30+160*(k%2),55+20*(k/2)});assert(storyChoice==k+8);chronicle();}
  turnBook({270,190});
 }
 assert(!bookPage);
 bookPage=14;turnBook({40,195});assert(bookPage==18);chronicle();turnBook({285,191});
 for(int i=0;i<30;i++){
  legendPage=i/6;bookPage=19;chronicle();turnBook({40+160*(i%2),60+40*((i%6)/2)});assert(bookPage==20&&inspected==i);chronicle();
 }
 bookPage=16;turnBook({100,142});assert(bookPage==worksPage);
 for(unsigned n=0;n<8;n++){
  turnBook({20+38*int(n),155});assert(workSlot==n);chronicle();
  turnBook({270,190});assert(workSlot==(n+1)%8);
  turnBook({15,190});assert(workSlot==n);
 }
 turnBook({145,190});assert(bookPage==16);
 bookPage=0;
 w.registry.customs=63;w.people[0].health=0;w.remember(w.people[0],1);
 for(int i=0;i<12;i++){
  turnBook({150,190});assert(bookPage==indexPage);chronicle();
  if(i>=6){turnBook({120,190});chronicle();}
  turnBook({80+160*(i%2),70+41*((i%6)/2)});assert(bookPage==topics[i]);chronicle();turnBook({236,99});chronicle();
 }
}
