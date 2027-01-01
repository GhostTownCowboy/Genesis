#pragma once
#include <Adafruit_GFX.h>
#include "wide_input.h"
namespace wide {
extern Input finger;
void poll();
bool begin();
void rect(int x,int y,int w,int h,uint16_t color);
void bitmap(int x,int y,uint16_t *p,int w,int h);
struct View:Adafruit_GFX {
 View():Adafruit_GFX(320,240){}
 void drawPixel(int16_t x,int16_t y,uint16_t c) override {rect(x,y,1,1,c);}
 void fillRect(int16_t x,int16_t y,int16_t w,int16_t h,uint16_t c) override {rect(x,y,w,h,c);}
 void drawRGBBitmap(int16_t x,int16_t y,uint16_t *p,int16_t w,int16_t h){bitmap(x,y,p,w,h);}
};
}
inline bool bootReleased(){wide::poll();return wide::finger.origin!=wide::Hit::Button;}
