#pragma once
// Ten touch pages. Dates are one-based to match the map.
int bookPage=0;
const char* const advances[]={"Crop rotation","The wheel","Insurance","Cartography","Lunch boxes","Recycling","The weekend","Pointy sticks","Claims adjusters","Deductibles","Fine print","Extended warranty","Sailing"};
const char* const punchlines[]={
 "They turned the turnips. Better yields.",
 "Loggers immediately invented traffic.",
 "Disasters now require two signatures.",
 "Fewer heroes march into the same swamp.",
 "Half the rations survived the meeting.",
 "Yesterday's spear is today's shovel.",
 "Naps finally count as public policy.",
 "The blunt end is now clearly marked.",
 "Dragon damage? An act of God. Denied.",
 "You pay first. We applaud from here.",
 "Fire excluded on days ending in Y.",
 "We have been trying to reach your hut."
};
const char* const monsters[]={"Bog troll","Cave goblins","Tax dragon","Angry geese","Old ruins"};
const char* const visitorTales[]={"Waiting for a visiting story.","They named a turnip mayor.","They chased a monster out of town.","They rebuilt after disaster.","Their guild excludes dragons.","A legend walks among them.","They sell extended hut warranties.","Their sailors charted the coast."};
int visitorIndex=0;
#include "lineage_ui.h"
String eventLine(const Note &e){
 const char* base[]={"Settlement founded","Shelter built","Born","Died","Food running low","Food restored","Met world","Learned from"};
 if(e.kind<8){
  if(e.kind==Birth||e.kind==Death)return String(base[e.kind])+" "+personById(e.id);
  return String(base[e.kind])+(e.id?" #"+String(e.id,e.kind>=Contact?HEX:DEC):String(""));
 }
 if(e.kind==Discovery)return "New: "+String(advances[e.id%13]);
 if(e.kind==QuakeEvent)return "Quake toppled the pantry";
 if(e.kind==ForestFire)return "Wildfire burned timber";
 if(e.kind==Blizzard)return "Blizzard exhausted the village";
 if(e.kind==Hero||e.kind==Legend)return String(e.kind==Hero?"Hero: ":"Legend: ")+personById(e.id);
 if(e.kind==Visitor)return "Tale from #"+String(e.id,HEX);
 if(e.kind==Premium)return "Premium paid: "+String(e.id)+" food";
 if(e.kind>=Flood&&e.kind<=WarrantyCall){
  const char* news[]={"Flood soaked the grain","Drought spoiled the crops","Village fever","Act of God. Claim denied.","Premiums due","A call about your hut warranty"};
  return news[e.kind-Flood];
 }
 if(e.kind==CustomFound)return "Custom: "+String(customs[e.id%6]);
 if(e.kind==Farewell)return "Farewell, "+personById(e.id);
 if(e.kind==Mentored)return "Elder taught "+personById(e.id);
 if(e.kind==Crisis)return "Midlife crisis: "+personById(e.id);
 if(e.kind==Payout)return "Life insurance paid 6 food";
 if(e.kind>=Launch){
  const char* news[]={"Set sail for the open sea","Catch of the day: +24 food","Salvaged a wreck: +20 wood","Caught a boot. Wrong size."};
  return news[e.kind-Launch];
 }
 if(e.kind>=Ruins)return String(e.kind==Ruins?"Exploring ruins":e.kind==Relic?"Recovered a relic":"Lost in ruins");
 String name=personById(e.id);
 return name.substring(0,name.indexOf(' '))+(e.kind<Victory0?" hunts ":e.kind<Retreat0?" beat ":" fled ")+monsters[(e.kind-Depart0)%4];
}
constexpr int indexPage=14;
constexpr int topics[]={0,10,11,12,4,13,1,2,3,7,8,9};
void drawBook(){
 if(bookPage>=indexPage){
  const char* items[]={"Recent","Families","Census","Memorials","Tales","Customs","Traits","Discoveries","Expeditions","The guild","Visitors","Harbor"};
  label(9,31,"World journal",mint);
  label(250,35,bookPage==indexPage?"1 / 2":"2 / 2",grey,1);
  for(int i=0;i<6;i++)menuButton(6+157*(i%2),53+41*(i/2),151,items[i+6*(bookPage-indexPage)]);
  menuButton(6,177,308,bookPage==indexPage?"More topics":"Back to families");
  return;
 }
 const char* titles[]={"Chronicle","World traits","Discoveries","Expeditions","Tales I","Tales II","Tales III","The guild","Visitors","Harbor","Families","Census","Memorials","Customs"};
 label(9,31,titles[bookPage],mint);
 label(271,35,String(bookPage+1)+" / 14",grey,1);
 if(bookPage>=10)drawLineage();
 else if(bookPage==1){
  const char* traits[]={"Soil quality","Forest yield","Ingenuity","Curiosity","Resilience","Courage","Luck","Work ethic","Fertility","Climate","Aggression"};
  label(10,56,epithet(w.seed),white);
  for(int i=0;i<11;i++){
   int x=10+(i/6)*155,y=76+16*(i%6),b=w.temperament(i);
   label(x,y,traits[i],grey,1);
   label(x+105,y,String(b>0?"+":"")+String(b),b<0?0xfba6:mint,1);
   st.fillRect(x,y+12,130,3,blue);st.fillRect(x+65+(b<0?b*12:0),y+12,abs(b)*12+1,3,b<0?0xfba6:mint);
  }
 }else if(bookPage==2||bookPage==7){
  for(unsigned j=0;j<(bookPage==7?4u:8u);j++){
   unsigned i=j+(bookPage==7?8:0);
   int x=10+155*(i%2),y=55+20*(j/2);
   label(x,y,w.known(i)?advances[i]:"Undiscovered",w.known(i)?mint:grey,1);
  }
  label(10,139,"Tap a discovery to read its story",grey,1);
  label(10,157,String(w.inventions())+" of 13 learned",white,1);
  if(bookPage==7)label(10,106,"Insurance unlocks this branch in order.",grey,1);
 }else if(bookPage==9){
  label(10,58,w.known(12)?"Sailing":"Undiscovered",white);
  if(w.known(12)){
   label(10,82,"They invented sailing. Then seasickness.",0xff92,1);
   label(10,102,"Voyages: "+String(w.voyages),mint,1);
   label(10,122,w.landfall?"Days to landfall: "+String(w.landfall-w.day()):String("At anchor"),white,1);
   label(10,145,"6 wood per launch. Fish, wrecks or old boots.",grey,1);
  }else label(10,90,"One day we may venture beyond the beach.",grey,1);
 }else if(bookPage==8){
  if(!w.met)label(10,80,"Enable BLE near a second Genesis world.",grey,1);
  else{
   int i=visitorIndex%w.met;
   const char* village[]={"Alderbay","Rillhaven","Westmere","Oakhollow","Foxreach","Greywater","Highfern","Dawnmarsh"};
   label(10,55,village[w.peers[i]%8],white);
   label(10,78,"#"+String(w.peers[i],HEX)+"   "+String(i+1)+" / "+String(w.met),grey,1);
   label(10,97,visitorTales[w.story[i]],0xff92,1);
   label(10,117,w.gift[i]?"Taught us: "+String(advances[w.gift[i]-1]):String("No invention shared yet"),mint,1);
   label(10,150,"Tap here for the next visitor",grey,1);
  }
 }else if(bookPage==3){
  label(10,56,String(w.age.trips)+" sent / "+String(w.age.wins)+" won",white);
  label(10,83,w.age.leader?personById(w.age.leader)+(w.age.quarry==4?" explores ":" hunts ")+monsters[w.age.quarry]:String("No expedition away"),mint,1);
  if(w.age.leader)label(10,98,"Returns in "+String(w.age.due-w.day())+" days",grey,1);
  label(10,116,w.age.hero?String(w.age.heroWins>=3?"Legend: ":"Hero: ")+personById(w.age.hero):String("No hero yet"),0xff92);
  label(10,142,"Hero wins "+String(w.age.heroWins)+"   Disasters "+String(w.age.storms),grey,1);
  label(10,158,"Only local monsters and ruins. No PvP.",grey,1);
 }else{
  bool special=bookPage>=4;
  unsigned offset=special?(bookPage-4)*8:0;
  uint32_t n=special?w.age.entries:w.events;
  if(n<=offset)label(10,84,"Nothing recorded here yet.",grey,1);
  for(unsigned i=0;i<8&&offset+i<n;i++){
   auto &e=special?w.age.records[(n-1-offset-i)%24]:w.journal[(n-1-i)%12];
   int y=54+15*i;
   label(9,y,"Y"+String(e.day/360+1)+" D"+String(e.day%360+1),grey,1);
   label(94,y,eventLine(e).substring(0,37),e.kind>=Discovery?mint:white,1);
  }
 }
 menuButton(6,177,94,"Prev");menuButton(107,177,106,"Index");menuButton(220,177,94,"Next");
}
int storyChoice=-1;
void chronicle(){
 drawBook();
 if((bookPage==2||bookPage==7)&&storyChoice>=0&&w.known(storyChoice)){
  st.fillRect(0,132,320,43,bg);
  label(10,135,punchlines[storyChoice],0xff92,1);
  const char* effects[]={"Occasional bonus food","Occasional bonus wood","Smaller losses. Costs 2 food/hut in good years.","Better expedition odds","Lower food cost","Lower timber cost","Recover energy faster","Better expedition odds","Reduces disaster losses","Reduces disaster losses again","Extra wildfire protection","Victories uncover new ideas"};
  label(10,154,effects[storyChoice],mint,1);
 }
}
void turnBook(Point p){
 if(bookPage>=indexPage){
  if(p.y>=177){bookPage=bookPage==indexPage?indexPage+1:indexPage;return;}
  if(p.y>=53&&p.y<176&&(p.y-53)%41<36){
   bookPage=topics[6*(bookPage-indexPage)+2*((p.y-53)/41)+(p.x>=160)];
   storyChoice=customChoice=-1;stoneOffset=selectedHouse=0;
  }
  return;
 }
 if(p.y>=175){
  bookPage=p.x<104?(bookPage+13)%14:p.x<216?indexPage:(bookPage+1)%14;
  storyChoice=customChoice=-1;stoneOffset=selectedHouse=0;
 }else if(bookPage==10&&p.y>=48)selectedHouse=(selectedHouse+11+(p.x<160?11:1))%12+1;
 else if(bookPage==12&&w.registry.total&&p.y>=48){
  unsigned n=w.registry.total<World::stones?w.registry.total:unsigned(World::stones);
  stoneOffset=(stoneOffset+(p.x<160?n-1:1))%n;
 }else if(bookPage==13&&p.y>=50&&p.y<128){
  customChoice=2*((p.y-50)/26)+(p.x>=160);
 }else if(bookPage==8&&w.met)visitorIndex=(visitorIndex+1)%w.met;
 else if(bookPage==7&&p.y>=50&&p.y<90)storyChoice=8+2*((p.y-50)/20)+(p.x>=160);
 else if(bookPage==2&&p.y>=50&&p.y<130)storyChoice=2*((p.y-50)/20)+(p.x>=160);
}
