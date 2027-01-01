// Exercise incremental transfers, clipping, overflow and page ownership without SPI.
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <vector>
#include "mock_string.h"
constexpr uint16_t bg=7;
struct Adafruit_GFX {
 std::vector<uint16_t> pixels;
 int height,sent=0;
 Adafruit_GFX(int width,int h):pixels(width*h),height(h){}
 uint16_t* getBuffer(){return pixels.data();}
 void fillRect(int x,int y,int w,int h,uint16_t c){
  for(int r=y;r<y+h;r++)for(int a=x;a<x+w;a++)
   if(r>=0&&r<height&&a>=0&&a<320)pixels[r*320+a]=c;
 }
 void fillScreen(int c){fillRect(0,0,320,height,c);}
 void fillRoundRect(int x,int y,int w,int h,int,int c){fillRect(x,y,w,h,c);}
 void drawChar(int x,int y,int c,int,int,int size){fillRect(x,y,size*5,size*7,c);}
 void drawRGBBitmap(int x,int y,uint16_t *src,int w,int h){
  assert(x>=0&&y>=0&&x+w<=320&&y+h<=height);
  sent+=w*h;
  for(int i=0;i<h;i++)memcpy(&pixels[(y+i)*320+x],src+i*w,2*w);
 }
} panel(320,240);
using GFXcanvas16=Adafruit_GFX;
auto lcd=&panel;
#include "../src/refresh.h"
void refresh::glyph(int,int,int,int,int,Adafruit_GFX&){assert(false);}
int main(){
 using namespace refresh;
 static_assert(sizeof(Buffer)+320*rows*2<=6400,"check UI memory");
 auto frame=[](bool map,const char *value){
  panel.sent=0;begin();
  rect(0,0,320,24,bg);
  assert(text(135,7,value,1,1));
  if(!map)box(90,65,140,25,5,42);
  finish(map,false);
 };
 frame(false,"123");assert(panel.sent==320*240);
 auto &ota=transient::acquire<transient::Transfer>();
 memset(ota.data,0xad,sizeof ota.data);
 frame(false,"123");assert(panel.sent==0);
 assert(sizeof(ota.data)==2048&&buf==nullptr);
 static_assert(sizeof(Buffer)==2560,"UI command storage");
 frame(false,"4");assert(panel.sent>0&&panel.sent<320*24);
 assert(panel.pixels[9*320+135]=='4'&&panel.pixels[9*320+141]==bg);
 panel.fillRect(0,24,320,176,98);frame(true,"4");
 assert(panel.pixels[70*320+100]==98);
 frame(false,"4");assert(panel.pixels[70*320+100]==42);
 reset();frame(false,"4");assert(panel.sent==320*240);
 begin();for(int i=0;i<129;i++)rect(i,30,1,1,101);
 assert(!active&&invalid&&panel.pixels[30*320]==101&&panel.pixels[30*320+128]==101);
 begin();assert(!text(0,0,String(1100,'x'),42,1)&&!active);
 puts("Refresh transfer checks passed");
}
