
#include <string>
#include <vector>
#include <cstdio>
#include <cassert>
#include <cstring>
#include <ctime>
#include <stdexcept>
#include <algorithm>
#include <ArduinoJson.h>
uint32_t clockMs=1000;int wallShift=0;
unsigned long millis(){return clockMs;}
unsigned long micros(){return clockMs*1000UL;}
void delay(unsigned long){}
void yield(){}
#define ARDUINO_ARCH_ESP8266
#define _TASK_STD_FUNCTION
#define _TASK_SELF_DESTRUCT
#define _TASK_DEBUG
#define _TASK_EXPOSE_CHAIN
#include <TaskScheduler.h>
Scheduler ts;
struct String:std::string{
 using std::string::string;using std::string::operator=;
 String(const char *p):std::string(p?p:""){}
 String(std::string s):std::string(s){}
 bool isEmpty()const{return empty();}
 void replace(const char *a,const char *b){size_t p=0;while((p=find(a,p))!=npos){std::string::replace(p,strlen(a),b);p+=strlen(b);}}
};
#define FPSTR(x) x
#define F(x) x
#define PSTR(x) x
#define LOG(...)
#define MAX_BRIGHTNESS 255
#define DEFAULT_DEMO_TIMER 60
#define DAWN_BRIGHT 200
#define PRINT_ALARM_TIME
const char *TCONST_alarmP="alarmP",*TCONST_alarmT="alarmT",*TCONST_msg="msg",*TCONST_lV="lV",*TCONST_afS="afS",*TCONST_sT="sT",*TCONST_DTimer="DTimer";
long map(long v,long a,long b,long c,long d){if(b==a)throw std::runtime_error("division by zero");return (v-a)*(d-c)/(b-a)+c;}
template<class A,class B,class C> A constrain(A x,B low,C high){return x<low?A(low):(x>high?A(high):x);}
enum class LAMPMODE{MODE_NORMAL,MODE_DEMO,MODE_ALARMCLOCK,MODE_RGBLAMP};
enum ALARM_SOUND_TYPE{AT_RANDOM};
enum SCHEDULER{T_DISABLE,T_ENABLE,T_RESET};
constexpr int GPIO_NUM_NC=-1;
std::vector<std::pair<int,int>> pins;
void digitalWrite(int pin,int value){pins.push_back({pin,value});}
struct CHSV{uint8_t h=0,s=0,v=0;CHSV()=default;CHSV(int a,int b,int c):h(a),s(b),v(c){}};
using CRGB=CHSV;
std::vector<CRGB> mx(198);
void hsv2rgb_rainbow(CHSV a,CRGB&b){b=a;}
struct Fast{void clear(){for(auto &p:mx)p=CHSV();}void show(){}}FastLED;
struct TimeProcessor{
 static const time_t* now(){static time_t n;n=1700000000+uint64_t(clockMs)/1000+wallShift;return &n;}
 static bool seconds00(){return localtime(now())->tm_sec==0;}
};
struct Emb{TimeProcessor timeProcessor;int configuredTimer=120;StaticJsonDocument<64> config;JsonVariant paramVariant(const char*){config["value"]=configuredTimer;return config["value"];}}embui;
struct LAMP{
 struct {bool dawnFlag=false;}state;
 struct {bool limitAlarmVolume=true;ALARM_SOUND_TYPE alarmSound=ALARM_SOUND_TYPE::AT_RANDOM;}settings;
 LAMPMODE mode=LAMPMODE::MODE_NORMAL,stored=mode;
 bool on=false,effects=false,demo=false;int p=5,t=5,brightness=128,timer=0,texts=0;
 int fet_gpio=-1,fet_ll=1,aux_gpio=-1,aux_ll=1;
 void setMode(LAMPMODE m){if(mode!=m)stored=mode;mode=m;}
 LAMPMODE getMode(){return mode;}LAMPMODE getStoredMode(){return stored;}
 auto&getLampState(){return state;}auto&getLampSettings(){return settings;}
 uint8_t getAlarmP(){return p;}uint8_t getAlarmT(){return t;}
 bool isLampOn(){return on;}
 int getLampBrightness(){return 128;}
 void setBrightness(int v,bool,bool){brightness=v;}
 void effectsTimer(SCHEDULER s){effects=s==T_ENABLE;}
 void demoTimer(SCHEDULER s,uint32_t timeout=DEFAULT_DEMO_TIMER){demo=s==T_ENABLE;timer=timeout;}
 void sendStringToLamp(const char*,CRGB,bool){++texts;}
};
/*
Copyright © 2020 Dmytro Korniienko (kDn)
JeeUI2 lib used under MIT License Copyright (c) 2019 Marsel Akhkamov

    This file is part of FireLamp_JeeUI.

    FireLamp_JeeUI is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    FireLamp_JeeUI is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with FireLamp_JeeUI.  If not, see <https://www.gnu.org/licenses/>.

  (Этот файл — часть FireLamp_JeeUI.

   FireLamp_JeeUI - свободная программа: вы можете перераспространять ее и/или
   изменять ее на условиях Стандартной общественной лицензии GNU в том виде,
   в каком она была опубликована Фондом свободного программного обеспечения;
   либо версии 3 лицензии, либо (по вашему выбору) любой более поздней
   версии.

   FireLamp_JeeUI распространяется в надежде, что она будет полезной,
   но БЕЗО ВСЯКИХ ГАРАНТИЙ; даже без неявной гарантии ТОВАРНОГО ВИДА
   или ПРИГОДНОСТИ ДЛЯ ОПРЕДЕЛЕННЫХ ЦЕЛЕЙ. Подробнее см. в Стандартной
   общественной лицензии GNU.

   Вы должны были получить копию Стандартной общественной лицензии GNU
   вместе с этой программой. Если это не так, см.
   <https://www.gnu.org/licenses/>.)
*/

