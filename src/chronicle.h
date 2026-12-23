#pragma once
// Six touch pages. Dates are one-based to match the map.
int bookPage=0;
const char* const advances[]={"Crop rotation","The wheel","Insurance","Cartography","Lunch boxes","Recycling","The weekend","Pointy sticks"};
const char* const punchlines[]={
 "They turned the turnips. Better yields.",
 "Loggers immediately invented traffic.",
 "Disasters now require two signatures.",
 "Fewer heroes march into the same swamp.",
 "Half the rations survived the meeting.",
 "Yesterday's spear is today's shovel.",
 "Naps finally count as public policy.",
 "The blunt end is now clearly marked."
};
const char* const monsters[]={"Bog troll","Cave goblins","Tax dragon","Angry geese"};
String eventLine(const Note &e){
 const char* base[]={"Settlement founded","Shelter built","Born","Died","Food running low","Food restored","Met world","Learned from"};
 if(e.kind<8){
  if(e.kind==Birth||e.kind==Death)return String(base[e.kind])+" "+personById(e.id);
  return String(base[e.kind])+(e.id?" #"+String(e.id,e.kind>=Contact?HEX:DEC):String(""));
 }
 if(e.kind==Discovery)return "New: "+String(advances[e.id%8]);
 if(e.kind==QuakeEvent)return "Quake toppled the pantry";
 if(e.kind==ForestFire)return "Wildfire burned timber";
 if(e.kind==Blizzard)return "Blizzard exhausted the village";
 if(e.kind==Hero||e.kind==Legend)return String(e.kind==Hero?"Hero: ":"Legend: ")+personById(e.id);
 String name=personById(e.id);
 return name.substring(0,name.indexOf(' '))+(e.kind<Victory0?" hunts ":e.kind<Retreat0?" beat ":" fled ")+monsters[(e.kind-Depart0)%4];
}
void drawBook(){
 const char* titles[]={"Chronicle","World traits","Discoveries","Expeditions","Tales I","Tales II","Tales III"};
 label(9,31,titles[bookPage],mint);
 label(271,35,String(bookPage+1)+" / 7",grey,1);
 if(bookPage==1){
  const char* traits[]={"Soil quality","Forest yield","Ingenuity","Curiosity","Resilience","Courage","Luck","Work ethic"};
  label(10,56,epithet(w.seed),white);
  for(int i=0;i<8;i++){
   int x=10+(i/4)*155,y=85+22*(i%4),b=w.temperament(i);
   label(x,y,traits[i],grey,1);
   label(x+105,y,String(b>0?"+":"")+String(b),b<0?0xfba6:mint,1);
   st.fillRect(x,y+12,130,3,blue);st.fillRect(x+65+(b<0?b*12:0),y+12,abs(b)*12+1,3,b<0?0xfba6:mint);
  }
 }else if(bookPage==2){
  for(unsigned i=0;i<8;i++){
   int x=10+155*(i%2),y=55+20*(i/2);
   label(x,y,w.known(i)?advances[i]:"Undiscovered",w.known(i)?mint:grey,1);
  }
  label(10,139,"Tap a discovery to read its story",grey,1);
  label(10,157,String(w.inventions())+" of 8 learned",white,1);
 }else if(bookPage==3){
  label(10,56,String(w.age.trips)+" sent / "+String(w.age.wins)+" won",white);
  label(10,83,w.age.leader?personById(w.age.leader)+" hunts "+monsters[w.age.quarry]:String("No expedition away"),mint,1);
  if(w.age.leader)label(10,98,"Returns in "+String(w.age.due-w.day())+" days",grey,1);
  label(10,116,w.age.hero?String(w.age.heroWins>=3?"Legend: ":"Hero: ")+personById(w.age.hero):String("No hero yet"),0xff92);
  label(10,142,"Hero wins "+String(w.age.heroWins)+"   Disasters "+String(w.age.storms),grey,1);
  label(10,158,"Expeditions only target local monsters.",grey,1);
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
 menuButton(6,177,94,"Prev");menuButton(107,177,106,"Traits");menuButton(220,177,94,"Next");
}
int storyChoice=-1;
void chronicle(){
 drawBook();
 if(bookPage==2&&storyChoice>=0&&w.known(storyChoice)){
  st.fillRect(0,132,320,43,bg);
  label(10,135,punchlines[storyChoice],0xff92,1);
  const char* effects[]={"Occasional bonus food","Occasional bonus wood","Smaller disaster losses","Better expedition odds","Lower food cost","Lower timber cost","Recover energy faster","Better expedition odds"};
  label(10,154,effects[storyChoice],mint,1);
 }
}
void turnBook(Point p){
 if(p.y>=175){
  bookPage=p.x<104?(bookPage+6)%7:p.x<216?1:(bookPage+1)%7;storyChoice=-1;
 }else if(bookPage==2&&p.y>=50&&p.y<130)storyChoice=2*((p.y-50)/20)+(p.x>=160);
}
