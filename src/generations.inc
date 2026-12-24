 // GEN05 introduced the lineage and registry. GEN06 expands the living slots.
 struct Line {uint16_t generation;uint8_t house,nature;} lineage[limit];
 struct Memorial {
  uint32_t id,parent,date;
  uint16_t days,foodXP,woodXP,generation;
  uint8_t house,honor,cause,nature;
 };
 enum {stones=50};
 struct Registry {
  Memorial recent[stones],record,legend;
  uint32_t total,yearsSum;
  uint16_t deepest;
  uint8_t customs;
 } registry;
 enum Custom {Nepotism,Retirement,Inheritance,Funerals,Midlife,LifeCover};
 bool custom(unsigned k)const{return (registry.customs&(1u<<k))!=0;}
 static const char* surname(unsigned house){
  static const char* names[]={"Unknown","Oakhand","Reed","Pike","Brook","Moss","Hill","Flint","Vale","Ash","Thorne","Swift","Wren"};
  return names[house<=12?house:0];
 }
 static unsigned stageOf(const Person &p){
  return p.ageDays<3600?0:p.ageDays<6480?1:p.ageDays<21600?2:3;
 }
 int slotOf(uint32_t id)const{
  if(id)for(int i=0;i<limit;i++)if(people[i].health&&people[i].id==id)return i;
  return -1;
 }
 void assignLine(Person &p,bool newborn){
  int i=int(&p-people);
  Line &line=lineage[i];
  line={0,0,uint8_t(((seed^(p.id*2654435761u))>>11)%4)};
  uint32_t root=p.parent;
  if(p.id<=12&&!root){line.house=p.id;line.generation=1;}
  else if(root&&root<p.id){
   int j=slotOf(root);
   if(!newborn&&j<0)for(int k=0;k<limit;k++)if(people[k].id==root){j=k;break;}
   if(root<=12){line.house=root;line.generation=2;}
   else if(j>=0&&lineage[j].house){
    line.house=lineage[j].house;
    line.generation=lineage[j].generation==65535?65535:lineage[j].generation+1;
   }
   if(j>=0&&newborn){
    if(roll(2))line.nature=lineage[j].nature;
    if(custom(Nepotism))p.skill=xp[j].food==xp[j].wood?people[j].skill:xp[j].food>xp[j].wood;
    if(custom(Inheritance)){
     xp[i].food=xp[j].food>16?4:xp[j].food/4;
     xp[i].wood=xp[j].wood>16?4:xp[j].wood/4;
    }
   }
  }
  if(line.generation>registry.deepest)registry.deepest=line.generation;
 }
 void buildLines(){
  // Resolve in birth order. A missing non-founder breaks the known chain.
  uint32_t last=0;
  for(int k=0;k<limit;k++){
   Person *next=nullptr;
   for(auto &p:people)if(p.health&&p.id>last&&(!next||p.id<next->id))next=&p;
   if(!next)break;
   assignLine(*next,false);last=next->id;
  }
 }
 struct Census {
  uint8_t members[13],ages[4],biggest,longest;
  uint16_t depth[13];
  uint32_t eldest;
  uint16_t eldestDays;
 };
 Census census()const{
  Census c={};
  for(int i=0;i<limit;i++)if(people[i].health){
   auto &p=people[i];auto &l=lineage[i];
   c.members[l.house]++;c.ages[stageOf(p)]++;
   if(c.depth[l.house]<l.generation)c.depth[l.house]=l.generation;
   if(!c.eldest||c.eldestDays<p.ageDays){c.eldest=p.id;c.eldestDays=p.ageDays;}
  }
  for(int f=1;f<=12;f++){
   if(c.members[f]&&(!c.biggest||c.members[f]>c.members[c.biggest]))c.biggest=f;
   if(c.depth[f]>c.depth[c.longest])c.longest=f;
  }
  return c;
 }
 unsigned children(uint32_t id)const{
  unsigned n=0;for(auto &p:people)if(p.health&&p.parent==id)n++;return n;
 }
 void remember(Person &p,uint8_t cause){
  int i=int(&p-people);auto &r=registry;auto &l=lineage[i];
  auto &m=r.recent[r.total%stones];
  m={p.id,p.parent,day(),p.ageDays,xp[i].food,xp[i].wood,l.generation,l.house,
     uint8_t(age.hero==p.id?(age.heroWins>=3?2:1):0),cause,l.nature};
  r.total++;r.yearsSum+=m.days/360;
  if(!r.record.id||m.days>r.record.days)r.record=m;
  if(m.honor==2)r.legend=m;
  log(Death,p.id);
  if(custom(Funerals))log(Farewell,p.id);
  if(custom(LifeCover)&&food<=65529){food+=6;log(Payout,p.id);}
 }
 void traditions(){
  if(day()%90||day()<180)return;
  if(registry.customs!=63&&roll(100)<24){
   unsigned k=roll(6);
   for(int j=0;j<6;j++,k=(k+1)%6)if(!custom(k)&&(k!=LifeCover||known(2))){
    registry.customs|=1u<<k;log(CustomFound,k);break;
   }
  }
  if(custom(Midlife)&&!age.leader&&roll(100)<9)depart(true);
  if(day()%360)return;
  for(auto &elder:people)if(elder.health&&elder.ageDays>=21600&&elder.id!=age.leader){
   int j=int(&elder-people),best=-1;
   for(int i=0;i<limit;i++)if(people[i].health&&stageOf(people[i])==1){
    if(best<0||people[i].parent==elder.id)best=i;
    if(people[i].parent==elder.id)break;
   }
   if(best>=0){
    auto &gain=xp[j].food>=xp[j].wood?xp[best].food:xp[best].wood;
    if(gain<65535)gain++;
    log(Mentored,people[best].id);break;
   }
  }
 }