/* 

    Будильник-рассвет


*/

#pragma once


class ALARMTASK : public Task {
public:
    CHSV dawnColorMinus[6];                                            // цвет "рассвета"
    uint8_t dawnCounter = 0;                                           // счётчик первых шагов будильника
    uint32_t startmillis = 0;

    typedef struct {
        uint8_t alarmP;
        uint8_t alarmT;
        String msg;
        bool isStartSnd;
        bool isLimitVol;
        ALARM_SOUND_TYPE type;

        void clear() { alarmP = 5; alarmT = 5; msg=""; isStartSnd = true; isLimitVol = true; type = ALARM_SOUND_TYPE::AT_RANDOM; }
    } ALARM_DATA;
    
    ALARM_DATA curAlarm;
    LAMP *lamp;             // куда же без лампы, блин 8-0
    static ALARMTASK *alarmTask;
    ALARMTASK() = delete;

    void initAlarm(const char *value = nullptr);

public:
    static uint8_t normalizeDuration(int minutes) {
        return minutes < 1 ? 1 : (minutes > 15 ? 15 : minutes);
    }
    ALARMTASK(Scheduler* aS, LAMP *_l, const char *value = nullptr)
        : Task(TASK_SECOND, TASK_FOREVER, [](){ ALARMTASK::alarmWorker(); }, aS, false, nullptr, nullptr, false)
    {
        lamp = _l;
        alarmTask = this;
        initAlarm(value);
        enableDelayed();
    }

    static inline ALARMTASK *getInstance() {return alarmTask;}
    static void startAlarm(LAMP *_lamp, const char *value = nullptr);

    static void stopAlarm();

    // обработчик будильника "рассвет"
    static void alarmWorker();
};

ALARMTASK *ALARMTASK::alarmTask=nullptr;
/*
Copyright © 2020 Dmytro Korniienko (kDn)
JeeUI2 lib used under MIT License Copyright (c) 2019 Marsel Akhkamov

    This file is part of FireLamp_JeeUI.

    FireLamp_JeeUI is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    FireLamp_JeeUI is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with FireLamp_JeeUI.  If not, see <https://www.gnu.org/licenses/>.

  (Этот файл — часть FireLamp_JeeUI.

   FireLamp_JeeUI - свободная программа: вы можете перераспространять ее и/или
   изменять ее на условиях Стандартной общественной лицензии GNU в том виде,
   в каком она была опубликована Фондом свободного программного обеспечения;
   либо версии 3 лицензии, либо (по вашему выбору) любой более поздней
   версии.

   FireLamp_JeeUI распространяется в надежде, что она будет полезной,
   но БЕЗО ВСЯКИХ ГАРАНТИЙ; даже без неявной гарантии ТОВАРНОГО ВИДА
   или ПРИГОДНОСТИ ДЛЯ ОПРЕДЕЛЕННЫХ ЦЕЛЕЙ. Подробнее см. в Стандартной
   общественной лицензии GNU.

   Вы должны были получить копию Стандартной общественной лицензии GNU
   вместе с этой программой. Если это не так, см.
   <https://www.gnu.org/licenses/>.)
*/



