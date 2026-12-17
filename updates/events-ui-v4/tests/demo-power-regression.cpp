
#include <string>
#include <functional>
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <ArduinoJson.h>
using String=std::string;
unsigned long clockMs=1000;
unsigned long millis(){return clockMs;}unsigned long micros(){return clockMs*1000UL;}void yield(){}
#define ARDUINO_ARCH_ESP8266
#define _TASK_STD_FUNCTION
#define _TASK_SELF_DESTRUCT
#define _TASK_DEBUG
#include <TaskScheduler.h>
#define FPSTR(x) x
#define F(x) x
#define LOG(...)
#define ESP_USE_BUTTON
#define DEFAULT_DEMO_TIMER 60
#define FADE_TIME 100
using Interface=void;
const char*TCONST_ONflag="ONflag",*TCONST_Demo="Demo",*TCONST_DTimer="DTimer";
enum class LAMPMODE{MODE_OTA,MODE_ALARMCLOCK,MODE_NORMAL,MODE_RGBLAMP,MODE_DEMO};
enum SCHEDULER{T_ENABLE,T_DISABLE,T_RESET};
enum class ra{on,demo_next};
enum EFF_ENUM{EFF_WHITE_COLOR=1};
constexpr int SW_SPECIFIC=1,GPIO_NUM_NC=-1;
struct CRGB{static constexpr int Green=1;};
void digitalWrite(int,int){}
struct Fast{void setMaxPowerInVoltsAndMilliamps(int,int){}}FastLED;
struct ALARMTASK{static void stopAlarm(){}};
struct LEDFader{static LEDFader*getInstance(){static LEDFader f;return &f;}void fadelight(int,int,std::function<void()>cb){cb();}};
struct Emb{int configured=60;StaticJsonDocument<64>doc;JsonVariant paramVariant(const char*){doc["value"]=configured;return doc["value"];}}embui;
Scheduler ts;
void run_action(ra);
struct LAMP{
 struct{bool ONflag=false,isFaderON=false,dRand=true;}flags;
 struct{bool isOffAfterText=false,isStringPrinting=false;}lampState;
 struct{unsigned current=53;unsigned getEn(){return current;}}effects;
 LAMPMODE mode=LAMPMODE::MODE_NORMAL;
 Task*demoTask=nullptr;
 int fet_gpio=-1,fet_ll=1;
 unsigned storedEffect=17,curLimit=4000;int nextCalls=0,restoreCalls=0,texts=0,brightnessCalls=0;
 bool effectTimer=false;
 bool isLampOn(){return flags.ONflag;}LAMPMODE getMode(){return mode;}auto&getLampSettings(){return flags;}
 bool getFaderFlag(){return flags.isFaderON;}bool isAlarm(){return mode==LAMPMODE::MODE_ALARMCLOCK;}
 void setDRand(bool v){flags.dRand=v;}void brightness(int){++brightnessCalls;}
 void switcheffect(int,bool,unsigned en){effects.current=en;}
 void effectsTimer(SCHEDULER s,uint32_t=0){effectTimer=s==T_ENABLE;}
 void sendString(const char*,int,bool){++texts;}
 void restoreStored(){++restoreCalls;effects.current=storedEffect;}
 void changePower(bool);void startDemoMode(uint32_t=60);void startNormalMode(bool forceOff=false);void demoTimer(SCHEDULER,uint32_t=60);
}myLamp;
void resetAutoTimers(){myLamp.demoTimer(T_RESET);}
void set_onflag(Interface *interf, JsonObject *data){
    if (!data) return;
    bool newpower = (*data)[FPSTR(TCONST_ONflag)];  // TOGLE_STATE((*data)[FPSTR(TCONST_ONflag)], myLamp.isLampOn());
    if (newpower != myLamp.isLampOn()) {
        if (newpower) {
            // включаем через switcheffect, т.к. простого isOn недостаточно чтобы запустить фейдер и поменять яркость (при необходимости)
            myLamp.switcheffect(SW_SPECIFIC, myLamp.getFaderFlag(), myLamp.effects.getEn());
            myLamp.changePower(newpower);
#ifdef RESTORE_STATE
            save_lamp_flags();
#endif
#ifdef MP3PLAYER
            if(myLamp.getLampSettings().isOnMP3)
                mp3->setIsOn(true);
#endif
#if !defined(ESP_USE_BUTTON) && !defined(ENCODER)
            if(millis()<20000){        // 10 секунд мало, как показала практика, ставим 20
                Task *_t = new Task(
                    SHOWIP_DELAY * TASK_SECOND,
                    TASK_ONCE, [](){ myLamp.sendString(WiFi.localIP().toString().c_str(), CRGB::White); },
                    &ts, false, nullptr, nullptr, true);
                _t->enableDelayed();
            }
#endif
#ifdef EMBUI_USE_MQTT
            embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST_on), "1", true);
            embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST_mode), String(myLamp.getMode()), true);
            embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST__demo), String(myLamp.getMode()==LAMPMODE::MODE_DEMO?"1":"0"), true);
