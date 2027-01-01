#pragma once
namespace care {
enum Page {Menu=21,Choice,Help,Harm,Scenes,Journal,Reset,NewTown,Factory,ClockPage,Museum,Result};
String note;
bool activePage(){return screen>=Menu&&screen<=Result;}
void buttons(int y,const char* a,const char* b){
 menuButton(6,y,151,a);menuButton(163,y,151,b);
}
int shelf=0;
const char* const items[]={"Brass key","Bottled map","Unbroken sword","Old cookbook","Strange egg","Time capsule"};
const char* const hints[]={"A chest bears the same maker's mark.","A second chart shows a lost quay.","Its blade has never been tested.","A flour stain hides one ingredient.","Something inside taps back.","The seal carries the town crest."};
const char* const answers[]={"The chest held an expired warranty.","The old ferry landing was rediscovered.","It broke on the first swing.","A forgotten winter bread lives again.","A very small goose demanded a vote.","The warning read: Do not elect produce."};
String stamp(unsigned d){return "Y"+String(1+d/360)+" D"+String(1+d%360);}
void cabinet(){
 label(10,32,items[shelf],mint);label(262,37,String(shelf+1)+" / 6",grey,1);
 const auto &f=journey.finds[shelf];
 if(!f.found)label(10,93,"Still out there somewhere.",grey,1);
 else{
  label(10,64,stamp(f.found-1)+"   Found by "+(f.finder?personById(f.finder):String("unknown")),white,1);
  unsigned age=w.day()+1-f.found;
  label(10,86,age>=2880?hints[shelf]:"Awaiting the first clue...",grey,1);
  if(f.solved){
   label(10,110,stamp(f.solved-1)+"   Solved by "+personById(f.solver),mint,1);
   label(10,131,answers[shelf],0xffce,1);
  }else label(10,120,"Unsolved. The next generation may know.",mint,1);
 }
 menuButton(5,168,95,"Prev");menuButton(110,168,100,"Back");menuButton(220,168,95,"Next");
}
void clockFace(){
 using namespace desk;
 const char* levels[]={"Off","50%","25%","10%"};
 label(8,30,"Desk clock",mint);
 label(142,35,failed?"Save failed":time(nullptr)>1700000000?"Night 10 PM - 7 AM":"Needs Wi-Fi time sync",failed?0xfba6:grey,1);
 String names[]={String("Mode: ")+modes[draft.mode],zones[draft.zone].name,draft.hours?"24 hour":"12 hour",draft.date?"Date on":"Date off",draft.seconds?"Seconds on":"Seconds off",positions[draft.pos],draft.shade?"Shaded":"Clear",String("Dim: ")+levels[draft.dim]};
#ifdef GEN_WIDE
 names[7]="Fixed light";
#endif
 for(int i=0;i<8;i++)panel::tileButton(3+i%2*158,50+i/2*33,156,32,names[i],false,names[i].length()>12?1:2);
 panel::tileButton(3,183,156,32,"Cancel");panel::tileButton(161,183,156,32,"Save",true);
}
void changeClock(Point q){
 using namespace desk;
 if(q.y<50)return;
 if(q.y>=183){
  if(q.x<160){screen=3;return;}
  failed=!havePrefs||prefs.putBytes("clock10",&draft,sizeof draft)!=sizeof draft;
  if(!failed){opt=draft;zone();screen=0;shown=false;peeking=false;wake();}
  return;
 }
 switch(2*((q.y-50)/33)+(q.x>=160)){
  case 0:draft.mode=(draft.mode+1)%5;break;
  case 1:draft.zone=(draft.zone+1)%zoneCount;break;
  case 2:draft.hours^=1;break;
  case 3:draft.date^=1;break;
  case 4:draft.seconds^=1;break;
  case 5:draft.pos=(draft.pos+1)%3;break;
  case 6:draft.shade^=1;break;
#ifndef GEN_WIDE
  case 7:draft.dim=(draft.dim+1)%4;break;
#endif
 }
}
void draw(){
 unsigned left=journey.wait(w.day());
 switch(screen){
 case Museum:cabinet();break;
 case ClockPage:clockFace();break;
 case Menu:
  label(10,31,"Keeper",mint);label(140,36,beyond::regions[journey.terrain],grey,1);
  buttons(56,"Intervene","Artifacts");
  buttons(99,"Sightings","Journal");buttons(142,"Back","Reset...");
  label(12,193,"Help "+String(journey.assists)+"    Adversity "+String(journey.setbacks)+"    Visits "+String(journey.visits),grey,1);
  break;
 case Choice:
  label(10,33,"Intervention",mint);
  label(10,65,"One small event per 360 simulated days.",grey,1);
  label(10,83,"The outcome depends on local conditions.",grey,1);
  if(!canWrite||!saveOK||!w.count())label(10,118,"Needs a saved, living world",white,1);
  else if(left)label(10,120,"Ready in "+String(left)+" days",white);
  else buttons(110,"Assistance","Adversity");
  menuButton(6,165,308,"Observe / Back");break;
 case Help:case Harm:
  label(10,36,screen==Help?"Offer assistance?":"Bring adversity?",mint);
  label(10,74,screen==Help?"A little food, care or inspiration.":"A minor loss or an inconvenient surprise.",white,1);
  label(10,100,"Both choices start the same 360-day wait.",grey,1);
  buttons(164,"Cancel","Confirm");break;
 case Result:
  label(10,42,"Keeper journal",mint);label(10,84,note,white,1);
  label(10,111,saveOK?"Event saved.":"Save failed. Check storage.",grey,1);
  menuButton(6,164,308,"Back");break;
 case Journal:
  label(10,31,"Recent events",mint);
  for(int i=0;i<6;i++)if(journey.recent[i]){
   uint32_t d=journey.days[i];
   label(8,55+18*i,"Y"+String(1+d/360)+" D"+String(1+d%360)+" "+beyond::stories[journey.recent[i]],white,1);
  }
  if(!journey.recent[0])label(10,75,"The trail is quiet.",grey,1);
  menuButton(6,174,308,"Back");break;
 case Scenes:
  label(10,30,"Sightings",mint);
  label(10,55,"Local only. No radio IDs are saved.",grey,1);
  label(10,70,cfg.ssid[0]?"Wi-Fi scans only while disconnected.":"Offline scans use Wi-Fi without joining.",grey,1);
  menuButton(6,85,308,scenery::enabled?"Effects: On":"Effects: Off");
  if(!cfg.ssid[0])menuButton(6,127,308,scenery::standalone?"Offline Wi-Fi: On":"Offline Wi-Fi: Off");
  else label(10,140,"Wi-Fi Off and BLE Off are respected.",grey,1);
  menuButton(6,170,308,"Back");break;
 case Reset:
  label(10,30,"Reset options",0xfba6);
  label(10,54,"New town keeps settings. Full clears them.",grey,1);
  menuButton(6,72,308,"New civilization");
  menuButton(6,117,308,"Full factory reset");
  menuButton(6,165,308,"Cancel");break;
 case NewTown:case Factory:
  label(10,29,screen==Factory?"Full factory reset?":"Replace this town?",0xfba6);
  label(10,58,worldName+"  Y"+String(1+w.day()/360)+"  Pop "+String(w.count()),white,1);
  label(10,76,mounted?"Erases town saves and local town journals.":"FLASH only. Absent SD card stays unchanged.",white,1);
  label(10,92,screen==Factory?"Also clears settings and flash fallback.":"Keeps settings. Assigns a new world ID.",white,1);
  label(10,109,"Archives last public report if connected.",grey,1);
  label(10,128,"Hold BOOT 3s, release to confirm.",mint,1);
  menuButton(6,165,308,"Cancel");break;
 }
}
void tapHere(Point q){
 int y=q.y;bool right=q.x>=160;
 switch(screen){
 case Menu:
  if(y>=56&&y<92)screen=right?Museum:Choice;
  if(y>=99&&y<135)screen=right?Journal:Scenes;
  if(y>=142&&y<178)screen=right?int(Reset):3;
  break;
 case ClockPage:changeClock(q);break;
 case Museum:
  if(y>=168&&y<=204){if(q.x>=105&&q.x<215)screen=Menu;else shelf=(shelf+(q.x<105?5:1))%6;}
  break;
 case Choice:
  if(y>=165)screen=Menu;
  if(y>=110&&y<146&&saveOK&&canWrite&&w.count()&&!journey.wait(w.day()))screen=right?Harm:Help;
  break;
 case Help:case Harm:
  if(y>=164&&y<200){
   if(!right){screen=Choice;break;}
   if(!saveOK||!canWrite||!beyond::intervene(w,journey,screen==Help,esp_random())){screen=Choice;break;}
   checkpoint();note=beyond::stories[journey.lastEffect];screen=Result;
  }break;
 case Result:case Journal:if(y>=164)screen=Menu;break;
 case Scenes:
  if(y>=170)screen=Menu;
  if(y>=85&&y<121&&havePrefs&&prefs.putBool("scenery",!scenery::enabled))scenery::enabled=!scenery::enabled;
  if(!cfg.ssid[0]&&y>=127&&y<163&&havePrefs&&prefs.putBool("roam",!scenery::standalone))scenery::standalone=!scenery::standalone;
  if(!cfg.ssid[0]&&(!scenery::enabled||!scenery::standalone)&&!scenery::scanning)WiFi.mode(WIFI_OFF);
  break;
 case Reset:
  if(y>=165)screen=Menu;
  if(y>=72&&y<108)screen=NewTown;
  if(y>=117&&y<153)screen=Factory;
  break;
 case NewTown:case Factory:if(y>=165)screen=Menu;break;
 }
}
}