void ALARMTASK::initAlarm(const char *value){
    String buf(value ? value : "");
    DynamicJsonDocument doc(1024);
    if (deserializeJson(doc,buf)) {
        buf.replace("'","\""); // legacy event format only
        deserializeJson(doc,buf);
    }
    curAlarm.alarmP = normalizeDuration(doc[FPSTR(TCONST_alarmP)].isNull() ? lamp->getAlarmP() : doc[FPSTR(TCONST_alarmP)].as<int>());
    curAlarm.alarmT = normalizeDuration(doc[FPSTR(TCONST_alarmT)].isNull() ? lamp->getAlarmT() : doc[FPSTR(TCONST_alarmT)].as<int>());
    curAlarm.msg = doc.containsKey(FPSTR(TCONST_msg)) ? doc[FPSTR(TCONST_msg)].as<std::string>() : String("");
    curAlarm.isLimitVol = doc.containsKey(FPSTR(TCONST_lV)) ? doc[FPSTR(TCONST_lV)].as<std::string>()=="1" : lamp->getLampSettings().limitAlarmVolume;
    curAlarm.isStartSnd = doc.containsKey(FPSTR(TCONST_afS)) ? doc[FPSTR(TCONST_afS)].as<std::string>()=="1" : true;
    curAlarm.type = (ALARM_SOUND_TYPE)(doc.containsKey(FPSTR(TCONST_sT)) ? doc[FPSTR(TCONST_sT)].as<uint8_t>() : lamp->getLampSettings().alarmSound);

    lamp->getLampState().dawnFlag = false;
    lamp->setMode(LAMPMODE::MODE_ALARMCLOCK);
    lamp->demoTimer(T_DISABLE);     // гасим Демо-таймер
    #ifdef USE_STREAMING
    if(!lamp->getLampSettings().isDirect || !lamp->getLampSettings().isStream)
    #endif
    lamp->effectsTimer(T_ENABLE);
    #ifdef MP3PLAYER
    if(curAlarm.isStartSnd){
        mp3->setAlarm(true);
        mp3->StartAlarmSoundAtVol(curAlarm.type, 1); // запуск звука будильника c минимальной громкости
    } else {
        mp3->setAlarm(false); // здесь будет стоп музыки
    }
    #endif

    // gpio that controls FET pin
    if (lamp->fet_gpio > static_cast<int>(GPIO_NUM_NC)){
        digitalWrite(lamp->fet_gpio, lamp->fet_ll);
    }
    // gpio that controls AUX/Alarm pin
    if (lamp->aux_gpio > static_cast<int>(GPIO_NUM_NC)){
        digitalWrite(lamp->aux_gpio, lamp->aux_ll);
    }
}

void ALARMTASK::startAlarm(LAMP *_lamp, const char *value){
    if (!_lamp) return;
    // Reuse one disabled task: this scheduler does not reap a task merely
    // because its callback returns, and deleting it in its own callback is unsafe.
    if (ALARMTASK::getInstance()) {
        stopAlarm();
        alarmTask->lamp = _lamp;
        alarmTask->initAlarm(value);
        alarmTask->enableDelayed();
    } else {
        new ALARMTASK(&ts, _lamp, value);
    }
}