#endif
        } else {
            resetAutoTimers();              // автосохранение конфига будет отсчитываться от этого момента
            myLamp.changePower(false);
            Task *_t = new Task(300, TASK_ONCE,
                                [](){ // при выключении бывает эксепшен, видимо это слишком длительная операция, разносим во времени и отдаем управление
                #ifdef MP3PLAYER
                                mp3->setIsOn(false);
                #endif
                #ifdef RESTORE_STATE
                                save_lamp_flags(); // злобный баг, забыть передернуть флаги здесь)))), не вздумать убрать!!! Отлавливал его кучу времени
                #endif
                #ifdef EMBUI_USE_MQTT
                                embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST_on), "0", true);
                                embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST_mode), String(myLamp.getMode()), true);
                                embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST__demo), String(myLamp.getMode()==LAMPMODE::MODE_DEMO?"1":"0"), true);
                #endif
                                },
                                &ts, false, nullptr, nullptr, true);
            _t->enableDelayed();
        }
    }
}
void set_demoflag(Interface *interf, JsonObject *data){
    if (!data) return;
    resetAutoTimers();
    // Специально не сохраняем, считаю что демо при старте не должно запускаться
    bool newdemo = (*data)[FPSTR(TCONST_Demo)]; // TOGLE_STATE((*data)[FPSTR(TCONST_Demo)], (myLamp.getMode() == LAMPMODE::MODE_DEMO));
    // сохраняем если был выставлен дефайн
#ifdef RESTORE_STATE
    embui.var(FPSTR(TCONST_Demo), (*data)[FPSTR(TCONST_Demo)]);
#endif
    switch (myLamp.getMode()) {
        case LAMPMODE::MODE_OTA:
        case LAMPMODE::MODE_ALARMCLOCK:
        case LAMPMODE::MODE_NORMAL:
        case LAMPMODE::MODE_RGBLAMP:
            if(newdemo)
                myLamp.startDemoMode(embui.paramVariant(FPSTR(TCONST_DTimer)) | DEFAULT_DEMO_TIMER);
            break;
        case LAMPMODE::MODE_DEMO:
            if(newdemo)
                myLamp.startDemoMode(embui.paramVariant(FPSTR(TCONST_DTimer)) | DEFAULT_DEMO_TIMER);
            else
                myLamp.startNormalMode();
            break;
        default:;
    }
    myLamp.setDRand(myLamp.getLampSettings().dRand);
#ifdef EMBUI_USE_MQTT
    embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST_mode), String(myLamp.getMode()), true);
    embui.publish(String(FPSTR(TCONST_embui_pub_)) + FPSTR(TCONST__demo), String(myLamp.getMode()==LAMPMODE::MODE_DEMO? 1:0), true);
