#pragma once
// Record one UI pass. Composite text over its background before touching the LCD.
// The map owns y=24..199 exclusively while visible. No SPI readback or frame buffer.
namespace refresh {
constexpr int rows=4, cols=64;
struct Op {int16_t x,y,w,h;uint16_t color;uint8_t size,radius;};
struct Buffer {
 Op ops[128];
 char strings[1024];
 uint32_t hashes[240/rows][320/cols];
};
GFXcanvas16 strip(320,rows);
Buffer *buf=nullptr;
int used=0,count=0;
bool active=false,invalid=true,mapVisible=false;
void reset(){invalid=true;mapVisible=false;}
void begin(){
 static bool attempted=false;
 if(!attempted){
  attempted=true;
  if(strip.getBuffer())buf=(Buffer*)calloc(1,sizeof(Buffer));
 }
 active=buf!=nullptr;count=used=0;
}
void glyph(int id,int x,int y,int scale,int offset,Adafruit_GFX &target);
void paint(Adafruit_GFX &target,int offset,int height){
 for(int i=0;i<count;i++){
  const Op &o=buf->ops[i];
  int y=o.y-offset;
  if(y>=height||y+o.h<=0)continue;
  if(o.size){
   const char *s=buf->strings+o.w;
   for(int x=o.x;*s&&x<320;x+=6*o.size)
    target.drawChar(x,y,(uint8_t)*s++,o.color,o.color,o.size);
  }else if(o.radius==255)glyph(o.color,o.x,o.y,o.w,offset,target);
  else if(o.radius)target.fillRoundRect(o.x,y,o.w,o.h,o.radius,o.color);
  else target.fillRect(o.x,y,o.w,o.h,o.color);
 }
}
bool room(int bytes=0){
 if(!active)return false;
 if(count<128&&used+bytes<=int(sizeof buf->strings))return true;
 // Unexpected large page: replay once, then pass remaining calls through.
 active=false;reset();paint(*lcd,0,240);return false;
}
bool text(int x,int y,const String &s,uint16_t color,int size){
 int n=s.length()+1;
 if(n==1)return active;
 if(!room(n))return false;
 buf->ops[count++]={int16_t(x),int16_t(y),int16_t(used),int16_t(8*size),color,uint8_t(size),0};
 memcpy(buf->strings+used,s.c_str(),n);used+=n;return true;
}
void box(int x,int y,int w,int h,int radius,uint16_t color){
 if(w<=0||h<=0)return;
 if(room())buf->ops[count++]={int16_t(x),int16_t(y),int16_t(w),int16_t(h),color,0,uint8_t(radius)};
 else{
  reset();
  if(radius)lcd->fillRoundRect(x,y,w,h,radius,color);
  else lcd->fillRect(x,y,w,h,color);
 }
}
void rect(int x,int y,int w,int h,uint16_t c){box(x,y,w,h,0,c);}
void finish(bool map,bool skipBody){
 if(!active){mapVisible=map;return;}
 active=false;
 for(int y=0;y<240;y+=rows){
  if(y>=24&&((map&&y<200)||(skipBody&&y<220)))continue;
  strip.fillScreen(bg);paint(strip,y,rows);
  auto pix=strip.getBuffer();
  int left=320,right=0;
  for(int x=0;x<320;x+=cols){
   uint32_t sig=2166136261u;
   for(int j=0;j<rows;j++)for(int k=0;k<cols;k++)
    sig=(sig^pix[320*j+x+k])*16777619u;
   auto &prior=buf->hashes[y/rows][x/cols];
   if(invalid||sig!=prior||(mapVisible&&!map&&y>=24&&y<200)){
    prior=sig;if(x<left)left=x;right=x+cols;
   }
  }
  if(right<=left)continue;
  int width=right-left;
  if(width!=320)for(int j=0;j<rows;j++)
   memmove(pix+j*width,pix+j*320+left,width*sizeof(*pix));
  lcd->drawRGBBitmap(left,y,pix,width,rows);
 }
 invalid=false;mapVisible=map;
}
}
