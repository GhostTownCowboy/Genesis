#pragma once
#include <stdint.h>
namespace cyd {
enum Profile : uint8_t { STNormal, ILINormal, ILIInverted, STInverted, Count };
inline Profile selected(uint8_t stored){return stored<Count?Profile(stored):STNormal;}
inline Profile next(Profile p){return selected(uint8_t(p)+1);}
inline bool ili(Profile p){return p==ILINormal||p==ILIInverted;}
inline bool inverted(Profile p){return p==ILIInverted||p==STInverted;}
inline bool firstRun(uint8_t stored,bool existing){return stored>=Count&&!existing;}
enum Action { Ignore, Cycle, Save };
inline Action released(uint32_t ms){return ms>=2000?Save:ms>=35?Cycle:Ignore;}
}