#endif
}
void run_action(ra action){
 if(action==ra::on){StaticJsonDocument<64>d;d[TCONST_ONflag]=true;JsonObject obj=d.as<JsonObject>();set_onflag(nullptr,&obj);}
 else{++myLamp.nextCalls;++myLamp.effects.current;}
}
void LAMP::changePower(bool flag) // флаг включения/выключения меняем через один метод
{
  ALARMTASK::stopAlarm();            // любая активность в интерфейсе - отключаем будильник
  if (flag == flags.ONflag) return;  // пропускаем холостые вызовы
  LOG(print, F("Lamp powering ")); LOG(println, flag ? F("On"): F("Off"));
  flags.ONflag = flag;

  if(mode == LAMPMODE::MODE_OTA)
    mode = LAMPMODE::MODE_NORMAL;

  if (flag){
#ifdef USE_STREAMING
    if (flags.isStream)
      Led_Stream::newStreamObj((STREAM_TYPE)embui.param(FPSTR(TCONST_stream_type)).toInt());
    if(!flags.isDirect || !flags.isStream)
#endif
    effectsTimer(T_ENABLE);
    if(mode == LAMPMODE::MODE_DEMO)
      demoTimer(T_ENABLE);
  } else  {
#ifdef USE_STREAMING
    Led_Stream::clearStreamObj();
#endif
    if(flags.isFaderON && !lampState.isOffAfterText){
      LEDFader::getInstance()->fadelight(0, FADE_TIME, std::bind(&LAMP::effectsTimer, this, SCHEDULER::T_DISABLE, 0));  // гасим эффект-процессор
    }
    else {
      brightness(0);
      effectsTimer(SCHEDULER::T_DISABLE);
    }
    lampState.isOffAfterText = false;
    lampState.isStringPrinting = false;
    demoTimer(T_DISABLE);     // гасим Демо-таймер
  }

  // установка сигнала в пин, управляющий MOSFET транзистором, соответственно состоянию вкл/выкл матрицы
  if (fet_gpio > static_cast<int>(GPIO_NUM_NC)){
    Task *_t = new Task(flags.isFaderON && !flags.ONflag ? 5*TASK_SECOND : 50, TASK_ONCE, // для выключения - отложенное переключение мосфета 5 секунд
      [this](){ digitalWrite(fet_gpio, (flags.ONflag ? fet_ll : !fet_ll)); },
      &ts, false, nullptr, nullptr, true);
    _t->enableDelayed();
  }

#ifdef DS18B20
    // восстанавливаем значение тока после включения. Так как значение 0 не работает в ограничителе тока по перегреву, 
    // то если ограничение тока установлено в 0, устанвливаем вместо него рассчетный максимум в 15.36А на 256 диодов (бред конечно, но нужно же хоть какое-то значение больше 0).
    setcurLimit(embui.param(FPSTR(TCONST_CLmt)).toInt() == 0 ? (mx.size() * 60) : embui.param(FPSTR(TCONST_CLmt)).toInt());
#endif
    FastLED.setMaxPowerInVoltsAndMilliamps(5, curLimit); // установка максимального тока БП, более чем актуально))). Проверил, без этого куска - ограничение по току не работает :)
}
void LAMP::startDemoMode(uint32_t tmout)
{
  LOG(println,F("Demo mode"));
  if(!isLampOn()) run_action(ra::on);       // "включаем" лампу
  if(mode == LAMPMODE::MODE_DEMO) {
    // OFF preserves MODE_DEMO but removes its task. Repair both power and
    // timer on a repeated positive command without restoring/reloading effect.
    demoTimer(T_ENABLE, tmout);
    return;
  }
  
  storedEffect = ((static_cast<EFF_ENUM>(effects.getEn()%256) == EFF_ENUM::EFF_WHITE_COLOR) ? storedEffect : effects.getEn()); // сохраняем предыдущий эффект, если только это не белая лампа
  mode = LAMPMODE::MODE_DEMO;
  demoTimer(T_ENABLE, tmout);
  sendString(String(F("- Demo ON -")).c_str(), CRGB::Green, false);
}
void LAMP::startNormalMode(bool forceOff)
{
  LOG(println,F("Normal mode"));
  if(forceOff)
    flags.ONflag=false;
  mode = LAMPMODE::MODE_NORMAL;
  demoTimer(T_DISABLE);
  restoreStored();
}
void LAMP::demoTimer(SCHEDULER action, uint32_t tmout){
  switch (action)
  {
  case SCHEDULER::T_DISABLE :
    delete demoTask;
    demoTask = nullptr;
    break;
  case SCHEDULER::T_ENABLE :
    if (!tmout && demoTask){
      delete demoTask;
      demoTask = nullptr;
      return;
    }
    if(demoTask){
      demoTask->setInterval(tmout * TASK_SECOND);
      return;
    }
    demoTask = new Task(tmout * TASK_SECOND, TASK_FOREVER, [](){run_action(ra::demo_next);}, &ts, false);    
    demoTask->enableDelayed();
    break;
  case SCHEDULER::T_RESET :
    if (isAlarm())
      ALARMTASK::stopAlarm(); // тут же сбросим и будильник
    if (mode==LAMPMODE::MODE_DEMO && demoTask)
      demoTask->restartDelayed();
    break;
  default:
    return;
  }
}
void action(const char*key,bool value){StaticJsonDocument<64>d;d[key]=value;JsonObject obj=d.as<JsonObject>();if(key==TCONST_Demo)set_demoflag(nullptr,&obj);else set_onflag(nullptr,&obj);}
void advance(unsigned ms){for(unsigned n=0;n<ms;n+=100){clockMs+=100;ts.execute();}}
int main(){
 for(bool fade:{false,true})for(int interval:{60,300,600}){
  myLamp.flags.isFaderON=fade;embui.configured=interval;
  action(TCONST_Demo,true);
  for(int i=0;i<20;++i){
   assert(myLamp.isLampOn()&&myLamp.mode==LAMPMODE::MODE_DEMO&&myLamp.demoTask&&myLamp.demoTask->isEnabled());
   action(TCONST_ONflag,false);assert(!myLamp.isLampOn()&&myLamp.mode==LAMPMODE::MODE_DEMO&&!myLamp.demoTask);
   advance(500);
   unsigned current=myLamp.effects.current,stored=myLamp.storedEffect;int texts=myLamp.texts,restores=myLamp.restoreCalls;
   action(TCONST_Demo,true);
   assert(myLamp.isLampOn()&&myLamp.demoTask&&myLamp.demoTask->isEnabled());
   assert(myLamp.demoTask->getInterval()==unsigned(interval)*1000UL);
   assert(myLamp.effects.current==current&&myLamp.storedEffect==stored&&myLamp.texts==texts&&myLamp.restoreCalls==restores);
   Task*task=myLamp.demoTask;action(TCONST_Demo,true);assert(myLamp.demoTask==task&&myLamp.effects.current==current);
  }
  // Lost timer while already on: repeated DEMO=1 repairs it too.
  myLamp.demoTimer(T_DISABLE);assert(myLamp.isLampOn());action(TCONST_Demo,true);assert(myLamp.demoTask&&myLamp.demoTask->isEnabled());
  int before=myLamp.nextCalls;advance(interval*1000U);assert(myLamp.nextCalls==before+1);
  action(TCONST_Demo,false);assert(myLamp.mode==LAMPMODE::MODE_NORMAL&&!myLamp.demoTask&&myLamp.isLampOn());
 }
 // User's workaround: OFF -> ON at 19:00 -> DEMO at 19:01.
 for(auto initial:{LAMPMODE::MODE_NORMAL,LAMPMODE::MODE_DEMO}){
  myLamp.mode=initial;action(TCONST_ONflag,false);advance(500);
  action(TCONST_ONflag,true);assert(myLamp.isLampOn());advance(60000);
  action(TCONST_Demo,true);assert(myLamp.isLampOn()&&myLamp.mode==LAMPMODE::MODE_DEMO&&myLamp.demoTask&&myLamp.demoTask->isEnabled());
 }
 myLamp.demoTimer(T_DISABLE);advance(500);
 assert(!ts.iFirst);
 puts("PASS actual UI on/demo + changePower/startDemoMode/demoTimer + real TaskScheduler: 120 OFF/DEMO cycles, fade on/off, 60/300/600s, repeated positive commands retain effect/task, missing timer repaired, DEMO=0, ON then DEMO one minute later, no residual tasks");
}
