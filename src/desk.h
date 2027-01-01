#pragma once
#include <time.h>
namespace desk {
struct Settings {uint8_t mode,zone,hours,date,seconds,pos,shade,dim;};
Settings opt={0,0,0,1,0,1,1,0},draft;
struct Zone {const char *name,*rule;};
const Zone zones[]={
 {"UTC","UTC0"},{"US Eastern","EST5EDT,M3.2.0,M11.1.0"},{"US Central","CST6CDT,M3.2.0,M11.1.0"},
 {"US Mountain","MST7MDT,M3.2.0,M11.1.0"},{"US Pacific","PST8PDT,M3.2.0,M11.1.0"},
 {"Arizona","MST7"},{"Alaska","AKST9AKDT,M3.2.0,M11.1.0"},{"Hawaii","HST10"},
 {"UK","GMT0BST,M3.5.0/1,M10.5.0/2"},{"Central EU","CET-1CEST,M3.5.0,M10.5.0/3"},
 {"Eastern EU","EET-2EEST,M3.5.0/3,M10.5.0/4"},{"India","IST-5:30"},{"China","CST-8"},
 {"Japan","JST-9"},{"Sydney","AEST-10AEDT,M10.1.0,M4.1.0/3"},{"NZ","NZST-12NZDT,M9.5.0,M4.1.0/3"}};
const unsigned zoneCount=sizeof zones/sizeof zones[0];
const char* modes[]={"Off","Always","Idle 30s","Idle 2m","Idle 5m"};
const char* positions[]={"Top","Center","Bottom"};
unsigned waitMs[]={0,0,30000,120000,300000};
bool valid(const Settings &s){
 return s.mode<5&&s.zone<zoneCount&&s.hours<2&&s.date<2&&s.seconds<2&&s.pos<3&&s.shade<2&&s.dim<4;
}
void zone(){setenv("TZ",zones[opt.zone].rule,1);tzset();}
bool shown=false,failed=false;
uint32_t activity=0,peek=0;
bool peeking=false;
int top=0,brightness=255;
GFXcanvas1 mask(208,64);
char previous[48]={};
void wake(){
#ifndef GEN_WIDE
 if(brightness!=255){analogWrite(BL,255);brightness=255;}
#endif
 activity=millis();
}
void init(){
 Settings s={};
 if(havePrefs&&prefs.getBytesLength("clock10")==sizeof s&&prefs.getBytes("clock10",&s,sizeof s)==sizeof s&&valid(s))opt=s;
 zone();wake();
}
void invalidate(int y){
 for(int r=y/8;r<y/8+8;r++)for(int x=7;x<33;x++)cacheTile[r*40+x]=0;
}
bool dismiss(){
 if(!shown)return false;
 invalidate(top);wake();peeking=true;peek=millis();shown=false;dirty=true;return true;
}
void prepare(){
 uint32_t now=millis();
 if(peeking&&now-peek>=15000)peeking=false;
 bool on=mask.getBuffer()&&opt.mode&&!inspectMode&&!peeking&&now-activity>=waitMs[opt.mode];
 if(!on){if(shown){invalidate(top);shown=false;}if(brightness!=255)wake();return;}
 time_t t=time(nullptr);struct tm tm={};
 bool synced=t>1700000000&&localtime_r(&t,&tm);
 int level[]={255,128,64,26};
 int desired=synced&&(tm.tm_hour>=22||tm.tm_hour<7)?level[opt.dim]:255;
#ifndef GEN_WIDE
 if(desired!=brightness){analogWrite(BL,desired);brightness=desired;}
#endif
 char hm[20]="--:--",date[24]="Waiting for Wi-Fi";
 if(synced){
  strftime(hm,sizeof hm,opt.hours?(opt.seconds?"%H:%M:%S":"%H:%M"):(opt.seconds?"%I:%M:%S":"%I:%M"),&tm);
  if(!opt.hours&&hm[0]=='0')memmove(hm,hm+1,strlen(hm));
  date[0]=0;if(opt.date)strftime(date,sizeof date,"%a %d %b %Y",&tm);
 }
 const char *ampm=opt.hours||!synced?"":tm.tm_hour>=12?"PM":"AM";
 char key[48];snprintf(key,sizeof key,"%s%s%s",hm,date,ampm);
 if(shown&&!strcmp(key,previous))return;
 int newTop=8+opt.pos*48;
 bool digitsOnly=shown&&top==newTop&&strlen(previous)==strlen(key)
  &&!strcmp(previous+strlen(hm),key+strlen(hm));
 if(!digitsOnly){
  if(shown&&top!=newTop)invalidate(top);
  invalidate(newTop);
 }
 shown=true;top=newTop;
 mask.fillScreen(0);mask.setTextWrap(false);mask.setTextColor(1);
 int scale=opt.seconds?3:5;
 int width=strlen(hm)*6*scale-scale+(ampm[0]?30:0);
 int x=(208-width)/2,y=(date[0]?44:64)/2-7*scale/2;
 // Include the one-pixel outline on every edge of a changed character.
 if(digitsOnly)for(int k=0;hm[k];k++)if(hm[k]!=previous[k]){
  int left=x+k*6*scale;
  for(int r=(y-1)/8;r<=(y+7*scale)/8;r++)
   for(int c=(left-1)/8;c<=(left+5*scale)/8;c++)
    cacheTile[(top/8+r)*40+7+c]=0;
 }
 strcpy(previous,key);
 mask.setCursor(x,y);mask.setTextSize(scale);mask.print(hm);
 if(ampm[0]){mask.setTextSize(2);mask.setCursor(x+width-23,y+7*scale-14);mask.print(ampm);}
 if(date[0]){mask.setTextSize(2);mask.setCursor((208-int(strlen(date))*12)/2,46);mask.print(date);}
}
void paint(int i){
 if(!shown)return;
 int x=i%40*8-56,y=i/40*8-top;
 if(x<0||x>=208||y<0||y>=64)return;
 auto pix=tile.getBuffer();
 for(int j=0;j<64;j++){
  int a=x+j%8,b=y+j/8;
  if(mask.getPixel(a,b))pix[j]=b>=46&&opt.date?mint:0xffdf;
  else if(mask.getPixel(a-1,b)||mask.getPixel(a+1,b)||mask.getPixel(a,b+1)||mask.getPixel(a,b-1))pix[j]=bg;
  else if(opt.shade&&((a>=5&&a<203)||(b>=5&&b<59)))pix[j]=((pix[j]&0xe79c)>>2)+0x0042;
 }
}
}
