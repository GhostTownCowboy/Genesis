#pragma once
// Fixed-size CSV rows let a reboot resume a partial write without scanning centuries.
namespace sim {
constexpr unsigned rowBytes=128;
inline bool registryRow(const World &w,uint32_t index,char *buf){
 int n=0;
 if(!index)n=snprintf(buf,rowBytes,"entry,id,parent,day,age_days,family,generation,food_xp,wood_xp,rank,cause,trait,world");
 else{
  if(index>w.registry.total||w.registry.total-index>=World::stones)return false;
  const auto &m=w.registry.recent[(index-1)%World::stones];
  const char* traits[]={"Hardy","Curious","Thrifty","Crafty"};
  n=snprintf(buf,rowBytes,"%u,%u,%u,%u,%u,%s,%u,%u,%u,%s,%s,%s,%08X",
    unsigned(index),unsigned(m.id),unsigned(m.parent),unsigned(m.date),unsigned(m.days),
    w.surname(m.house),unsigned(m.generation),unsigned(m.foodXP),unsigned(m.woodXP),
    m.honor==2?"Legend":m.honor?"Hero":"Citizen",m.cause==1?"Age":m.cause==3?"Fever":m.cause==4?"Expedition":"Hunger",traits[m.nature],unsigned(w.seed));
 }
 if(n<=0||n>int(rowBytes-2))return false;
 memset(buf+n,' ',rowBytes-2-n);buf[rowBytes-2]='\r';buf[rowBytes-1]='\n';return true;
}
template<class File> bool flushRegistry(File &file,const World &w){
 uint64_t bytes=file.fileSize();
 if(bytes>uint64_t(w.registry.total+1)*rowBytes)return false;
 uint32_t index=bytes/rowBytes;
 char buf[rowBytes],disk[rowBytes];
 if(index){
  if(!file.seekSet(0)||file.read(disk,rowBytes)!=int(rowBytes)||!registryRow(w,0,buf)||memcmp(buf,disk,rowBytes))return false;
  // Cross-check the previous complete entry. Never overwrite a divergent history.
  if(index>1&&w.registry.total-index+1<World::stones){
   if(!file.seekSet(uint64_t(index-1)*rowBytes)||file.read(disk,rowBytes)!=int(rowBytes)||
      !registryRow(w,index-1,buf)||memcmp(buf,disk,rowBytes))return false;
  }
 }
 if(!file.seekSet(uint64_t(index)*rowBytes))return false;
 for(;index<=w.registry.total;index++){
  if(!registryRow(w,index,buf)||file.write(buf,rowBytes)!=rowBytes)return false;
 }
 return file.sync();
}
}
