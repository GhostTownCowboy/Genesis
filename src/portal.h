#pragma once
#include <WebServer.h>
WebServer portal(80);
bool inPortal=false;
uint32_t portalStart=0;
String portalNonce;
const char formPage[] PROGMEM=R"WEB(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Genesis setup</title>
<style>
body{background:#0a1920;color:#edf6ee;max-width:420px;margin:30px auto;padding:0 20px;font:16px/1.45 system-ui}
h1{margin-bottom:4px;font-size:30px}p,small{color:#afc7cb}
input:not([type=checkbox]),button{width:100%;padding:12px;box-sizing:border-box;font:inherit;color:white;background:#132f38;border:1px solid #46727a;border-radius:8px;display:block;margin:4px 0 14px}
button{background:#7fe2be;color:#072026;font-weight:bold}summary{color:#7fe2be;cursor:pointer;margin:18px 0}details{border-top:1px solid #33515b;margin:18px 0}
</style>
<h1>Connect Genesis</h1>
<p>Enter the 2.4 GHz network your board should join. Your phone can stay on this hotspot without internet.</p>
<form action="/save" method="post" autocomplete="off">
<input type="hidden" name="nonce" value="@nonce">
<label>Wi-Fi name<input name="ssid" required maxlength="32" autocapitalize="none" spellcheck="false"></label>
<label>Password<input name="pass" type="password" minlength="8" maxlength="63" autocomplete="new-password"></label>
<small>Leave blank only for an open network.</small>
<p><label><input type="checkbox" name="ble" @checked> Enable nearby civilization encounters</label></p>
<small>Broadcasts world ID, year, population and techniques over Bluetooth.</small>
<details><summary>Public Observatory · optional</summary>
<p>Share your world ID, stats, encounters and display name publicly. Anyone can search this name. Leave it empty for anonymous reporting.</p>
<label><input type="checkbox" name="share" @share> Publish this civilization</label>
<label>Display name<input name="keeper" maxlength="24" pattern="[A-Za-z0-9_ ]{0,24}" value="@keeper" placeholder="GhostTownCowboy"></label>
<label>HTTPS hostname<input name="host" maxlength="96" value="@host" autocapitalize="none" spellcheck="false"></label>
<small>Disabling pauses reports. Keep your key to resume later. Changing hosts replaces your key. Existing public records remain.</small>
<label>Optional existing device key<input type="password" name="token" pattern="[a-f0-9]{64}" autocomplete="new-password"></label>
</details>
<button>Save and restart</button></form>
</html>)WEB";

void portalReply(int code,String body){
 portal.sendHeader("Cache-Control","no-store");
 portal.sendHeader("X-Frame-Options","DENY");
 portal.sendHeader("Content-Security-Policy","default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'");
 portal.send(code,"text/html; charset=utf-8",body);
}
void portalSave(){
 if(portal.arg("nonce")!=portalNonce){portalReply(403,"Reconnect and reload setup.");return;}
 RadioSettings c=cfg;c.world=w.seed;c.ble=portal.hasArg("ble");
 String name=portal.arg("ssid"),pw=portal.arg("pass"),host=portal.arg("host"),key=portal.arg("token");
 String nick=portal.arg("keeper");nick.trim();
 if(nick.length()>24){portalReply(400,"Name too long");return;}
 for(unsigned i=0;i<nick.length();i++){
  char ch=nick[i];if(!isalnum((unsigned char)ch)&&ch!='_'&&ch!=' '){portalReply(400,"Letters, digits, spaces and underscores only.");return;}
 }
 if(!portal.hasArg("share")){host="";key="";}
 else if(!host.length()){portalReply(400,"Enter an Observatory hostname.");return;}
 else if(!key.length()){
  if((host==cfg.host||(!cfg.host[0]&&host==prefs.getString("lastHost","")))&&strlen(cfg.token)==64)key=cfg.token;
  else{char hex[9];for(int i=0;i<8;i++){snprintf(hex,sizeof hex,"%08x",esp_random());key+=hex;}}
 }
 if(!validNetworkFields(name.c_str(),name.length(),pw.c_str(),pw.length(),host.c_str(),host.length(),key.c_str(),key.length())){
  portalReply(400,"Check network name (1-32 bytes), password (8-63 bytes or blank), and optional hostname/key pair. Go back to retry.");return;
 }
 memset(c.ssid,0,sizeof c.ssid);memset(c.pass,0,sizeof c.pass);
 name.toCharArray(c.ssid,sizeof c.ssid);pw.toCharArray(c.pass,sizeof c.pass);
 if(host.length()){
  memset(c.host,0,sizeof c.host);memset(c.token,0,sizeof c.token);
  {host.toCharArray(c.host,sizeof c.host);key.toCharArray(c.token,sizeof c.token);}
 }
 c.ble=portal.hasArg("ble");
 if(!host.length())memset(c.host,0,sizeof c.host);
 if(!host.length()&&cfg.host[0]&&prefs.putString("lastHost",cfg.host)!=strlen(cfg.host)){portalReply(500,"Write failed");return;}
 if(nick.length()){if(prefs.putString("keeper",nick)!=nick.length()){portalReply(500,"Write failed");return;}}
 else prefs.remove("keeper");
 if(prefs.putBytes("net",&c,sizeof c)!=sizeof c){portalReply(500,"Storage error. Settings could not be saved.");return;}
 prefs.remove("wifiOff");
 portalReply(200,"<meta name=viewport content='width=device-width,initial-scale=1'><h2>Settings saved</h2>Genesis is restarting. Rejoin your usual network and check System &gt; Network on the board.");
 delay(900);ESP.restart();
}
void openPortal(){
 checkpoint();if(!saveOK||!havePrefs||!canWrite){reportStatus="Save failed";return;}
 lcd->fillScreen(bg);label(10,20,"Starting setup...",mint);
 WiFi.persistent(false);WiFi.setAutoReconnect(false);WiFi.mode(WIFI_OFF);delay(150);
 if(!WiFi.mode(WIFI_AP)){label(10,80,"AP failed");delay(1800);ESP.restart();return;}
 char secret[13],nonce[33];
 const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
 for(int i=0;i<12;i++)secret[i]=alphabet[esp_random()%32];
 secret[12]=0;
 snprintf(nonce,sizeof nonce,"%08X%08X%08X%08X",esp_random(),esp_random(),esp_random(),esp_random());
 portalNonce=nonce;
 char ap[20];snprintf(ap,sizeof ap,"Genesis-%04X",unsigned(w.seed&65535));
 if(!WiFi.softAP(ap,secret,1,false,1)){label(10,80,"AP failed");delay(1800);ESP.restart();return;}
 portal.on("/",HTTP_GET,[](){
  String html(formPage);html.replace("@share",cfg.host[0]?"checked":"");html.replace("@host",cfg.host[0]?String(cfg.host):prefs.getString("lastHost","observatory.idchq.com"));html.replace("@keeper",keeper);html.replace("@nonce",portalNonce);html.replace("@checked",cfg.ble?"checked":"");portalReply(200,html);
 });
 portal.on("/save",HTTP_POST,portalSave);
 portal.begin();inPortal=true;portalStart=millis();
 lcd->fillScreen(bg);
 label(10,9,"Phone setup",mint);
 label(10,42,"1. Join this Wi-Fi on your phone",grey,1);
 label(10,59,ap);label(10,85,String("Key: ")+secret,mint);
 label(10,116,"2. Stay connected without internet",grey,1);
 label(10,135,String("http://")+WiFi.softAPIP().toString());
 label(10,171,"3. Save settings in your browser",grey,1);
 label(10,198,"BOOT cancels   /   5 minute timeout",mint,1);
}
void portalLoop(){
 if(!digitalRead(0)||millis()-portalStart>=300000UL){
  while(!digitalRead(0))delay(20);
  ESP.restart();return;
 }
 portal.handleClient();delay(2);
}
