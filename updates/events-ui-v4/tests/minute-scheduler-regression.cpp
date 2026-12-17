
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
unsigned long simMs=0;unsigned long millis(){return simMs;}
void actualLampThrottle(EVENT_MANAGER&events){
  static unsigned long wait_handlers;
  if (wait_handlers + 999U > millis())
      return;
  wait_handlers = millis();


events.events_handle();}
void poll(EVENT_MANAGER&m,time_t now){clockTime=now;m.events_handle();}
int main(int argc,char**argv){
 const time_t scheduled=1797523200;
 if(argc>1){
  EVENT_MANAGER m;DEV_EVENT e;e.event=4;e.message="1";e.raw_data=255;e.unixtime=1797350400;m.store.push_back(&e);
  for(simMs=0;simMs<=65000;++simMs){if(simMs>=1990&&simMs<=3110)continue;clockTime=scheduled-2+simMs/1000;actualLampThrottle(m);}
  assert(hits==1);puts("PASS actual 999ms throttle + minute handler: a 1.121s gap over 19:00:00 triggers exactly once at :01, never duplicates at next minute");return 0;
 }
 for(int firstSecond:{0,1,2,15,59}){
  EVENT_MANAGER m;DEV_EVENT e;e.unixtime=scheduled;e.raw_data=1;m.store.push_back(&e);int before=hits;
  poll(m,scheduled-1);assert(hits==before);
  for(int sec=firstSecond;sec<60;++sec){poll(m,scheduled+sec);poll(m,scheduled+sec);}
  assert(hits==before+1);poll(m,scheduled+60);assert(hits==before+1);
 }
 for(int firstSecond:{1,59}){
  EVENT_MANAGER m;DEV_EVENT e;e.unixtime=1797350400;e.raw_data=255;m.store.push_back(&e);int before=hits;
  poll(m,scheduled+firstSecond);poll(m,scheduled+59);poll(m,scheduled+60);assert(hits==before+1);
  poll(m,scheduled+86400+firstSecond);assert(hits==before+2);
 }
 {EVENT_MANAGER m;DEV_EVENT e;e.unixtime=scheduled;e.repeat=2;e.stopat=4;e.raw_data=1;m.store.push_back(&e);int before=hits;
  for(int minute=0;minute<7;++minute)for(int sec:{1,20,59})poll(m,scheduled+60*minute+sec);
  assert(hits==before+3);}
 for(int kind=0;kind<3;++kind){EVENT_MANAGER m;DEV_EVENT e;e.unixtime=kind==2?scheduled+60:scheduled-86400;e.isEnabled=kind!=0;e.raw_data=1;m.store.push_back(&e);int before=hits;poll(m,scheduled+1);assert(hits==before);}
 {EVENT_MANAGER m;DEV_EVENT e;e.unixtime=scheduled;e.raw_data=255;m.store.push_back(&e);int before=hits;poll(m,scheduled+61);assert(hits==before);}
 puts("PASS actual minute scheduler: first observed :00/:01/:02/:15/:59, one-shot and daily/all-weekdays, no per-minute duplicates, next day, repeat 2/window4, disabled/wrong weekday/future ignored, entirely skipped past minute not replayed");
}
