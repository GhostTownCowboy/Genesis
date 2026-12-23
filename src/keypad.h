#pragma once
#include <cstring>
#include <cctype>
namespace pad {
inline char key(int col,int row,bool upper,bool symbols){
 static const char *const alpha[]={"1234567890","qwertyuiop","asdfghjkl.","zxcvbnm-_@"};
 static const char *const marks[]={"!@#$%^&*()","-_=+[]{}|\\",";:'\",.<>/?","`~01234567"};
 if(row<0||row>=4||col<0||col>=10)return 0;
 char c=(symbols?marks:alpha)[row][col];
 return upper&&!symbols?char(toupper((unsigned char)c)):c;
}
inline char at(int x,int y,bool upper,bool symbols){
 if(x<0||x>=320||y<60||y>=200)return 0;
 return key(x/32,(y-60)/35,upper,symbols);
}
inline bool keeperChar(char c){
 return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c==' ';
}
inline bool hostChar(char c){return (keeperChar(c)&&c!='_'&&c!=' ')||c=='-'||c=='.';}
inline bool hostname(const char *s){
 size_t n=strlen(s);
 if(!n||n>96||!strchr(s,'.'))return false;
 unsigned run=0;
 for(size_t i=0;i<n;i++){
  if(!hostChar(s[i]))return false;
  if(s[i]=='.'){
   if(!run||s[i-1]=='-')return false;
   run=0;
  }else if((!run&&s[i]=='-')||++run>63)return false;
 }
 return run&&s[n-1]!='-';
}
}
