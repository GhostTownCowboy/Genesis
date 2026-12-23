#pragma once
#include <string>
#include <cctype>
#include <cstdio>
struct String:std::string {
 using std::string::string;
 String()=default;
 String(std::string v):std::string(v){}
 String(char v):std::string(1,v){}
 String(unsigned long v):std::string(std::to_string(v)){}
 String(unsigned v):std::string(std::to_string(v)){}
 String(unsigned v,int):std::string(std::to_string(v)){}
 int indexOf(char c){return int(find(c));}
 String(int v):std::string(std::to_string(v)){}
 void toCharArray(char *p,size_t n)const{snprintf(p,n,"%s",c_str());}
 void setCharAt(size_t i,char c){at(i)=c;}
 void remove(size_t i){erase(i);}
 String substring(unsigned a,unsigned b=999)const{return substr(a,b-a);}
 void trim(){while(!empty()&&back()==' ')pop_back();while(!empty()&&front()==' ')erase(0,1);}
 void toLowerCase(){for(char &c:*this)c=tolower(c);}
 bool equalsIgnoreCase(String other)const{String s=*this;s.toLowerCase();other.toLowerCase();return s==other;}
};
struct Point{int x,y;};
