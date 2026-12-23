#include "../src/fields.h"
#include <cassert>
#include <string>
int main(){
 std::string key(64,'a');
 assert(validNetworkFields("wifi",4,"12345678",8,"",0,"",0));
 assert(validNetworkFields("wifi",4,"",0,"test.lan",8,key.c_str(),64));
 assert(!validNetworkFields("",0,"",0,"",0,"",0));
 assert(!validNetworkFields("a",1,"short",5,"",0,"",0));
 assert(!validNetworkFields("a",1,"",0,"test",4,"",0));
 assert(!validNetworkFields("a",1,"",0,"a/b",3,key.c_str(),64));
 assert(!validNetworkFields("a",1,"",0,"",0,key.c_str(),64));
}
