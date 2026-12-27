#pragma once
#include "display_profiles.h"
cyd::Profile displayMode=cyd::STNormal;
const char* const displayNames[]={"ST7789 normal","ILI9341 normal","ILI9341 inverted","ST7789 inverted"};

void beginDisplay(cyd::Profile p){
 digitalWrite(BL,LOW);
 if(cyd::ili(p)){
  iliPanel.begin(27000000);
  iliPanel.setRotation(1);
  iliPanel.invertDisplay(cyd::inverted(p));
  lcd=&iliPanel;
 }else{
  stPanel.init(240,320);
  stPanel.setRotation(1);
  stPanel.invertDisplay(cyd::inverted(p));
  lcd=&stPanel;
 }
 lcd->setTextWrap(false);
 lcd->fillScreen(bg);
 digitalWrite(BL,HIGH);
 Serial.printf("LCD %s\n",displayNames[p]);
}

// Keep touch and simulation paused while GPIO0 is the only required input.
// A power cycle discards a preview. Never store the panel on a world's SD.
void chooseDisplay(bool initial=false){
 auto preview=displayMode;
 while(!digitalRead(0))delay(10);
 for(;;){
  beginDisplay(preview);
  label(14,14,"GENESIS  /  DISPLAY",mint,1);
  label(261,14,String(int(preview)+1)+" / 4",grey,1);
  label(14,41,displayNames[preview],white);
  const uint16_t colors[]={0xf800,0x07e0,0x001f,0xffff,0};
  const char* names[]={"RED","GREEN","BLUE","WHITE","BLACK"};
  for(int i=0;i<5;i++){
   lcd->fillRect(14+i*59,78,55,44,colors[i]);
   label(18+i*59,130,names[i],white,1);
  }
  label(14,156,"Match bars to labels on a dark background.",grey,1);
  label(14,180,"Tap BOOT for next",mint);
  label(14,209,"Hold BOOT 2s to save",white);
  cyd::Action action;
  do{
   uint32_t idle=millis();
   while(digitalRead(0)){
    if(!initial&&millis()-idle>=60000){
     beginDisplay(displayMode);dirty=true;lastTick=millis();return;
    }
    delay(10);
   }
   uint32_t start=millis();
   while(!digitalRead(0))delay(10);
   action=cyd::released(millis()-start);
   delay(55);
  }while(action==cyd::Ignore);
  if(action==cyd::Cycle){preview=cyd::next(preview);continue;}
  displayMode=preview;
  lcd->fillScreen(bg);
  if(!havePrefs||prefs.putUChar("lcdMode",uint8_t(preview))!=1){
   label(12,94,"Display not saved",white);
   label(12,127,"Active until restart",grey,1);
   delay(2200);lcd->fillScreen(bg);
  }
  dirty=true;lastTick=millis();return;
 }
}
