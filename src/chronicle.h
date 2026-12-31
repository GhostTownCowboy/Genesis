#pragma once
// Journal dates are one-based to match the map.
int bookPage=0;
int branch7=0,storyChoice=-1;
const char* const monsters[]={"Bog troll","Cave goblins","Tax dragon","Angry geese","Old ruins"};
const char* const visitorTales[]={"Waiting for a visiting story.","They named a turnip mayor.","They chased a monster out of town.","They rebuilt after disaster.","Their guild excludes dragons.","A legend walks among them.","They sell extended hut warranties.","Their sailors charted the coast."};
int visitorIndex=0;
#include "lineage_ui.h"
const char* const governments[]={"Elders","Chieftain","Council","Republic"};
const char* const policies[]={"Food relief","Town watch","Open books","Festivals"};
String eventLine(const Note &e){
 if(e.kind==CouncilNews||e.kind==Elected)return String(e.kind==Elected?"Elected ":"Appointed ")+personById(e.id);
 if(e.kind==Succession)return "Lost leader "+personById(e.id);
 if(e.kind==Theft)return "Stolen: "+String(e.id)+" wood";
 if(e.kind==Scandal)return "Audit found a missing castle";
 if(e.kind==Protest)return "Protest delayed research";
 if(e.kind==Festival)return "A feast united the town";
 if(e.kind==Relief)return "Timber traded for food";
 const char* base[]={"Settlement founded","Shelter built","Born","Died","Food running low","Food restored","Met world","Learned from"};
 if(e.kind<8){
  if(e.kind==Birth||e.kind==Death)return String(base[e.kind])+" "+personById(e.id);
  return String(base[e.kind])+(e.id?" #"+String(e.id,e.kind>=Contact?HEX:DEC):String(""));
 }
 if(e.kind==Discovery)return "New: "+String(advances[e.id%100]);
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
 if(e.kind==Advance)return "New era: "+String(eras7[e.id%5]);
 if(e.kind==Construct)return "Built: "+String(sites7[e.id%11]);
 if(e.kind==Payout)return "Life insurance paid 6 food";
 if(e.kind>=Launch){
  const char* news[]={"Set sail for the open sea","Catch of the day: fresh fish","Salvaged a wreck: +20 wood","Caught a boot. Wrong size."};
  return news[e.kind-Launch];
 }
 if(e.kind>=Ruins)return String(e.kind==Ruins?"Exploring ruins":e.kind==Relic?"Recovered a relic":"Lost in ruins");
 String name=personById(e.id);
 return name.substring(0,name.indexOf(' '))+(e.kind<Victory0?" hunts ":e.kind<Retreat0?" beat ":" fled ")+monsters[(e.kind-Depart0)%4];
}
constexpr int indexPage=14;
constexpr int topics[]={0,10,11,12,4,13,1,2,3,7,8,9};
#include "works.h"
constexpr int worksPage=21;
unsigned workSlot=0;
void drawWorks(){
 works::Plan plan(w);
 unsigned id=plan.id(workSlot);
 const auto &item=works::catalog[id];
 const auto &gate=works::gates[workSlot];
 bool done=plan.done(workSlot);
 label(10,31,"Great Works",mint);
 label(188,36,String(plan.total())+"/8 built   "+String(workSlot+1)+" of 8",grey,1);
 refresh::rect(9,57,60,60,blue);
 for(int i=0;i<64;i++)if(item.art[i]!='0')
  refresh::rect(15+i%8*6,63+i/8*6,6,6,done?(item.art[i]=='2'?0xff92:mint):(item.art[i]=='2'?grey:0x5330));
 label(80,58,item.name,done?0xff92:white);
 const char *mark="  OK";
 label(80,82,plan.kingdom?"Kingdom years  "+String(plan.years>gate.years?gate.years:plan.years)+"/"+String(gate.years)+(plan.years>=gate.years?mark:""):String("Reach Kingdom first"),plan.years>=gate.years?mint:grey,1);
 label(80,96,"Discoveries    "+String(plan.ideas>gate.ideas?gate.ideas:plan.ideas)+"/"+String(gate.ideas)+(plan.ideas>=gate.ideas?mark:""),plan.ideas>=gate.ideas?mint:grey,1);
 label(80,110,String(fields7[item.field])+"  "+String(plan.levels[id]>item.level?item.level:plan.levels[id])+"/"+String(item.level)+(plan.levels[id]>=item.level?mark:""),plan.levels[id]>=item.level?mint:grey,1);
 label(10,132,done?item.tale:"Opens automatically when all three goals are met.",done?0xff92:grey,1);
 for(int i=0;i<8;i++){
  int x=10+i*38;
  refresh::rect(x,153,33,7,plan.done(i)?mint:blue);
  if(unsigned(i)==workSlot)refresh::rect(x,164,33,2,0xff92);
 }
 menuButton(6,177,94,"Prev");menuButton(107,177,106,"Town");menuButton(220,177,94,"Next");
}
void drawBook(){
 if(bookPage==worksPage){drawWorks();return;}
 if(bookPage==18){
  auto &c=w.civic;
  label(9,31,governments[c.regime],mint);label(167,35,policies[c.policy],0xff92,1);
  label(10,54,c.leader?"Leader  "+personById(c.leader)+"    Y"+String(c.since/360+1):String("Awaiting a leader"),white,1);
  const char* titles[]={"Happiness","Trust","Faith","Crime","Corruption"};
  int values[]={c.happiness,c.trust,c.faith,c.crime,c.corruption};
  for(int j=0;j<5;j++){
   int y=71+j*13;label(10,y,titles[j],grey,1);refresh::rect(95,y,174,7,blue);
   refresh::rect(95,y,values[j]*174/100,7,j<3?mint:0xfba6);label(282,y,String(values[j]),white,1);
  }
  label(10,141,"Votes "+String(c.elections)+"  Thefts "+String(c.thefts)+"  Protests "+String(c.protests),grey,1);
  if(c.last)label(10,157,eventLine({c.lastDay,c.subject,uint8_t(CouncilNews+c.last-1)}).substring(0,48),0xff92,1);
  menuButton(6,177,94,"Index");menuButton(107,177,106,"Town");menuButton(220,177,94,"Legend");return;
 }
 if(bookPage==19||bookPage==20){
  if(bookPage==19){
   label(10,31,"Map legend",mint);label(200,34,"Tap icon   "+String(legendPage+1)+"/5",grey,1);
   for(int j=0;j<6;j++){
    int id=legendPage*6+j,x=10+155*(j%2),y=56+40*(j/2);
    icon8(id,x,y,4);label(x+39,y+12,mapNames[id],white,1);
   }
   menuButton(6,177,94,"Index");menuButton(107,177,106,"Inspect");menuButton(220,177,94,"Next");
  }else{
   icon8(inspected,12,45,8);label(90,57,mapNames[inspected],mint);
   label(90,83,"Map legend",grey,1);label(10,129,mapHints[inspected],white,1);
   menuButton(6,177,94,"Index");menuButton(107,177,106,"Inspect");menuButton(220,177,94,"Legend");
  }
  return;
 }
 if(bookPage==16||bookPage==17){
  label(9,30,eras7[w.tech.era],mint);
  label(164,36,String(w.count())+"/"+String(w.capacity())+" people",white,1);
  if(bookPage==16){
   label(10,57,"Buildings  /  "+String(w.huts)+" homes",white,1);
   for(int i=0;i<11;i++)label(10+i%3*102,76+16*(i/3),sites7[i],w.built(i)?mint:grey,1);
   refresh::rect(10,133,298,19,blue);
   label(18,139,"Great Works   "+String(works::Plan(w).total())+"/8 built                    >",mint,1);
   label(10,158,"Learned "+String(w.inventions())+"/100    Research "+String(w.tech.points*100/w.cost())+"%",0xff92,1);
   refresh::rect(10,169,298,5,blue);refresh::rect(10,169,298*w.tech.points/w.cost(),5,mint);
  }else{
   int roles[14]={};for(int i=0;i<limit;i++)if(w.people[i].health)roles[w.tech.craft[i]]++;
   for(int i=0;i<14;i++){
    int x=10+(i/7)*155,y=56+16*(i%7);
    label(x,y,i?roles7[i-1]:"Untrained",grey,1);label(x+100,y,String(roles[i]),mint,1);
   }
  }
  menuButton(6,177,94,"Index");menuButton(107,177,106,bookPage==16?"Trades":"Town");menuButton(220,177,94,"Ideas");return;
 }
 if(bookPage==2){
  label(10,31,fields7[branch7],mint);
  label(177,36,String(w.fieldLevel(branch7))+"/10    "+String(w.inventions())+"/100 total",grey,1);
  for(int j=0;j<10;j++){
   int i=order7[branch7*10+j],x=10+j%2*155,y=56+18*(j/2);
   label(x,y,w.known(i)?advances[i]:w.eligible(i)?"Researchable":"Locked",i==storyChoice?0xff92:w.known(i)?mint:grey,1);
  }
  label(10,151,storyChoice>=0?stories7[storyChoice]:"Tap a discovery for its story. Title opens town.",0xff92,1);
  menuButton(6,177,94,"< Field");menuButton(107,177,106,"Index");menuButton(220,177,94,"Field >");return;
 }
 if(bookPage>=indexPage){
  const char* items[]={"Recent","Families","Census","Memorials","Tales","Customs","Traits","Discoveries","Expeditions","The guild","Visitors","Harbor"};
  label(9,31,"World journal",mint);label(182,35,"Town >",0xff92,1);
  label(250,35,bookPage==indexPage?"1 / 2":"2 / 2",grey,1);
  for(int i=0;i<6;i++)menuButton(6+157*(i%2),53+41*(i/2),151,items[i+6*(bookPage-indexPage)]);
  menuButton(6,177,94,"Society");menuButton(107,177,106,bookPage==indexPage?"More":"Back");menuButton(220,177,94,"Legend");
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
   refresh::rect(x,y+12,130,3,blue);refresh::rect(x+65+(b<0?b*12:0),y+12,abs(b)*12+1,3,b<0?0xfba6:mint);
  }
 }else if(bookPage==7){
  for(unsigned j=0;j<4;j++){
   unsigned i=j+8;
   int x=10+155*(i%2),y=55+20*(j/2);
   label(x,y,w.known(i)?advances[i]:"Undiscovered",w.known(i)?mint:grey,1);
  }
  label(10,139,"Tap a discovery to read its story",grey,1);
  label(10,157,String(w.inventions())+" of 100 learned",white,1);
  label(10,106,"Insurance unlocks this branch in order.",grey,1);
 }else if(bookPage==9){
  label(10,58,w.known(12)?"Sailing":"Undiscovered",white);
  if(w.known(12)){
   label(10,82,"They invented sailing. Then seasickness.",0xff92,1);
   label(10,102,"Voyages: "+String(w.voyages),mint,1);
   label(10,122,w.landfall?"Days to landfall: "+String(w.landfall-w.day()):String("At anchor"),white,1);
   label(10,145,"6 wood per launch. Fish, wrecks or old boots.",grey,1);
  }else label(10,90,"One day we may venture beyond the beach.",grey,1);
 }else if(bookPage==8){
  if(!w.met){
   label(10,65,"No visitors yet",white);
   label(10,96,"Keep both worlds nearby with BLE enabled.",grey,1);
  }
  label(10,134,radioSummary(),mint,1);
  if(w.met){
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

void chronicle(){
 drawBook();
 if(bookPage==7&&storyChoice>=8&&storyChoice<12&&w.known(storyChoice)){
  refresh::rect(0,132,320,43,bg);
  label(10,135,stories7[storyChoice],0xff92,1);
  const char* effects[]={"Occasional bonus food","Occasional bonus wood","Smaller losses. Costs 2 food/hut in good years.","Better expedition odds","Lower food cost","Lower timber cost","Recover energy faster","Better expedition odds","Reduces disaster losses","Reduces disaster losses again","Extra wildfire protection","Victories help fund research"};
  label(10,154,effects[storyChoice],mint,1);
 }
}
void turnBook(Point p){
 if(bookPage==worksPage){
  if(p.y>=175){
   if(p.x>=104&&p.x<216)bookPage=16;
   else workSlot=(workSlot+(p.x<104?7:1))%8;
  }else if(p.y>=145&&p.x>=10&&p.x<314)workSlot=(p.x-10)/38;
  return;
 }
 if(bookPage==16&&p.y>=130&&p.y<156){
  workSlot=works::Plan(w).next();bookPage=worksPage;return;
 }
 if(bookPage==18){if(p.y>=175)bookPage=p.x<104?indexPage:p.x<216?16:19;return;}
 if(bookPage==19||bookPage==20){
  if(p.y>=175){
   if(p.x<104)bookPage=indexPage;
   else if(p.x<216)inspectMode=true;
   else if(bookPage==19)legendPage=(legendPage+1)%5;
   else {legendPage=inspected/6;bookPage=19;}
  }else if(bookPage==19&&p.y>=53&&p.y<173){inspected=legendPage*6+(p.y-53)/40*2+(p.x>=160);bookPage=20;}
  return;
 }
 if(bookPage==16||bookPage==17){
  if(p.y>=175){bookPage=p.x<104?indexPage:p.x<216?33-bookPage:2;storyChoice=-1;}
  return;
 }
 if(bookPage==2){
  storyChoice=-1;
  if(p.y<51)bookPage=16;
  else if(p.y>=175){
   if(p.x>=104&&p.x<216)bookPage=indexPage;
   else branch7=(branch7+(p.x<104?9:1))%10;
  }else if(p.y<141){
   int i=order7[branch7*10+2*((p.y-51)/18)+(p.x>=160)];
   if(w.known(i))storyChoice=i;
  }
  return;
 }
 if(bookPage>=indexPage&&p.y<53&&p.x>=166){bookPage=16;return;}
 if(bookPage>=indexPage){
  if(p.y>=177){bookPage=p.x<104?18:p.x>=216?19:bookPage==indexPage?indexPage+1:indexPage;return;}
  if(p.y>=53&&p.y<176&&(p.y-53)%41<36){
   bookPage=topics[6*(bookPage-indexPage)+2*((p.y-53)/41)+(p.x>=160)];
   storyChoice=customChoice=-1;stoneOffset=selectedHouse=0;
  }
  return;
 }
 if(p.y>=175){
  bookPage=p.x<104?(bookPage==3?1:(bookPage+13)%14):p.x<216?indexPage:(bookPage==1?3:(bookPage+1)%14);
  storyChoice=customChoice=-1;stoneOffset=selectedHouse=0;
 }else if(bookPage==10&&p.y>=48)selectedHouse=(selectedHouse+11+(p.x<160?11:1))%12+1;
 else if(bookPage==12&&w.registry.total&&p.y>=48){
  unsigned n=w.registry.total<World::stones?w.registry.total:unsigned(World::stones);
  stoneOffset=(stoneOffset+(p.x<160?n-1:1))%n;
 }else if(bookPage==13&&p.y>=50&&p.y<128){
  customChoice=2*((p.y-50)/26)+(p.x>=160);
 }else if(bookPage==8&&w.met)visitorIndex=(visitorIndex+1)%w.met;
 else if(bookPage==7&&p.y>=50&&p.y<90)storyChoice=8+2*((p.y-50)/20)+(p.x>=160);

}