void ALARMTASK::stopAlarm(){
    if (!ALARMTASK::getInstance() || !alarmTask->isEnabled()) return;
    alarmTask->disable(); // no callback or deferred self-delete; reusable singleton
    LAMP *lamp = alarmTask->lamp;

    lamp->getLampState().dawnFlag = false;
    // Restore power output to the actual lamp state; release alarm output.
    if (lamp->fet_gpio > static_cast<int>(GPIO_NUM_NC)){
        digitalWrite(lamp->fet_gpio, lamp->isLampOn() ? lamp->fet_ll : !lamp->fet_ll);
    }
    if (lamp->aux_gpio > static_cast<int>(GPIO_NUM_NC)){
        digitalWrite(lamp->aux_gpio, !lamp->aux_ll);
    }
    if (lamp->getMode() != LAMPMODE::MODE_ALARMCLOCK) return;

    lamp->setMode(lamp->getStoredMode() != LAMPMODE::MODE_ALARMCLOCK ? lamp->getStoredMode() : LAMPMODE::MODE_NORMAL); // возвращаем предыдущий режим
    #ifdef MP3PLAYER
    mp3->setAlarm(false);
    Task *_t = new Task(300, TASK_ONCE, nullptr, &ts, false, nullptr, [lamp](){
        mp3->RestoreVolume(); // восстановить уровень громкости
        if(lamp->isLampOn())
            mp3->playEffect(mp3->getCurPlayingNb(),"");
    }, true);
    _t->enableDelayed();
    ALARMTASK::getInstance()->curAlarm.clear(); // очистить сообщение выводимое на лампу в будильнике
    #endif

    LOG(printf_P, PSTR("Отключение будильника рассвет, ONflag=%d\n"), lamp->isLampOn());
    //lamp->brightness(lamp->getNormalizedLampBrightness());
    lamp->setBrightness(lamp->getLampBrightness(), false, false);
    if (!lamp->isLampOn()) {
        lamp->effectsTimer(T_DISABLE);
        FastLED.clear();
        FastLED.show();
    } else if(lamp->getMode()==LAMPMODE::MODE_DEMO)
        lamp->demoTimer(T_ENABLE, embui.paramVariant(FPSTR(TCONST_DTimer)) | DEFAULT_DEMO_TIMER); // restore configured interval
}

void ALARMTASK::alarmWorker(){
    if (!ALARMTASK::getInstance() || !alarmTask->isEnabled()) return;
    LAMP *lamp = alarmTask->lamp;

    if (lamp->getMode() != LAMPMODE::MODE_ALARMCLOCK){
        stopAlarm();
        return;
    }

    // проверка рассвета, первый вход в функцию
    if (!lamp->getLampState().dawnFlag){
        ALARMTASK::getInstance()->startmillis = millis();
        memset(ALARMTASK::getInstance()->dawnColorMinus,0,sizeof(dawnColorMinus));
        ALARMTASK::getInstance()->dawnCounter = 0;
        FastLED.clear();
        lamp->setBrightness(MAX_BRIGHTNESS, false, false);
        // величина рассвета 0-255
        int16_t dawnPosition = map((millis()-ALARMTASK::getInstance()->startmillis)/1000,0,ALARMTASK::getInstance()->curAlarm.alarmP*60,0,255); // 0...curAlarm.alarmP*60 секунд приведенные к 0...255
        dawnPosition = constrain(dawnPosition, 0, 255);
        ALARMTASK::getInstance()->dawnColorMinus[0] = CHSV(map(dawnPosition, 0, 255, 10, 35),
            map(dawnPosition, 0, 255, 255, 170),
            map(dawnPosition, 0, 255, 10, DAWN_BRIGHT)
        );
        lamp->getLampState().dawnFlag = true;
    }

    if (((millis() - ALARMTASK::getInstance()->startmillis) / 1000 > (((uint32_t)(ALARMTASK::getInstance()->curAlarm.alarmP) + ALARMTASK::getInstance()->curAlarm.alarmT) * 60UL+30U))) {
        // рассвет закончился
        stopAlarm();
        return;
    }

    //EVERY_N_SECONDS(1){
    if (embui.timeProcessor.seconds00()) {
        CRGB letterColor;
        hsv2rgb_rainbow(ALARMTASK::getInstance()->dawnColorMinus[0], letterColor); // конвертация цвета времени, с учетом текущей точки рассвета
        if(!ALARMTASK::getInstance()->curAlarm.msg.isEmpty() && ALARMTASK::getInstance()->curAlarm.msg != "-") {
            lamp->sendStringToLamp(ALARMTASK::getInstance()->curAlarm.msg.c_str(), letterColor, true);
        } else {
#ifdef PRINT_ALARM_TIME
#ifdef MP3PLAYER
        if(mp3->isAlarm()) // если отложенный звук будильника, то время тоже не выводим, т.к. может быть включено озвучивание
#endif
            if(ALARMTASK::getInstance()->curAlarm.msg != "-") // отключение вывода по спец. символу "минус"
                lamp->sendStringToLamp(String(F("%TM")).c_str(), letterColor, true);
#endif
        }
    } else if(!(localtime(TimeProcessor::now())->tm_sec%6)){ // проверка рассвета каждые 6 секунд, кроме 0 секунды
        // величина рассвета 0-255
        int16_t dawnPosition = map((millis()-ALARMTASK::getInstance()->startmillis)/1000,0,ALARMTASK::getInstance()->curAlarm.alarmP*60,0,255); // 0...300 секунд приведенные к 0...255
        dawnPosition = constrain(dawnPosition, 0, 255);

#ifdef MP3PLAYER
        //LOG(println, dawnPosition);
        if(ALARMTASK::getInstance()->curAlarm.isStartSnd)
            mp3->setTempVolume(map(dawnPosition,0,255,1,(ALARMTASK::getInstance()->curAlarm.isLimitVol ? mp3->getVolume() : 30))); // наростание громкости
        else if(dawnPosition==255 && !ALARMTASK::getInstance()->curAlarm.isStartSnd && !mp3->isAlarm()){
            mp3->setAlarm(true);
            mp3->StartAlarmSoundAtVol(ALARMTASK::getInstance()->curAlarm.type, mp3->getVolume()); // запуск звука будильника
        }
#endif
        
        ALARMTASK::getInstance()->dawnColorMinus[0] = CHSV(map(dawnPosition, 0, 255, 10, 35),
        map(dawnPosition, 0, 255, 255, 170),
        map(dawnPosition, 0, 255, 10, DAWN_BRIGHT)
        );
        if (alarmTask->dawnCounter < 6) ++alarmTask->dawnCounter; // saturate; only the first six steps matter

        for (uint8_t i = sizeof(dawnColorMinus) / sizeof(CHSV) - 1; i > 0U; i--){
            ALARMTASK::getInstance()->dawnColorMinus[i]=((ALARMTASK::getInstance()->dawnCounter > i)?ALARMTASK::getInstance()->dawnColorMinus[i-1]:ALARMTASK::getInstance()->dawnColorMinus[i]);
        }
    }
    //}

    int cnt{0};
    for (auto i = mx.begin(); i != mx.end(); ++i) {
        *i = ALARMTASK::getInstance()->dawnColorMinus[cnt%(sizeof(dawnColorMinus)/sizeof(CHSV))];
        ++cnt;
    }

}

