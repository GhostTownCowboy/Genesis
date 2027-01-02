#pragma once
#include <stdint.h>
#include <string.h>
namespace places {
constexpr uint16_t edition=0x4e31;
inline uint32_t mix(uint32_t v){
 v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
struct Name {
 char text[20];
 Name(uint32_t id,bool modern){
 static const char* const original[]={"Alderbay","Rillhaven","Westmere","Oakhollow","Foxreach","Greywater","Highfern","Dawnmarsh"};
 static const char* const roots[]={"Amber","Apple","Ash","Aspen","Aster","Autumn","Badger","Barley","Bay","Bear","Beech","Bell","Birch","Black","Blue","Briar","Bright","Brook","Buck","Cedar","Cherry","Chestnut","Cloud","Clover","Copper","Crow","Crystal","Dapple","Deep","Deer","Drift","Eagle","East","Elder","Elm","Ember","Falcon","Fallow","Far","Fern","Finch","Fir","Flint","Fox","Frost","Gale","Glen","Gold","Granite","Green","Grey","Gull","Hazel","Hearth","Heather","Heron","High","Holly","Honey","Iron","Ivy","Jade","Juniper","Kestrel","King","Lake","Lark","Laurel","Leaf","Light","Linden","Little","Long","Maple","Meadow","Mist","Moon","Moss","North","Oak","Olive","Otter","Owl","Pearl","Pine","Plum","Pond","Quartz","Rain","Raven","Red","Reed","Ridge","River","Rose","Rowan","Ruby","Rush","Rust","Sage","Salt","Sand","Sea","Silver","Snow","South","Sparrow","Spring","Star","Steel","Stone","Storm","Summer","Sun","Swan","Swift","Thorn","Tide","Timber","Vale","Violet","West","Wheat","White","Wild","Willow","Winter","Wolf"};
 static const char* const ends[]={"bay","beck","borough","bourne","bridge","brook","burgh","burn","bury","castle","cliff","coast","corner","cove","crest","crossing","dale","deep","dell","den","downs","fall","field","ford","forest","gate","glade","glen","grove","hall","harbor","haven","heath","hill","hold","hollow","keep","landing","light","marsh","meadow","mere","mill","moor","pass","peak","point","port","reach","ridge","rock","run","shore","springs","stead","stone","vale","view","wall","watch","water","well","wick","wood"};
  if(!modern){strcpy(text,original[id%8]);return;}
  uint32_t h=mix(id);
  const char *a=roots[h%128], *b=ends[(h>>7)%64];
  strcpy(text,a);
  if(a[0]+32==b[0]&&!strcmp(a+1,b+1))b="holt";
  strcat(text,b);
  for(auto s:original)if(!strcmp(text,s)){strcpy(text,a);strcat(text,"hurst");break;}
 }
};
}
