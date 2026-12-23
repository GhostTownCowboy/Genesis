#pragma once
// Read the TLS error before HTTPClient closes the socket. Never log credentials.
inline String obsFailure(WiFiClientSecure &client,int result){
 char description[96]={};
 int code=client.lastError(description,sizeof description);
 if(code==-0x2700)return "Cert verify failed";
 if(code < -1)return "TLS "+String(code);
 if(result==-11)return "Read timeout";
 if(result==-1)return "Connect failed (-1)";
 return "Transport "+String(result);
}
