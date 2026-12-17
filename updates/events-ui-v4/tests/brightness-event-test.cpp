#include <string>
#include <cassert>
#include <cstdio>
#include <event_brightness.h>
using String=std::string;
template<class T>T constrain(T x,T low,T high){return x<low?low:(x>high?high:x);}
#define FPSTR(x) x
#define ACTION_PARAM_SIZE 256
const char* TCONST_GBR="GBR";const char* TCONST_dynCtrl="dynCtrl";const char* TCONST_nofade="nofade";const char* TCONST_value="value";
enum class ra{brt_global,brt,brt_nofade,eff_ctrl,other};
enum class EVENT_TYPE{SET_GLOBAL_BRIGHT};
bool globalMode=false,demo=true;int level=128,posts=0;
struct Bus{void post(JsonObject data,bool){++posts;if(data.containsKey("GBR"))globalMode=data["GBR"].as<bool>();if(data.containsKey("dynCtrl0")){assert(globalMode);level=data["dynCtrl0"].as<int>();}}}embui;
void run_action(ra act,JsonObject *data){switch(act){
    case ra::brt_global: {
      if (!(*data).containsKey(FPSTR(TCONST_GBR))) return;
      break;
    }


case ra::brt:case ra::brt_nofade:case ra::eff_ctrl:break;default:return;}embui.post(*data,true);}
template<typename T>
void run_action(ra act, const T& param) {
  StaticJsonDocument<ACTION_PARAM_SIZE> jdoc;
  JsonObject obj = jdoc.to<JsonObject>();

  // action specific key:value setup
  switch (act){
    // AUX PIN On/Off
    case ra::brt_global :
      obj[FPSTR(TCONST_GBR)] = param;
      break;
    // brightness control
    case ra::brt :
    case ra::brt_nofade : {
      String ctrl(FPSTR(TCONST_dynCtrl));
      ctrl += '0';  // append '0' to the control name - 0 is for brightness
      obj[ctrl] = param;
      if (act == ra::brt_nofade) obj[FPSTR(TCONST_nofade)] = true;     // disable fader
      break;
    }

    // all the rest we just assign "value": value pair
    default:
      obj[FPSTR(TCONST_value)] = param;
  }
  run_action(act, &obj);
}
struct Event{String message;String getMessage(){return message;}void setMessage(String value){message=value;}};
struct Lamp{struct Events{void addEvent(Event){}}events;}myLamp;
String saveEvent(const char*enabled,int percent){StaticJsonDocument<256> doc;doc["event_gbr_enabled"]=enabled;doc["event_gbr_percent"]=percent;JsonObject obj=doc.as<JsonObject>();JsonObject*data=&obj;Event event;switch(EVENT_TYPE::SET_GLOBAL_BRIGHT){        case EVENT_TYPE::SET_GLOBAL_BRIGHT: {
            StaticJsonDocument<128> value;
            value["enabled"]=(*data)["event_gbr_enabled"].as<int>() != 0;
            int percent=(*data)["event_gbr_percent"].as<int>();
            percent=constrain(percent,0,100);
            value["brightness"]=eventBrightnessFromPercent(percent);
            String encoded;
            serializeJson(value,encoded);
            event.setMessage(encoded);
            myLamp.events.addEvent(event);
            break;
        }
}return event.message;}
void dispatch(Event *event){switch(EVENT_TYPE::SET_GLOBAL_BRIGHT){    case EVENT_TYPE::SET_GLOBAL_BRIGHT: {
        const auto value=parseEventBrightness(event->getMessage().c_str());
        if(!value.valid) return;
        run_action(ra::brt_global,value.enabled);
        if(value.enabled && value.hasLevel)run_action(ra::brt,int(value.level));
        return;
    }
}}
int main(){
 for(const char* legacy:{"1","2","50","255"}){globalMode=false;level=128;Event e{legacy};dispatch(&e);assert(globalMode && level==128);}
 for(const char* legacy:{"0","","foo"}){globalMode=true;level=128;Event e{legacy};dispatch(&e);assert(!globalMode && level==128);}
 Event e{R"({"enabled":true,"brightness":128})"};globalMode=false;level=31;dispatch(&e);assert(globalMode&&level==128&&demo);
 for(int pct:{0,1,50,100}){int v=eventBrightnessFromPercent(pct);e.message="{\"enabled\":true,\"brightness\":"+std::to_string(v)+"}";dispatch(&e);assert(level==v&&globalMode);}
 assert(eventBrightnessFromPercent(50)==128);assert(eventBrightnessFromPercent(100)==255);
 for(int pct:{0,1,50,100}){e.message=saveEvent("1",pct);level=31;globalMode=false;dispatch(&e);assert(globalMode&&level==eventBrightnessFromPercent(pct));}
 e.message=saveEvent("0",50);level=31;dispatch(&e);assert(!globalMode&&level==31);
 e.message=R"({"enabled":false,"brightness":0})";level=128;dispatch(&e);assert(!globalMode&&level==128);
 for(const char* bad:{"{}","[]",R"({"enabled":true,"brightness":256})",R"({"enabled":true,"brightness":-1})",R"({"enabled":true,"brightness":"50"})",R"({"enabled":true,"brightness":1.5})","{bad"}){int old=posts;e.message=bad;dispatch(&e);assert(posts==old);}
 DynamicJsonDocument d(128);JsonObject j=d.to<JsonObject>();int old=posts;run_action(ra::brt_global,&j);assert(posts==old);
 puts("PASS actual event dispatch + typed action + repaired dispatch: legacy mode-only; 0/1/50/100%; mode off preserves level; malformed no-op; demo unchanged");}
