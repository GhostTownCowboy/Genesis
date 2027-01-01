#pragma once
#include <stdint.h>
#include <new>
#include <type_traits>

// One short-lived owner at a time, on the main loop only. No radio callbacks,
// persistent state, display hashes or save data may use this space. Each caller
// initializes every element it reads before the next phase reuses the area.
namespace transient {
constexpr unsigned bytes=3520;
template<class T> T& acquire();
inline void* area(){
 alignas(uint32_t) static unsigned char raw[bytes];
 return raw;
}
template<class T> T& acquire(){
 static_assert(sizeof(T)<=bytes && alignof(T)<=alignof(uint32_t),"workspace capacity");
 static_assert(std::is_trivial<T>::value,"workspace owners must be plain data");
 return *::new(area()) T;
}
struct Transfer {uint8_t data[2048];};
}
