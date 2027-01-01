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
// A flash town may predate its oldest retained memorial. Preserve the original
// entry numbers and store the omitted count in the header's trailing padding.
inline bool registryHeader(const World &w,char *buf,uint32_t omitted){
 if(!registryRow(w,0,buf))return false;
 if(omitted){
  char tag[24];snprintf(tag,sizeof tag,"offset=%010u",unsigned(omitted));
  memcpy(buf+102,tag,17);
 }
 return true;
}
template<class File> bool flushRegistry(File &file,const World &w,bool fromFlash=false){
 uint64_t bytes=file.fileSize();
 if(bytes>uint64_t(w.registry.total+1)*rowBytes)return false;
 uint32_t index=bytes/rowBytes,base=0;
 char buf[rowBytes],disk[rowBytes];
 if(index){
  if(!file.seekSet(0)||file.read(disk,rowBytes)!=int(rowBytes))return false;
  if(!memcmp(disk+102,"offset=",7)){
   char text[11]={};memcpy(text,disk+109,10);
   base=strtoul(text,nullptr,10);
  }
  if(base>w.registry.total||index-1>w.registry.total-base||
     !registryHeader(w,buf,base)||memcmp(buf,disk,rowBytes))return false;
  if(index>1&&w.registry.total-(base+index-1)<World::stones){
   if(!file.seekSet(uint64_t(index-1)*rowBytes)||file.read(disk,rowBytes)!=int(rowBytes)||
      !registryRow(w,base+index-1,buf)||memcmp(buf,disk,rowBytes))return false;
  }
 }else if(fromFlash&&w.registry.total>World::stones)base=w.registry.total-World::stones;
 if(!file.seekSet(uint64_t(index)*rowBytes))return false;
 for(;index<=w.registry.total-base;index++){
  if(!(index?registryRow(w,base+index,buf):registryHeader(w,buf,base))||
     file.write(buf,rowBytes)!=rowBytes)return false;
 }
 return file.sync();
}
}
