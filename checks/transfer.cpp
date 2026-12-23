#include "../src/transfer.h"
#include <cassert>
#include <vector>
#include <algorithm>
#include <cstring>
using namespace genesis_ota;
struct Stream {
 const std::vector<uint8_t>& bytes;
 size_t pos,stop;
 int read(uint8_t *data,size_t n){
  if(pos>=stop)return -1;
  n=std::min(std::min(n,stop-pos),size_t(1+pos%117));
  memcpy(data,bytes.data()+pos,n);pos+=n;return n;
 }
};
int main(){
 std::vector<uint8_t> app(1291129);
 for(size_t i=0;i<app.size();i++)app[i]=(i*31+i/256)%251;
 for(bool range:{false,true}){
  uint8_t buf[2048];
  uint32_t now=0,done=0;
  std::vector<uint8_t> stored;
  auto sink=[&](uint8_t *data,size_t n){stored.insert(stored.end(),data,data+n);return true;};
  auto clock=[&](){return now;};
  auto wait=[&](unsigned n){now+=n;};
  Stream s{app,0,347811};
  assert(genesis_ota::copy(s,sink,clock,wait,buf,sizeof buf,app.size(),done,0,20000)==Result::timeout);
  assert(done==s.stop);
  s.pos=range?done:0;s.stop=app.size();
  assert(genesis_ota::copy(s,sink,clock,wait,buf,sizeof buf,app.size(),done,range?0:done,20000)==Result::complete);
  assert(done==app.size()&&stored==app);
  auto fail=[](uint8_t*,size_t){return false;};
  done=0;s.pos=0;
  assert(genesis_ota::copy(s,fail,clock,wait,buf,sizeof buf,app.size(),done,0,20000)==Result::sinkError);
  assert(!done);
  now=0xfffffffe;s.stop=0;
  assert(genesis_ota::copy(s,sink,clock,wait,buf,sizeof buf,app.size(),done,0,20000)==Result::timeout);
 }
}
