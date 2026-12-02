# Сторонние компоненты и соответствующие исходники

Лицензия FireLamp не заменяет лицензии включённых инструментов и библиотек. Полные деревья компонентов, заголовки авторства и имеющиеся license/notice/copying-файлы сохранены в автономном ZIP. Дополнительные тексты GPL и исключения GCC находятся в `licenses/`.

| Компонент | Версия / источник | Лицензия / расположение |
| --- | --- | --- |
| FireLamp_JeeUI | [v3.2.0, 3035c068](https://github.com/vortigont/FireLamp_JeeUI/tree/3035c068814236bf585397a73592af85de3fd734) | GPL-3.0, project/LICENSE и COPYING |
| Python embedded | [3.11.9](https://www.python.org/downloads/release/python-3119/) | PSF и включённые уведомления, tools/python/LICENSE.txt |
| PlatformIO Core | [6.2.0](https://github.com/platformio/platformio-core/tree/v6.2.0) | Apache-2.0, tools/python/Lib/site-packages/platformio-6.2.0.dist-info/licenses/LICENSE |
| PlatformIO espressif8266 | [4.2.1](https://github.com/platformio/platform-espressif8266/tree/v4.2.1) | Apache-2.0, tools/platformio/platforms/espressif8266/LICENSE |
| Arduino ESP8266 core | [3.1.2](https://github.com/esp8266/Arduino/tree/3.1.2) | LGPL и лицензии вложенных компонентов; tools/platformio/packages/framework-arduinoespressif8266 |
| Xtensa GCC / binutils / newlib | GCC 10.3.0, package 2.100300.220621; [исходники и рецепты сборки](https://github.com/earlephilhower/esp-quick-toolchain/tree/e5f9fec6c7fa8399c52015eea27f0836f8cccfe9) | GPL-2.0-or-later / GPL-3.0-or-later и исключения runtime; licenses/ |
| esptool-ck | 1.413.0; [0.4.13](https://github.com/igrr/esptool-ck/tree/0.4.13) | GPL-2.0-or-later |
| esptool.py, mklittlefs, mkspiffs, SCons | Точные версии в COMPONENTS.json полного ZIP | Собственные лицензии, тексты в деревьях компонентов и licenses/ |
| Библиотеки прошивки | [LIBRARY_VERSIONS.json](LIBRARY_VERSIONS.json), исходники включены в libraries/ | Собственные лицензии и уведомления внутри каждого каталога |
| Python-пакеты | COMPONENTS.json полного ZIP | Полные метаданные и лицензии в tools/python/Lib/site-packages/*.dist-info |

GCC/toolchain и связанные утилиты включены без изменений. Соответствующие исходники доступны отдельно и не нужны для автономной сборки FireLamp. Точный рецепт инструментальной цепочки закреплён выше на коммите релиза **3.1.0-gcc10.3**; он содержит версии, ссылки и патчи GCC/binutils/newlib. Загрузки автора этого набора: [release 3.1.0-gcc10.3](https://github.com/earlephilhower/esp-quick-toolchain/releases/tag/3.1.0-gcc10.3). Оригинальные исходники GCC 10.3.0: [GNU FTP](https://ftp.gnu.org/gnu/gcc/gcc-10.3.0/). Исходники самого Python: [Python 3.11.9](https://www.python.org/ftp/python/3.11.9/). При дальнейшей раздаче сохраняйте уведомления и условия всех компонентов, включая доступ к соответствующим исходникам.