int tasks(){int n=0;for(Task*p=ts.iFirst;p;p=p->iNext)++n;return n;}
int enabled(){int n=0;for(Task*p=ts.iFirst;p;p=p->iNext)if(p->isEnabled())++n;return n;}
void tick(){clockMs+=1000;ts.execute();}
void stopAndClean(){ALARMTASK::stopAlarm();while(ts.iFirst)delete ts.iFirst;ALARMTASK::alarmTask=nullptr;}
int main(int argc,char**argv){
 bool patched=argc>1&&std::string(argv[1])=="patched";
 LAMP l;
 ALARMTASK::startAlarm(&l,R"({"alarmP":0,"alarmT":0})");
 bool zero=false;try{tick();}catch(const std::exception&){zero=true;}
 printf("zero duration division-by-zero: %s\n",zero?"YES":"NO");
 if(patched){assert(!zero);assert(ALARMTASK::getInstance()->curAlarm.alarmP==1);assert(ALARMTASK::getInstance()->curAlarm.alarmT==1);}
 stopAndClean();
 for(int i=0;i<100;i++){ALARMTASK::startAlarm(&l);tick();ALARMTASK::stopAlarm();}
 printf("100 start/stop cycles: registered=%d enabled=%d\n",tasks(),enabled());
 if(patched){assert(tasks()==1);assert(enabled()==0);}
 stopAndClean();
 if(!patched)return 0;
 for(const char* msg:{"", "{bad", "{}", "{'alarmP':'10','alarmT':'10','msg':'-'}",R"({"alarmP":-1,"alarmT":999})",R"({"alarmP":"no","alarmT":null})"}){
  ALARMTASK::startAlarm(&l,msg);tick();auto*a=ALARMTASK::getInstance();assert(a->curAlarm.alarmP>=1&&a->curAlarm.alarmP<=15&&a->curAlarm.alarmT>=1&&a->curAlarm.alarmT<=15);ALARMTASK::stopAlarm();assert(!enabled());
 }
 ALARMTASK::startAlarm(&l,R"({"alarmP":5,"alarmT":5,"msg":"don't \"stop\""})");tick();assert(ALARMTASK::getInstance()->curAlarm.msg=="don't \"stop\"");ALARMTASK::stopAlarm();
 for(bool on:{false,true})for(int active:{0,1}){
  l.on=on;l.mode=LAMPMODE::MODE_NORMAL;l.fet_gpio=12;l.aux_gpio=13;l.fet_ll=active;l.aux_ll=active;pins.clear();
  ALARMTASK::startAlarm(&l);assert(pins[0]==std::make_pair(12,active));assert(pins[1]==std::make_pair(13,active));
  ALARMTASK::stopAlarm();assert(pins[2]==std::make_pair(12,on?active:!active));assert(pins[3]==std::make_pair(13,int(!active)));
 }
 l.fet_gpio=-1;l.aux_gpio=-1;
 for(bool on:{false,true})for(bool demo:{false,true})for(int minutes:{1,5,15}){
  l.on=on;l.mode=demo?LAMPMODE::MODE_DEMO:LAMPMODE::MODE_NORMAL;l.demo=demo;l.effects=on;
  String msg="{\"alarmP\":"+std::to_string(minutes)+",\"alarmT\":"+std::to_string(minutes)+",\"msg\":\"-\"}";
  ALARMTASK::startAlarm(&l,msg.c_str());tick();uint32_t start=clockMs;
  int prev=0;int checks=0;
  while(enabled()){
   tick();if(enabled()){assert(mx[0].v>=prev);assert(mx[0].v<=DAWN_BRIGHT);prev=mx[0].v;++checks;}
   assert(uint32_t(clockMs-start)<(2*minutes*60+40)*1000U);
  }
  assert(uint32_t(clockMs-start)==uint32_t((2*minutes*60+31)*1000));
  assert(l.mode==(demo?LAMPMODE::MODE_DEMO:LAMPMODE::MODE_NORMAL));assert(l.on==on);assert(l.brightness==128);
  if(on&&demo){assert(l.demo);assert(l.timer==120);}else if(!on){assert(!l.effects);for(auto p:mx)assert(p.v==0);}
 }
 for(int interval:{60,255,256,300,600}){
  embui.configuredTimer=interval;l.on=true;l.mode=LAMPMODE::MODE_DEMO;
  ALARMTASK::startAlarm(&l,R"({"alarmP":1,"alarmT":1,"msg":"-"})");tick();
  for(int n=0;n<160;n++){if(n==20)wallShift+=3601;if(n==40)wallShift-=3601;tick();}
  assert(!enabled()&&l.mode==LAMPMODE::MODE_DEMO&&l.demo&&l.timer==interval&&l.brightness==128);
 }
 ALARMTASK::startAlarm(&l,R"({"alarmP":15,"alarmT":15,"msg":"-"})");tick();
 for(int n=0;n<1900&&enabled();n++)tick();assert(ALARMTASK::getInstance()->dawnCounter<=6);
 l.on=true;l.mode=LAMPMODE::MODE_NORMAL;
 ALARMTASK::startAlarm(&l,R"({"alarmP":1,"alarmT":1,"msg":"test"})");tick();
 int before=l.texts;for(int n=0;n<70;n++)tick();assert(l.texts>before);
 l.mode=LAMPMODE::MODE_RGBLAMP;tick();assert(!enabled()&&!l.state.dawnFlag);assert(l.mode==LAMPMODE::MODE_RGBLAMP);
 clockMs=0xffffe000U;l.mode=LAMPMODE::MODE_NORMAL;
 ALARMTASK::startAlarm(&l,R"({"alarmP":1,"alarmT":1,"msg":"-"})");tick();
 for(int n=0;n<160;n++)tick();assert(!enabled());
 assert(tasks()==1);
 puts("PASS actual alarm+real TaskScheduler: malformed/legacy/zero inputs, 100 restart cycles, all 1/5/15-min durations, off/on and demo restoration, monotonic brightness, 30-minute counter, text, external mode exit, uint32 millis wrap");
 stopAndClean();
}
