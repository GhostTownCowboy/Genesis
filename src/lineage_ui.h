#pragma once
unsigned stoneOffset=0,selectedHouse=0;
const char* const customs[]={"Nepotism","Retirement","Inheritance","Funerals","Midlife crisis","Life insurance"};
const char* const customsText[]={
 "Dad hired me. I start in the family trade.",
 "At 70, they rest unless stores run low.",
 "Children inherit up to four XP per craft.",
 "The village records a farewell in Tales.",
 "Some citizens buy spears instead of carts.",
 "Six food per death. No questions asked."
};
int customChoice=-1;
String shortName(uint32_t id){
 String n=personById(id);return n.substring(0,n.indexOf(' '));
}
void drawLineage(){
 auto c=w.census();
 const auto &r=w.registry;
 if(bookPage==10){
  if(!selectedHouse)selectedHouse=c.biggest?c.biggest:1;
  const unsigned f=selectedHouse;
  label(10,56,"House "+String(w.surname(f)),white);
  label(10,81,"Founder "+personById(f)+"    Line "+String(f)+" / 12",grey,1);
  label(10,98,c.members[f]?"Living "+String(c.members[f])+"   Deepest living generation "+String(c.depth[f]):
      c.members[0]?String("No confirmed survivors"):String("Line ended"),0xff92,1);
  uint32_t food=0,wood=0;String names;
  for(int i=0;i<limit;i++)if(w.people[i].health&&w.lineage[i].house==f){
   food+=w.xp[i].food;wood+=w.xp[i].wood;
   if(names.length()<35)names+=shortName(w.people[i].id)+" ";
  }
  label(10,116,names,white,1);
  label(10,135,"Family XP   Food "+String(food)+"   Wood "+String(wood),grey,1);
  label(10,155,"Tap left / right for another family",mint,1);
 }else if(bookPage==11){
  label(10,55,"Children "+String(c.ages[0])+"   Teens "+String(c.ages[1])+"   Adults "+String(c.ages[2])+"   Elders "+String(c.ages[3]),white,1);
  if(c.eldest)label(10,72,"Oldest living: "+personById(c.eldest)+"  age "+String(c.eldestDays/360),grey,1);
  label(10,89,"Largest: "+String(w.surname(c.biggest))+"   Known lines only",mint,1);
  label(10,106,"Longest living: "+String(w.surname(c.longest))+"   G"+String(c.depth[c.longest]),white,1);
  label(10,123,"Deepest G"+String(r.deepest)+"    Unknown roots "+String(c.members[0]),grey,1);
  if(r.total){
   label(10,140,"Mean age at death "+String(r.yearsSum/r.total)+"   Recorded "+String(r.total),white,1);
   label(10,157,"Longest life: "+personById(r.record.id)+"  age "+String(r.record.days/360),0xff92,1);
  }else label(10,149,"No lifetimes recorded yet.",grey,1);
 }else if(bookPage==12){
  if(!r.total){label(10,78,"No memorials yet.",white);return;}
  unsigned shown=r.total<World::stones?r.total:unsigned(World::stones);
  const auto &m=r.recent[(r.total-1-stoneOffset%shown)%World::stones];
  label(10,55,shortName(m.id)+" "+w.surname(m.house),white);
  label(10,78,"#"+String(m.id)+"   Age "+String(m.days/360)+"   Y"+String(m.date/360+1)+" D"+String(m.date%360+1),grey,1);
  label(10,95,String(m.honor==2?"Legend":m.honor?"Hero":m.id<=12?"Founder":"Citizen")+"   "+(m.cause==1?"Old age":m.cause==3?"Fever":m.cause==4?"Expedition":"Hunger")+"   Gen "+(m.generation?String(m.generation):String("?")),0xff92,1);
  label(10,112,"Food XP "+String(m.foodXP)+"    Wood XP "+String(m.woodXP),white,1);
  label(10,129,"Living children "+String(w.children(m.id))+(m.parent?"   Parent #"+String(m.parent):String("")),grey,1);
  label(10,154,"Tap left / right    "+String(stoneOffset%shown+1)+" of "+String(shown),mint,1);
 }else{
  for(unsigned i=0;i<6;i++){
   int x=10+155*(i%2),y=59+26*(i/2);
   label(x,y,w.custom(i)?customs[i]:"Undiscovered",w.custom(i)?white:grey,1);
  }
  label(10,145,customChoice>=0&&w.custom(customChoice)?customsText[customChoice]:"Tap a custom for details",0xff92,1);
 }
}
// Walk single-parent ancestry through living profiles and the recent register.
// An unknown ancestor is shown by ID only. No guesses about missing links.
uint32_t treeFocus=0;
uint32_t recordedParent(uint32_t id){
 auto p=w.living(id);
 if(p)return p->parent;
 for(auto &m:w.registry.recent)if(m.id==id)return m.parent;
 return 0;
}
uint32_t firstChild(uint32_t id){
 for(auto &p:w.people)if(p.health&&p.parent==id)return p.id;
 return 0;
}
void drawTree(){
 label(10,31,"Family tree",mint);
 label(10,57,personById(treeFocus),white);
 uint32_t up=treeFocus;
 for(int i=0;i<4;i++){
  up=recordedParent(up);
  if(!up)break;
  label(10,82+i*15,"G-"+String(i+1)+"    "+personById(up)+(w.living(up)?"  living":up<=12?"  founder":"  past"),grey,1);
 }
 label(10,148,"Living children "+String(w.children(treeFocus)),0xff92,1);
 menuButton(6,177,94,"Up");menuButton(107,177,106,"People");menuButton(220,177,94,"Child");
}
