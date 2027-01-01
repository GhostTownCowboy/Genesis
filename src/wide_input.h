#pragma once
#include <stdint.h>
namespace wide {
enum class Hit { None, Map, Button };
inline Hit classify(int x,int y){
 if(y<0||y>=480)return Hit::None;
 if(x>=80&&x<720)return Hit::Map;
 return x>=726&&x<794&&y>=175&&y<305?Hit::Button:Hit::None;
}
// Only the first contact selects a surface. Sliding off BOOT cancels it.
struct Input {
 Hit origin=Hit::None;
 bool held=false,blocked=false;
 int x=0,y=0;
 void release(){origin=Hit::None;held=blocked=false;}
 void cancel(){origin=Hit::None;blocked=true;}
 void sample(int px,int py){
  auto h=classify(px,py);
  if(!held){held=true;origin=h;}
  if(h!=origin)cancel();
  if(blocked)return;
  if(h==Hit::Map){x=(px-80)/2;y=py/2;}
 }
};
}
