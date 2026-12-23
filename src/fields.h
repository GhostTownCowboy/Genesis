#pragma once
#include <cstring>
#include <cctype>
inline bool validNetworkFields(const char* s,size_t n,const char* p,size_t m,const char* h,size_t a,const char* k,size_t b){
 if(!n||n>32||m>63||(m&&m<8)||a>96||(a?b!=64:b!=0))return false;
 if(strlen(s)!=n||strlen(p)!=m||strlen(h)!=a||strlen(k)!=b)return false;
 for(size_t i=0;i<a;i++)if(!isalnum((unsigned char)h[i])&&h[i]!='-'&&h[i]!='.')return false;
 for(size_t i=0;i<b;i++)if(!isxdigit((unsigned char)k[i]))return false;
 return true;
}
