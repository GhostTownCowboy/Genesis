#include "../src/wide_input.h"
#include <cassert>
using namespace wide;
int main(){
 Input i;
 for(int y=0;y<480;y++)for(int x=80;x<720;x++){
  i.sample(x,y);assert(i.origin==Hit::Map&&i.x==(x-80)/2&&i.y==y/2);
 }
 i.sample(760,220);assert(i.blocked&&i.origin==Hit::None);
 i.release();i.sample(760,220);assert(i.origin==Hit::Button);
 i.sample(719,220);assert(i.blocked&&i.origin==Hit::None);
 i.release();i.sample(79,40);i.sample(80,40);assert(i.blocked);
 assert(classify(720,260)==Hit::None&&classify(730,305)==Hit::None);
}
