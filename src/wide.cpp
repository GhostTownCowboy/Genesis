#ifdef GEN_WIDE
#include <Arduino.h>
#include <Wire.h>
#include <SdFat.h>
#include "wide_input.h"
#include <display/Arduino_RGB_Display.h>
namespace wide {
// Standard 800x480 Waveshare S3 boards only. See WIDE.md.
static Arduino_ESP32RGBPanel bus(5,3,46,7,
 1,2,42,41,40, 39,0,45,48,47,21, 14,38,18,17,10,
 0,40,48,88, 0,13,3,32, 1,16000000);
static Arduino_RGB_Display panel(800,480,&bus,0,true);
static bool sendByte(uint8_t addr,uint8_t v){
 Wire.beginTransmission(addr);Wire.write(v);return Wire.endTransmission()==0;
}
// EX1 touch reset, EX2 backlight, EX3 LCD reset, EX4 SD CS, EX5 USB low.
static bool outputs(uint8_t bits){return sendByte(0x38,bits);}
static uint8_t gt=0x5d;
static bool readGT(uint16_t reg,uint8_t *p,uint8_t count){
 Wire.beginTransmission(gt);Wire.write(uint8_t(reg>>8));Wire.write(uint8_t(reg));
 if(Wire.endTransmission(false)!=0||Wire.requestFrom(gt,count)!=count)return false;
 while(count--)*p++=Wire.read();
 return true;
}
static bool ack(){
 Wire.beginTransmission(gt);Wire.write(0x81);Wire.write(0x4e);Wire.write(uint8_t(0));
 return Wire.endTransmission()==0;
}
Input finger;
void poll(){
 static uint32_t last=0,seen=0;
 uint32_t now=millis();
 if(now-last<9)return;
 last=now;
 uint8_t status=0,pt[5];
 if(!readGT(0x814e,&status,1)||!(status&128)){
  if(now-seen>120&&finger.held)finger.cancel();
  return;
 }
 seen=now;
 uint8_t n=status&15;
 bool valid=n==1&&readGT(0x814f,pt,5);
 if(!ack()){finger.cancel();return;}
 if(!n)finger.release();
 else if(valid)finger.sample(pt[1]+256*pt[2],pt[3]+256*pt[4]);
 else finger.cancel();
}
bool begin(){
 if(!psramFound()||!Wire.begin(8,9,400000))return false;
 pinMode(4,OUTPUT);digitalWrite(4,LOW);
 if(!sendByte(0x24,1)||!outputs(0x10))return false;
 delay(25);
 if(!outputs(0x1a))return false;
 delay(60);pinMode(4,INPUT);delay(100);
 uint8_t id[4]={};
 if(!readGT(0x8140,id,4)){gt=0x14;if(!readGT(0x8140,id,4))return false;}
 Serial.printf("Touch %.4s at %02x\n",(char*)id,gt);
 if(!panel.begin())return false;
 panel.fillScreen(0x08e4);
 panel.setTextColor(0x5718);panel.setTextSize(2);
 panel.setCursor(10,210);panel.print("WIDE");
 panel.setCursor(10,240);panel.print("BETA");
 panel.fillRoundRect(726,175,68,130,10,0x19cb);
 panel.setTextColor(0xffff);panel.setCursor(736,207);panel.print("BOOT");
 panel.setTextSize(1);panel.setCursor(736,250);panel.print("Hold 2s");
 panel.setCursor(748,266);panel.print("Save");
 return outputs(0x1e);
}
void rect(int x,int y,int w,int h,uint16_t c){
 if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
 if(x+w>320)w=320-x;
 if(y+h>240)h=240-y;
 if(w>0&&h>0)panel.fillRect(80+2*x,2*y,2*w,2*h,c);
}
void bitmap(int x,int y,uint16_t *p,int w,int h){
 static uint16_t line[640];
 if(x<0||y<0||w<=0||h<=0||x+w>320||y+h>240)return;
 for(int i=0;i<h;i++){
  for(int j=0;j<w;j++){line[j*2]=line[j*2+1]=*p++;}
  for(int k=0;k<2;k++)panel.draw16bitRGBBitmap(80+2*x,2*(y+i)+k,line,2*w,1);
 }
}
}
// SdFat external CS hooks. Never toggle GPIO0 (RGB green).
void sdCsInit(SdCsPin_t){wide::outputs(0x1e);}
void sdCsWrite(SdCsPin_t,bool high){wide::outputs(high?0x1e:0x0e);}
#endif
