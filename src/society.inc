 struct Society {
  uint32_t leader,since,elections,thefts,scandals,protests,festivals,random,lastDay,subject;
  uint8_t happiness,trust,corruption,crime,faith,regime,last,policy;
 } civic;
 static uint8_t score8(int n){return n<0?0:n>100?100:n;}
 unsigned draw8(unsigned n){
  auto &x=civic.random;
  x^=x<<13;x^=x>>17;x^=x<<5;return x%n;
 }
 void beginSociety(){
  civic={};civic.random=seed?seed:1;civic.happiness=60;civic.trust=55;
 }
 void civicNews(unsigned kind,uint32_t id=0){
  civic.last=kind;civic.subject=id;civic.lastDay=day();log(CouncilNews+kind-1,id);
 }
 void society(){
  auto &s=civic;
  if(s.leader&&!living(s.leader)){uint32_t prior=s.leader;s.leader=0;civicNews(2,prior);}
  if(day()%30||!count())return;
  int pop=count();
  unsigned regime=known(87)?3:known(86)?2:known(85)?1:0;
  bool due=regime==3&&day()-s.since>=1440;
  if(regime!=s.regime||!s.leader||due){
   unsigned best=0;uint32_t winner=0;
   for(int i=0;i<limit;i++){
    const auto &p=people[i];
    if(!p.health||p.ageDays<6480)continue;
    unsigned votes=1+draw8(100)+(tech.craft[i]==12?25:0)+(age.hero==p.id?15:0)
      +(p.id==s.leader?s.trust/3:0)+(regime<2?p.ageDays/720:0);
    if(votes>best){winner=p.id;best=votes;}
   }
   s.regime=regime;
   if(winner){
    s.leader=winner;s.since=day();s.policy=draw8(4);
    if(regime==3)s.elections++;
    civicNews(regime==3?3:1,winner);
   }
  }
  int abundance=food>=pop*6?12:food<pop*2?-23:0;
  bool quarter=day()%90==0;
  if(known(79))s.faith=score8((5*s.faith+35+int(professionals(11)>0)*25-20*known(82))/6);
  if(quarter){
   int drift=int(draw8(9))-4+2*known(91)-2*known(92)-known(93)-(s.policy==2);
   s.corruption=score8(s.corruption+drift);
   if(s.corruption>38&&draw8(100)<unsigned(s.corruption/5)){
    s.scandals++;s.trust=score8(s.trust-18);s.corruption/=2;civicNews(5,s.leader);
   }
  }
  s.crime=score8(11+pop/12+s.corruption/3-s.trust/7-4*known(85)-3*built(7)-4*(s.policy==1)+(abundance<0?15:0));
  s.trust=score8((7*s.trust+52+abundance+5*int(regime)-s.corruption/2+5*(s.policy==2))/8);
  s.happiness=score8(38+abundance+(huts*4>=pop?9:-12)+s.trust/4+s.faith/8+int(fieldLevel(7))-s.crime/2-s.corruption/4);
  if(!quarter)return;
  if(draw8(100)<s.crime&&wood>pop+10){
   unsigned loss=3+draw8(8);wood-=loss;s.thefts++;civicNews(4,loss);
  }
  if((s.happiness<43||s.trust<35)&&draw8(100)<35){
   s.protests++;s.trust=score8(s.trust+12);s.corruption/=2;
   tech.points=tech.points*9/10;civicNews(6,s.leader);
  }else if(known(78)&&food>pop*6&&draw8(100)<unsigned(10+s.faith/6+10*(s.policy==3))){
   s.festivals++;food-=pop/4;s.trust=score8(s.trust+6);s.happiness=score8(s.happiness+10);civicNews(7);
  }
  if(s.policy==0&&food<pop*4&&wood>pop*2){wood-=4;food+=pop/2;civicNews(8);}
 }
