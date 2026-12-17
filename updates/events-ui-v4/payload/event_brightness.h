#pragma once
#include <ArduinoJson.h>
#include <stdlib.h>

// Legacy strings are mode-only. A structured message can also set the level.
struct EventBrightness {
  bool valid=true;
  bool enabled=false;
  bool hasLevel=false;
  uint8_t level=0;
};
inline EventBrightness parseEventBrightness(const char *message){
  EventBrightness result;
  const char *text=message ? message : "";
  while(*text==' ' || *text=='\t' || *text=='\n' || *text=='\r')++text;
  if(*text!='{' && *text!='['){
    result.enabled=strtol(text,nullptr,10)!=0;
    return result;
  }
  StaticJsonDocument<256> doc;
  if(deserializeJson(doc,text) || !doc.is<JsonObject>() || !doc["enabled"].is<bool>()){
    result.valid=false;return result;
  }
  result.enabled=doc["enabled"].as<bool>();
  if(doc.containsKey("brightness")){
    if(!doc["brightness"].is<int>() || doc["brightness"].as<int>()<0 || doc["brightness"].as<int>()>255){
      result.valid=false;return result;
    }
    result.hasLevel=true;result.level=doc["brightness"].as<int>();
  }
  return result;
}
inline uint8_t eventBrightnessFromPercent(unsigned percent){
  if(percent>100)percent=100;
  return (percent*255U+50U)/100U;
}
