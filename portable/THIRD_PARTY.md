# Авторство и сторонние компоненты

Проект основан на [FireLamp_JeeUI](https://github.com/vortigont/FireLamp_JeeUI).
Исходная лицензия GPL-3.0 сохранена в `LICENSE`. Изменённые исходники прошивки
и исходники билдера поставляются вместе с комплектом. Исходная история Git
сохранена в основном рабочем репозитории проекта.

Комплект включает неизменённые исполняемые инструменты и библиотеки:

- Python 3.13 и Tcl/Tk — лицензии Python и включённых компонентов в
  `runtime/python/LICENSE.txt`, `runtime/python/tcl` и исходных файлах stdlib;
- PlatformIO, SCons и Python зависимости — метаданные и лицензии в
  `runtime/python/Lib/site-packages/*dist-info`;
- Espressif Arduino Core, ESP-IDF библиотеки и Tasmota Platform — исходные
  notices и лицензии в `pio-core/packages/framework-arduinoespressif32`
  и `pio-core/platforms/espressif32`;
- Espressif Xtensa GCC/binutils/newlib/libstdc++ и GDB — лицензии и notices
  в соответствующих `pio-core/packages/toolchain-*` и `tool-*-gdb/share`;
- esptool — исходники и лицензия в `pio-core/packages/tool-esptoolpy`;
- Git for Windows — лицензия Git в `runtime/git/LICENSE.txt`, notices библиотек
  в `runtime/git/licenses`;
- библиотеки прошивки — исходники, авторство и файлы лицензий в `vendor`
  и `firmware/lib`.

Перечень библиотек и версии фиксируются в их `library.json`, `library.properties`
и `package.json`. Эта памятка не заменяет лицензии отдельных компонентов.
При публичном распространении бинарного комплекта сохраняйте исходники,
notices и условия предоставления исходного кода соответствующих инструментов.
