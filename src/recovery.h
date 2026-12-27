#pragma once
#include <stdint.h>
// No waits or event-thread callbacks. All actions execute on the main loop.
struct StationRecovery {
 enum Action {Idle, Rejoin, PowerDown, PowerUp, Restored};
 uint32_t due=0;
 uint8_t tries=0;
 bool down=false,cycling=false,online=false;
 Action poll(uint32_t now,bool enabled,bool ready){
  if(!enabled){*this=StationRecovery{};return Idle;}
  if(ready){
   bool changed=!online;
   online=true;down=cycling=false;tries=0;
   return changed?Restored:Idle;
  }
  online=false;
  if(!down){down=true;due=now+15000;return Idle;}
  if(int32_t(now-due)<0)return Idle;
  if(cycling){cycling=false;due=now+60000;return PowerUp;}
  tries=tries==255?4:tries+1;
  if(tries%3==0){cycling=true;due=now+500;return PowerDown;}
  due=now+(tries==1?20000:tries==2?40000:60000);
  return Rejoin;
 }
};
