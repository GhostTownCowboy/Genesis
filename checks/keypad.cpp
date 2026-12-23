#include "../src/keypad.h"
#include <cassert>
int main(){
 bool seen[128]={};seen[' ']=true;
 for(int mode=0;mode<3;mode++)for(int r=0;r<4;r++)for(int i=0;i<10;i++){
  char c=pad::at(i*32+16,60+r*35+17,mode==1,mode==2);
  assert(c>=' '&&c<='~');seen[(unsigned char)c]=true;
 }
 for(int i=32;i<127;i++)assert(seen[i]);
 assert(!pad::at(0,200,false,false)&&!pad::at(320,60,true,false));
 assert(pad::hostname("observatory.idchq.com"));
 assert(!pad::hostname("https://foo.bar")&&!pad::hostname("foo..com"));
 assert(!pad::hostname("-a.com")&&!pad::hostname("foo-.bar")&&!pad::hostname("a.b."));
 assert(pad::keeperChar('_')&&!pad::keeperChar('"'));
}
