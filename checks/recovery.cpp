#include "../src/recovery.h"
#include <cassert>
int main(){
 using R=StationRecovery;
 R r;
 uint32_t t=0xfffff000;
 assert(r.poll(t,true,true)==R::Restored);
 assert(r.poll(t,true,true)==R::Idle);
 assert(r.poll(t,true,false)==R::Idle);
 assert(r.poll(t+14999,true,false)==R::Idle);
 assert(r.poll(t+15000,true,false)==R::Rejoin);
 assert(r.poll(t+35000,true,false)==R::Rejoin);
 assert(r.poll(t+75000,true,false)==R::PowerDown);
 assert(r.poll(t+75499,true,false)==R::Idle);
 assert(r.poll(t+75500,true,false)==R::PowerUp);
 assert(r.poll(t+75501,true,true)==R::Restored);
 assert(r.poll(t+76000,true,true)==R::Idle&&!r.tries);
 for(unsigned i=0;i<400;i++)assert(r.poll(i*60000,false,false)==R::Idle);
 r.poll(0,true,false);
 for(unsigned i=1;i<1000;i++)r.poll(i*60000,true,false);
 assert(r.poll(60000001,true,true)==R::Restored);
}
