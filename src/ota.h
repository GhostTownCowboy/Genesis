#pragma once
#include "release.h"
#include "github_roots.h"
#include <esp_ota_ops.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
struct ReleaseInfo {
 char magic[8];uint32_t build,bytes;char version[16];uint8_t digest[32],signature[256];
};
static_assert(sizeof(ReleaseInfo)==320,"wire format");
ReleaseInfo candidate={};
String updateStatus="Tap Check for a release";
bool offered=false;
uint32_t checkAt=45000;
bool authentic(const ReleaseInfo &r){
 if(memcmp(r.magic,"GEN3CYD1",8)||!r.bytes||r.bytes>0x1f0000||r.version[15])return false;
 unsigned char digest[32];
 if(mbedtls_sha256_ret((const uint8_t*)&r,64,digest,0))return false;
 mbedtls_pk_context pk;mbedtls_pk_init(&pk);
 bool ok=!mbedtls_pk_parse_public_key(&pk,(const uint8_t*)updateKey,sizeof updateKey)
   &&!mbedtls_pk_verify(&pk,MBEDTLS_MD_SHA256,digest,32,r.signature,256);
 mbedtls_pk_free(&pk);return ok;
}
bool readyForTLS(){
 if(!updateKey[0])updateStatus="USB build - no OTA key";
 else if(WiFi.status()!=WL_CONNECTED)updateStatus="Connect Wi-Fi first";
 else if(time(nullptr)<1700000000)updateStatus="Waiting for clock";
 else if(ESP.getFreeHeap()<65000||ESP.getMaxAllocHeap()<24000)updateStatus="Low RAM - turn BLE off";
 else return true;
 return false;
}
int fetchRelease(HTTPClient &http,WiFiClientSecure &tls,const char* file){
 tls.setCACert(gitRoots);tls.setHandshakeTimeout(10);
 http.setReuse(false);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
 http.setConnectTimeout(7000);http.setTimeout(12000);
 if(!http.begin(tls,String(GEN_FEED)+file))return -1;
 return http.GET();
}
void checkRelease(){
 checkAt=millis()+86400000UL;
 if(!readyForTLS())return;
 WiFiClientSecure tls;HTTPClient http;
 int code=fetchRelease(http,tls,"genesis.meta");
 ReleaseInfo r={};
 if(code==404)updateStatus="No release published";
 else if(code!=200)updateStatus="Check failed "+String(code);
 else if(http.getSize()!=sizeof r||http.getStream().readBytes((char*)&r,sizeof r)!=sizeof r||!authentic(r))
  updateStatus="Bad release signature";
 else{
  candidate=r;offered=r.build>GEN_BUILD;
  updateStatus=offered?"Available "+String(r.version):"Up to date";
 }
 http.end();dirty=true;
}
void installRelease(){
 if(!offered||!readyForTLS())return;
 const esp_partition_t* slot=esp_ota_get_next_update_partition(nullptr);
 if(!slot||slot->size<candidate.bytes||!mounted||!canWrite){updateStatus="Need SD and OTA slot";return;}
 checkpoint();if(!saveOK){updateStatus="Save failed";return;}
 st.fillScreen(bg);label(12,52,"Updating Genesis",mint);label(12,90,"Keep power connected",white);
 WiFiClientSecure tls;HTTPClient http;
 int code=fetchRelease(http,tls,"genesis-ota.bin");
 if(code!=200||http.getSize()!=int(candidate.bytes)){updateStatus="Download error "+String(code);http.end();return;}
 esp_ota_handle_t handle;
 if(esp_ota_begin(slot,candidate.bytes,&handle)!=ESP_OK){http.end();updateStatus="Flash unavailable";return;}
 static uint8_t buf[1024];
 uint32_t done=0;
 mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);
 bool ok=!mbedtls_sha256_starts_ret(&hash,0);
 while(ok&&done<candidate.bytes){
  size_t n=candidate.bytes-done;if(n>sizeof buf)n=sizeof buf;
  ok=http.getStream().readBytes((char*)buf,n)==n&&esp_ota_write(handle,buf,n)==ESP_OK&&!mbedtls_sha256_update_ret(&hash,buf,n);
  if(ok){done+=n;st.fillRect(12,145,done*296/candidate.bytes,10,mint);}
  delay(1);
 }
 http.end();uint8_t digest[32];
 ok=ok&&!mbedtls_sha256_finish_ret(&hash,digest)&&!memcmp(digest,candidate.digest,32);
 mbedtls_sha256_free(&hash);
 if(!ok){esp_ota_abort(handle);updateStatus="Incomplete or changed";return;}
 if(esp_ota_end(handle)!=ESP_OK){updateStatus="Image rejected";return;}
 auto running=esp_ota_get_running_partition();
 if(!running||prefs.putUInt("oldSlot",running->address)!=4||prefs.putUInt("trialSeed",w.seed)!=4||
    prefs.putUInt("tries",0)!=4||prefs.putUInt("trial",slot->address)!=4||
    esp_ota_set_boot_partition(slot)!=ESP_OK){prefs.remove("trial");updateStatus="Activation failed";return;}
 ESP.restart();
}
void updatePanel(){
 label(10,36,"Firmware  " GEN_VERSION,mint);
 label(10,72,updateStatus,white,1);
 label(10,95,"Signed GitHub releases / daily check",grey,1);
 label(10,113,"Install saves first. Leave USB power on.",grey,1);
 if(offered)label(10,134,String(candidate.bytes/1024)+" KiB  /  "+candidate.version,mint,1);
 menuButton(8,162,147,"Check");menuButton(164,162,148,offered?"Install":"Back");
}

// This guard runs in the application. It can only recover if setup() is reached.
void checkTrial(bool finished){
 if(!havePrefs||!prefs.isKey("trial"))return;
 const esp_partition_t* current=esp_ota_get_running_partition();
 if(!current)return;
 if(prefs.getUInt("trial",0)!=current->address){
  prefs.remove("trial");prefs.remove("tries");return;
 }
 if(finished){
  if(mounted&&canWrite&&saveOK&&prefs.getUInt("trialSeed",0)==w.seed){
   prefs.remove("trial");prefs.remove("tries");prefs.remove("trialSeed");return;
  }
 }else if(!prefs.getUInt("tries",0)){
  if(prefs.putUInt("tries",1)==4)return;
 }
 const esp_partition_t* old=esp_ota_get_next_update_partition(nullptr);
 if(old&&old->address==prefs.getUInt("oldSlot",0)&&esp_ota_set_boot_partition(old)==ESP_OK){
  prefs.remove("trial");ESP.restart();
 }
}
