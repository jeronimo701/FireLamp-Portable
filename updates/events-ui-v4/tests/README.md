# Локальные тесты без оборудования

Это снимки фактического кода из payload с обвязкой для ПК. Они используют библиотеки из полного переносимого комплекта и C++17. Исполняемых файлов и компилятора в накладке нет. Например, из папки обновления с установленным Zig:

```text
zig c++ -std=c++17 -I tests -I ../libraries/ArduinoJson/src -I ../libraries/TaskScheduler/src tests/alarm-test.cpp -o alarm-test.exe
alarm-test.exe patched
zig c++ -std=c++17 -I ../libraries/ArduinoJson/src -I ../project/src tests/brightness-event-test.cpp -o brightness-event-test.exe
brightness-event-test.exe
zig c++ -std=c++17 -I ../libraries/ArduinoJson/src tests/events-persistence-test.cpp -o events-persistence-test.exe
events-persistence-test.exe
zig c++ -std=c++17 -I tests -I ../libraries/TaskScheduler/src tests/demo-timer-test.cpp -o demo-timer-test.exe
demo-timer-test.exe
```

Вместо Zig можно использовать совместимый C++17 компилятор. Hardware-заглушки не проверяют питание, Wi-Fi, реальную яркость и отрисовку букв. Снимки нужно обновлять, если после накладки меняется исходный код. Результаты и ограничения приведены в ALARM_AUDIT_RU.md.

Дополнительные тесты v4 из той же папки обновления:

```text
zig c++ -std=c++17 -I tests -I ../libraries/ArduinoJson/src -I ../libraries/TaskScheduler/src tests/demo-power-regression.cpp -o demo-power-regression.exe
demo-power-regression.exe
zig c++ -std=c++17 -I ../libraries/ArduinoJson/src tests/minute-scheduler-regression.cpp -o minute-scheduler-regression.exe
minute-scheduler-regression.exe
minute-scheduler-regression.exe gap
```

Время симулируется без ожидания настоящих минут. Подробности в DEMO_SCHEDULER_FIX_RU.md.
