 // The first 13 ids stay on the original lore wire. Three more words hold ids 13..99.
 struct Progress {
  uint32_t extra[3],since[4],fevers,shortages,floods;
  uint16_t points,buildings;
  uint8_t era,compact;
  uint8_t craft[limit],practice[limit];
 } tech;
 unsigned capacity()const{
  const unsigned caps[]={50,75,100,150,200};
  return tech.compact?50:caps[tech.era];
 }
 bool known(unsigned k)const{
  if(k<13)return (age.discoveries>>k)&1u;
  return k<100&&((tech.extra[(k-13)/32]>>((k-13)%32))&1u);
 }
 unsigned inventions()const{
  unsigned n=0;for(unsigned k=0;k<100;k++)n+=known(k);return n;
 }
 unsigned fieldLevel(unsigned field)const{
  unsigned n=0;for(int j=0;j<10;j++)n+=known(order7[field*10+j]);return n;
 }
 bool eligible(unsigned k)const{
  if(k>=100||known(k))return false;
  if(k<13)return k==12||k<8||known(k==8?2:k-1);
  unsigned r=rank7[k];
  if(r%10&&!known(order7[r-1]))return false;
  if(r%10>1+2*tech.era)return false;
  if(k==19&&!tech.shortages&&!known(34))return false;
  if(k==28&&!tech.fevers)return false;
  if(k==35&&tech.floods<2)return false;
  if(k==43&&voyages<8)return false;
  if(k==88&&!met&&age.trips<150)return false;
  if(k==96&&!known(65))return false;
  if(k==99&&!known(66))return false;
  // Two native specialties. Visitors can teach a foreign capstone.
  if(r%10==9&&r/10!=seed%10&&r/10!=(seed%10+3+seed/10%7)%10)return false;
  return true;
 }
 void unlock(unsigned k){
  if(k<13)age.discoveries|=1u<<k;
  else tech.extra[(k-13)/32]|=1u<<((k-13)%32);
  log(Discovery,k);
 }
 bool findIdea(){
  int best=-1;unsigned score=0;
  for(unsigned k=0;k<100;k++)if(eligible(k)){
   unsigned r=rank7[k],v=1+roll(100)+(r/10==seed%10?20:0);
   if(k==22&&tech.fevers)v+=50;
   if(k==19&&tech.shortages)v+=60;
   if(k==12&&tech.era)v+=45;
   if(v>score){score=v;best=k;}
  }
  if(best<0)return false;
  unlock(best);return true;
 }
 unsigned cost()const{
  unsigned n=inventions();
  return n<8?180:n<20?215:n<35?265:n<55?360:n<75?690:1040;
 }
 void insight(unsigned v){
  unsigned c=cost();tech.points=tech.points+v>c?c:tech.points+v;
 }
 void train(){
  const uint8_t needs[]={100,100,41,1,7,50,12,77,22,68,79,86,2};
  for(int i=0;i<limit;i++){
   auto &p=people[i];if(!p.health||p.ageDays<3600)continue;
   unsigned role=tech.craft[i];
   if(!role||(!tech.practice[i]&&p.ageDays>=6480)){
    unsigned pick=0,n=0;
    for(unsigned j=0;j<13;j++)if(needs[j]==100||known(needs[j])){
     if(!roll(++n))pick=j+1;
    }
    int parent=slotOf(p.parent);
    if(parent>=0&&tech.craft[parent]&&tech.practice[parent]>=48&&!roll(3)){
     pick=tech.craft[parent];tech.practice[i]=12;
    }
    tech.craft[i]=pick;
   }
   if(tech.practice[i]<255&&p.ageDays<25200)tech.practice[i]++;
   // Every few years a generalist can take up a newly available trade.
   if(day()%360==0&&tech.craft[i]<=2&&p.ageDays<18000&&!roll(6))tech.practice[i]=0;
  }
 }
 unsigned professionals(unsigned role)const{
  unsigned n=0;
  for(int i=0;i<limit;i++)if(people[i].health&&tech.craft[i]==role&&people[i].ageDays<25200)n+=1+(tech.practice[i]>=60);
  return n;
 }
 bool built(unsigned id)const{return tech.buildings&(1u<<id);}
 void progress(){
  if(day()%30)return;
  train();
  int pop=count();
  const uint8_t goals[]={8,20,38,62},population[]={20,40,65,100};
  unsigned e=tech.era;
  if(e<4&&inventions()>=goals[e]&&peak>=(tech.compact&&e>1?45:population[e])&&huts>=4){
   tech.since[e]=day();tech.era++;log(Advance,e+1);
  }
  const uint8_t levels[]={1,1,1,2,2,2,3,3,4,4,4};
  const uint8_t req[]={0,100,12,1,68,32,23,85,54,77,100};
  for(unsigned j=0;j<11;j++)if(!built(j)&&tech.era>=levels[j]&&(req[j]==100||known(req[j]))&&wood>pop*4+32){
   tech.buildings|=1u<<j;wood-=32;log(Construct,j);break;
  }
  unsigned speed=10+(temperament(2)+temperament(3))/4+(pop>=50)+(professionals(8)>0)+known(81)+built(9)+(met>0);
  insight(speed+roll(3));
  if(tech.points>=cost()&&findIdea())tech.points=0;
  if(food<pop*10&&built(0)){
   unsigned yield=pop*(1+fieldLevel(0)/3)+professionals(1)+professionals(5);
   food+=yield;
  }
  if(wood<pop*10&&built(3))wood+=professionals(2)+professionals(4)+professionals(10);
 }
 // Per-day risk ramps up gradually. House gives siblings a shared baseline.
 static unsigned ageRate(int effective){
  return effective<70?3:effective<75?12:effective<80?40:effective<85?100:effective<90?220:effective<95?450:effective<100?850:effective<110?1700:4800;
 }
 int exposure(int pop)const{
  return (food<pop?5:0)+(huts*4<pop?3:0)-int(fieldLevel(1))-built(1)-2*built(6)-int(professionals(9)>0)*2;
 }
 unsigned ageRisk(const Person &p,int pop)const{
  int a=p.ageDays/360;
  if(a<65)return 0;
  int heritage=int(((seed^uint32_t(lineage[&p-people].house)*2654435761u)>>9)%9)-4;
  return ageRate(a-heritage+exposure(pop));
 }
 // Expected age for a neutral lineage subject only to aging at today's conditions.
 unsigned projectedLife()const{
  float alive=1,years=65;
  int adjust=exposure(count());
  for(int a=65;a<145&&alive>0.00001f;a++){
   float daily=1-ageRate(a+adjust)*0.000001f;
   for(int d=0;d<360;d++){years+=alive/360;alive*=daily;}
  }
  return unsigned(years+0.5f);
 }
 void studyVisitor(uint32_t other,unsigned k){
  if(!other||other==seed||k<13||k>=100||known(k))return;
  for(unsigned i=0;i<met;i++)if(peers[i]==other&&story[i]&&!gift[i]){
   unsigned r=rank7[k];
   if(!eligible(k)&&!(r%10==9&&tech.era==4&&known(order7[r-1])&&(k!=99||known(66))))return;
   gift[i]=k+1;log(Learn,other);unlock(k);return;
  }
 }
