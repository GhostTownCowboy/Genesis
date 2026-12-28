#pragma once
#include <stdint.h>
namespace sim {
// Fixed salts keep world traits independent of play speed and the simulation RNG.
inline int bias(uint32_t seed,unsigned axis){
 uint32_t x=seed+0x9e3779b9u*(axis+1);
 x=(x^(x>>16))*0x7feb352du;
 x=(x^(x>>15))*0x846ca68bu;
 return int((x^(x>>16))%11)-5;
}
// Separate deterministic score for ties. Never consume the world's RNG.
inline uint32_t titleTie(uint32_t seed,unsigned axis){
 uint32_t x=seed^(0x9e3779b9u*(axis+1));
 x=(x^(x>>16))*0x7feb352du;
 x=(x^(x>>15))*0x846ca68bu;
 return x^(x>>16);
}
inline int signatureAxis(uint32_t seed){
 int best=0,top=bias(seed,0);
 for(int i=1;i<11;i++){
  int score=bias(seed,i);
  if(score>top||(score==top&&titleTie(seed,i)>titleTie(seed,best))){
   best=i;top=score;
  }
 }
 return best;
}
inline const char* epithet(uint32_t seed){
 static const char* names[]={"The Green Valley","The Tall Pines","The Inventive","The Curious","The Stalwart","The Bold","The Fortunate","The Industrious","The Flourishing","The Fair Skies","The Fierce"};
 return names[signatureAxis(seed)];
}
inline const char* heroFirst(uint32_t h){
 static const char* a[]={"El","Ta","Or","Syl","Ro","Ca","Fen","Li","Me","Da","I","Sa"};
 return a[h%12];
}
inline const char* heroLast(uint32_t h){
 static const char* b[]={"ra","den","len","ryn","wen","na","las","ric","va","mir","on","vi"};
 return b[(h>>12)%12];
}
}
