#include "../src/world.h"
#include <cstdio>
#include "../src/family_archive.h"
#include <cassert>
#include <vector>
struct Disk {
 std::vector<char> bytes;
 size_t pos=0;
 bool shortWrite=false;
 size_t fileSize(){return bytes.size();}
 bool seekSet(size_t offset){pos=offset;return offset<=bytes.size();}
 int read(char *dst,size_t n){
  if(pos+n>bytes.size())return -1;
  memcpy(dst,&bytes[pos],n);pos+=n;return int(n);
 }
 size_t write(char *src,size_t n){
  if(shortWrite)n/=2;
  if(bytes.size()<pos+n)bytes.resize(pos+n);
  memcpy(&bytes[pos],src,n);pos+=n;return n;
 }
 bool sync(){return true;}
};
int main(){
 sim::World w={};w.start(0x509ee113);
 Disk file;
 for(int n=0;n<150;n++){
  w.people[0].health=0;w.remember(w.people[0],1);w.add(20,2);
  if(n%7==0){
   file.shortWrite=true;assert(!sim::flushRegistry(file,w));file.shortWrite=false;
  }
  assert(sim::flushRegistry(file,w));assert(file.fileSize()==(n+2)*sim::rowBytes);
  auto copy=file.bytes;assert(sim::flushRegistry(file,w)&&copy==file.bytes);
 }
 file.bytes.back()='X';auto copy=file.bytes;assert(!sim::flushRegistry(file,w)&&copy==file.bytes);
 Disk partial;
 assert(sim::flushRegistry(partial,w,true));
 assert(partial.fileSize()==51*sim::rowBytes);
 assert(!memcmp(&partial.bytes[128],"101,",4));
 w.people[0].health=0;w.remember(w.people[0],1);
 assert(sim::flushRegistry(partial,w)&&partial.fileSize()==52*sim::rowBytes);
 assert(!memcmp(&partial.bytes[51*128],"151,",4));
 Disk missing;assert(!sim::flushRegistry(missing,w));
}
