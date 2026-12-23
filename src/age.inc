 // Append-only extension after the complete v0.3.5 world.
 struct History {
  uint32_t discoveries,storms,trips,wins,hero,heroWins,leader,due,entries;
  uint8_t quarry;
  Note records[24];
 } age;
 int temperament(unsigned axis)const{return bias(seed,axis);}
 unsigned inventions()const{
  unsigned n=0;for(unsigned i=0;i<13;i++)n+=(age.discoveries>>i)&1u;return n;
 }
 bool known(unsigned k)const{return (age.discoveries&(1u<<k))!=0;}
 bool eligible(unsigned k)const{
  return !known(k)&&(k==12||k<8||known(k==8?2:k-1));
 }
 void findIdea(){
  if(inventions()>=13)return;
  unsigned k=roll(13);while(!eligible(k))k=(k+1)%13;
  age.discoveries|=1u<<k;
  log(Discovery,k);
 }
 void disaster(){
  // Losses are bounded so a rare event cannot erase the settlement.
  int severity=15-temperament(4)-(known(2)?4:0);
  unsigned type=roll(6);
  if(known(2)&&roll(100)<25){severity+=4;log(Denied);}
  if(known(8))severity--;
  if(known(9))severity--;
  if(known(10)&&type==1)severity-=2;
  if(type==0||type==3||type==4)food-=food*severity/100;
  if(type==1)wood-=wood*severity/100;
  if(type==5){for(auto &p:people)if(p.health>severity)p.health-=severity;}
  if(type==2){
   for(auto &p:people)if(p.health)p.energy=p.energy>severity?p.energy-severity:0;
  }
  age.storms++;log(type<3?QuakeEvent+type:Flood+type-3);
 }
 Person* living(uint32_t id){
  for(auto &p:people)if(p.health&&p.id==id)return &p;
  return nullptr;
 }
 void depart(bool crisis=false){
  if(age.leader||count()<8||food<count()*5||wood<12)return;
  unsigned startAt=roll(limit);
  Person *pick=nullptr;
  for(int i=0;i<limit;i++){
   auto &p=people[(startAt+i)%limit];
   if(crisis&&(p.ageDays<40*360||p.ageDays>=56*360))continue;
   if(p.health>=80&&p.ageDays>=18*360&&p.ageDays<65*360&&!p.load){
    pick=&p;if(p.id==age.hero)break;
   }
  }
  if(!pick)return;
  food-=known(4)?4:6;wood-=known(5)?2:4;
  age.leader=pick->id;age.quarry=roll(5);age.trips++;
  age.due=day()+6+roll(7);if(crisis)log(Crisis,age.leader);log(age.quarry==4?Ruins:Depart0+age.quarry,age.leader);
 }
 void returnParty(){
  auto p=living(age.leader);
  int odds=62+temperament(6)+(known(3)?6:0)+(known(7)?4:0)+(age.leader==age.hero?4:0);
  if(p&&roll(100)<unsigned(odds)){
   age.wins++;
   if(age.quarry==4||known(11))findIdea();
   food=food>65507?65535:food+28;
   wood=wood>65523?65535:wood+12;
   log(age.quarry==4?Relic:Victory0+age.quarry,age.leader);
   if(!age.hero||!living(age.hero)){
    age.hero=age.leader;age.heroWins=0;log(Hero,age.hero);
   }
   if(age.hero==age.leader&&++age.heroWins==3)log(Legend,age.hero);
  }else{
   if(p){p->health=p->health>15?p->health-15:1;p->energy=0;}
   log(age.quarry==4?Lost:Retreat0+age.quarry,age.leader);
  }
  if(p)p->pos=home;
  age.leader=age.due=0;
 }
 void seasonEvents(){
  if(age.leader&&day()>=age.due)returnParty();
  if(day()<90||day()%30)return;
  if(day()%360==0&&known(2)&&food>count()*4+2*huts){
   food-=2*huts;log(Premium,2*huts);
  }
  if(known(11)&&roll(100)<8)log(WarrantyCall);
  if(inventions()<13&&roll(100)<unsigned(18+temperament(2)))findIdea();
  else if(day()>=360&&roll(100)<6)disaster();
  else if(!age.leader&&roll(100)<unsigned(15+temperament(3)+temperament(5)+temperament(10)))depart();
 }
