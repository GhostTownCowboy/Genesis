#pragma once
#include <stdint.h>
#include <stddef.h>

// A successful sink call commits the bytes to both flash and the digest.
// A short TLS read is valid. Only an idle deadline triggers reconnection.
namespace genesis_ota {
enum class Result { complete, timeout, sinkError, invalid };
template<class Source,class Sink,class Clock,class Wait>
Result copy(Source &source,Sink &sink,Clock clock,Wait wait,uint8_t *buffer,
            size_t capacity,uint32_t total,uint32_t &done,uint32_t skip,uint32_t idleMs){
 if(!capacity||done>total||skip>done)return Result::invalid;
 uint32_t last=clock();
 while(done<total){
  uint32_t left=skip?skip:total-done;
  size_t n=left<capacity?left:capacity;
  int got=source.read(buffer,n);
  if(got<=0){
   if(uint32_t(clock()-last)>=idleMs)return Result::timeout;
   wait(10);continue;
  }
  if(size_t(got)>n)return Result::invalid;
  if(skip)skip-=got;
  else{
   if(!sink(buffer,size_t(got)))return Result::sinkError;
   done+=got;
  }
  last=clock();wait(1);
 }
 return Result::complete;
}
}
