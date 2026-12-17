
#include <cstdint>
#include <functional>
#include <cassert>
#include <cstdio>
#define ARDUINO_ARCH_ESP8266
#define _TASK_STD_FUNCTION
#define _TASK_SELF_DESTRUCT
#define _TASK_DEBUG
unsigned long clockMs=1000;
unsigned long millis(){return clockMs;}unsigned long micros(){return clockMs*1000;}void yield(){}
#include <TaskScheduler.h>
Scheduler ts;
enum SCHEDULER{T_ENABLE,T_DISABLE,T_RESET};enum class LAMPMODE{MODE_NORMAL,MODE_DEMO};enum class ra{demo_next};
int changes=0;void run_action(ra){++changes;}
struct ALARMTASK{static void stopAlarm(){assert(false);}};
struct LAMP{Task*demoTask=nullptr;LAMPMODE mode=LAMPMODE::MODE_DEMO;bool isAlarm(){return false;}void demoTimer(SCHEDULER,uint32_t tmout=60);};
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

int main(){LAMP l;for(unsigned interval:{30,60,120,255,256,300,600}){
 l.demoTimer(T_ENABLE,interval);assert(l.demoTask->getInterval()==interval*1000UL);
 int old=changes;clockMs+=interval*1000UL-1;ts.execute();assert(changes==old);++clockMs;ts.execute();assert(changes==old+1);
 l.demoTimer(T_DISABLE);assert(!l.demoTask);
}puts("PASS actual demoTimer + real TaskScheduler: intervals 30/60/120/255/256/300/600 seconds; no uint8 wrap");}
