
#include <ArduinoJson.h>
#include <string>
#include <vector>
#include <cassert>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#define F(x) x
#define PSTR(x) x
#define LOG(...)
using String=std::string;
String disk;
struct File{
 size_t write(uint8_t c){disk+=char(c);return 1;}
 size_t write(const uint8_t*p,size_t n){disk.append((const char*)p,n);return n;}
 void print(const char*p){disk+=p;}
 void flush(){}void close(){}
 void printf_P(const char*fmt,...){char buf[1024];va_list a;va_start(a,fmt);vsnprintf(buf,sizeof(buf),fmt,a);va_end(a);disk+=buf;}
};
struct FS{bool begin(){return true;}File open(const char*,const char*){disk.clear();return File();}}LittleFS;
time_t clockTime=1700000040;
tm* localtime_r(const time_t*t,tm*out){*out=*localtime(t);return out;}
struct TimeProcessor{static const time_t*now(){return &clockTime;}static bool seconds00(){return clockTime%60==0;}};
struct DEV_EVENT{bool isEnabled=true;time_t unixtime=clockTime;unsigned raw_data=255,event=3,repeat=0,stopat=0;String message;};
int hits=0;
struct EVENT_MANAGER{
 std::vector<DEV_EVENT*> store;std::vector<DEV_EVENT*> *events=&store;
 time_t lastHandledMinute=0;bool hasHandledMinute=false;
 void(*cb_func)(DEV_EVENT*)=[](DEV_EVENT*){++hits;};
 void check_event(DEV_EVENT*);void saveConfig(const char*cfg=nullptr);void events_handle();
};
void EVENT_MANAGER::saveConfig(const char *cfg)
{
    if(LittleFS.begin()){
        File configFile;
        if(cfg == nullptr)
            configFile = LittleFS.open(F("/events_config.json"), "w"); // PSTR("w") использовать нельзя, будет исключение!
        else
            configFile = LittleFS.open(cfg, "w"); // PSTR("w") использовать нельзя, будет исключение!
        configFile.print("[");
        
        LOG(println, F("Save events config"));
        bool firstLine=true;
        DEV_EVENT *next;
        for(unsigned i=0;i<events->size();i++){
            next = (*events)[i];
            LOG(printf_P, PSTR("%s{\"raw\":%u,\"ut\":%llu,\"ev\":%u,\"rp\":%u,\"sa\":%u,\"msg\":\"%s\"}"),
                (!firstLine?",":""), next->raw_data, (unsigned long long)next->unixtime, next->event, next->repeat, next->stopat, next->message.c_str());
            if (!firstLine) configFile.print(",");
            // Serialize the message as a JSON string: nested JSON, quotes,
            // newlines and backslashes must survive save/load unchanged.
            configFile.printf_P(PSTR("{\"raw\":%u,\"ut\":%llu,\"ev\":%u,\"rp\":%u,\"sa\":%u,\"msg\":"),
                next->raw_data, (unsigned long long)next->unixtime, next->event, next->repeat, next->stopat);
            DynamicJsonDocument messageDoc(32 + next->message.length());
            messageDoc.set(next->message.c_str());
            serializeJson(messageDoc, configFile);
            configFile.print("}");
            firstLine=false;
        }
        configFile.print("]");
        configFile.flush();
        configFile.close();
        LOG(println, F("\nSave events config"));
    }
}
void EVENT_MANAGER::events_handle()
{
    // Process the current observed minute once, without requiring second :00.
    // Entirely unobserved past minutes are deliberately not replayed here.
    const time_t currentMinute = *TimeProcessor::now() / 60;
    if (hasHandledMinute && currentMinute == lastHandledMinute) return;
    hasHandledMinute = true;
    lastHandledMinute = currentMinute;
    for(unsigned i=0;i<events->size();i++){
        check_event((*events)[i]);
    }
}
void EVENT_MANAGER::check_event(DEV_EVENT *event)
{
    if(!event->isEnabled || cb_func==nullptr) return;
    if(event->unixtime > *TimeProcessor::now() ) return;

    time_t _now = *(TimeProcessor::now());
    // One-shot events also run on the first observed second of their minute.
    // The UI stores :00; an observed :01 must not lose that scheduled action.
    if(event->unixtime / 60 == _now / 60)
    {
        cb_func(event); // сработало событие
        return;
    }

    struct tm t;
    tm *tme=&t;
    localtime_r(&(event->unixtime), tme);
    //LOG(printf_P, PSTR("%d %d\n"),current_time, eventtime);
    const tm* tm = localtime(&_now);

    // если сегодня + периодический
    if(event->repeat && event->unixtime <= _now && tm->tm_yday == tme->tm_yday){
        //LOG(printf_P, PSTR("%d %d\n"),hour(current_time)*60+minute(current_time), event->repeat);
        int tmdiff = ( tm->tm_hour * 60 + tm->tm_min )-( tme->tm_hour * 60 + tme->tm_min ); 
        if(tmdiff>=0 && !(tmdiff%event->repeat)){
            if(((tm->tm_hour * 60 + tm->tm_min)<=(tme->tm_hour * 60 + tme->tm_min + event->stopat)) || !event->stopat){ // еще не вышли за ограничения окончания события или его нет
                cb_func(event); // сработало событие
                return;
            }
        }
    }
    //uint8_t cur_day = tm->tm_wday-1; // 1 == Sunday
    uint8_t cur_day = tm->tm_wday; // 1 == Sunday
    if(!cur_day) cur_day = 7; // 7 = Sunday
    if((event->raw_data>>cur_day)&1) { // обрабатывать сегодня
        if(event->unixtime<=_now){ // время события было раньше/равно текущего
            //LOG(printf_P, PSTR("%d %d\n"),hour(current_time)*60+minute(current_time), event->repeat);
            if(tm->tm_hour==tme->tm_hour && tm->tm_min==tme->tm_min){ // точное совпадение
                cb_func(event); // сработало событие
                return;
            }
            if(event->repeat && tm->tm_hour>=tme->tm_hour){ // периодический в сегодняшний день
                int tmdiff = ( tm->tm_hour * 60 + tm->tm_min )-( tme->tm_hour * 60 + tme->tm_min ); 
                if(tmdiff>=0 && !(tmdiff%event->repeat)){
                    if(((tm->tm_hour * 60 + tm->tm_min)<=(tme->tm_hour * 60 + tme->tm_min+event->stopat)) || !event->stopat){ // еще не вышли за ограничения окончания события или его нет
                        cb_func(event); // сработало событие
                        return;
                    }
                }
            }
        }
    }
}
int main(){
 EVENT_MANAGER manager;
 std::vector<String> messages={"1","0","",R"({"enabled":true,"brightness":128})",R"({'alarmP':'10','alarmT':'10','msg':''})","text \"quoted\" \\ path\nnew line\r\ttab",u8"Рассвет: Димина лампа",R"({"alarmP":5,"alarmT":5,"msg":"don't \"stop\""})"};
 std::vector<DEV_EVENT> items(messages.size());
 for(size_t i=0;i<messages.size();++i){items[i].message=messages[i];manager.store.push_back(&items[i]);}
 manager.saveConfig();DynamicJsonDocument doc(8192);assert(!deserializeJson(doc,disk));
 assert(doc.size()==messages.size());
 for(size_t i=0;i<messages.size();++i){assert(doc[i]["msg"].as<String>()==messages[i]);assert(doc[i]["ut"].as<time_t>()==items[i].unixtime);}
 String before=disk;manager.saveConfig();assert(before==disk);
 manager.store.resize(1);manager.store[0]->unixtime=clockTime;
 manager.events_handle();manager.events_handle();assert(hits==1);
 ++clockTime;manager.events_handle();assert(hits==1);
 clockTime+=59;manager.store[0]->unixtime=clockTime;manager.events_handle();manager.events_handle();assert(hits==2);
 puts("PASS actual saveConfig round-trip: legacy/new nested JSON, quotes, apostrophes, backslash, CR/LF/tab, UTF-8; actual event handler one dispatch per :00 timestamp");
}
