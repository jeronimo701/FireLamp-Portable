![FireLamp Portable](docs/banner.svg)

# FireLamp Portable

[**Выбрать комплект и обновления**](https://github.com/jeronimo701/FireLamp-Portable/releases)

[![Добавить в Obtainium](docs/add-to-obtainium.svg)](https://apps.obtainium.imranr.dev/redirect?r=obtainium%3A%2F%2Fapp%2F%257B%2522id%2522%253A%2522ru.jeronimo701.firelamp.control%2522%252C%2522url%2522%253A%2522https%253A%252F%252Fgithub.com%252Fjeronimo701%252FFireLamp-Portable%2522%252C%2522author%2522%253A%2522jeronimo701%2522%252C%2522name%2522%253A%2522EvaGarland%2520(%25D1%2581%25D1%2582%25D0%25B0%25D0%25B1%25D0%25B8%25D0%25BB%25D1%258C%25D0%25BD%25D0%25B0%25D1%258F)%2522%252C%2522additionalSettings%2522%253A%2522%257B%255C%2522fallbackToOlderReleases%255C%2522%253Atrue%252C%255C%2522filterReleaseTitlesByRegEx%255C%2522%253A%255C%2522Android%255C%2522%252C%255C%2522apkFilterRegEx%255C%2522%253A%255C%2522%255E(%253F%253AEvaGarland%257CFireLamp(%253F%253A-Control)%253F)-%255B0-9%255D%252B(%253F%253A%255C%255C%255C%255C.%255B0-9%255D%252B)%252B%255C%255C%255C%255C.apk%2524%255C%2522%257D%2522%257D)

Obtainium обновляет только стабильный Android-пульт (без TEST/pre-release APK), не прошивку лампы.

Для автоматических обновлений установите [Obtainium](https://github.com/ImranR98/Obtainium/releases/latest), затем нажмите кнопку выше и подтвердите добавление приложения.

Переносимые комплекты сборки FireLamp для **Windows 10/11 x64**: Python, PlatformIO, ядро, компилятор и библиотеки включены. Выберите комплект по плате — прошивки **ESP8266 и ESP32-S2 не взаимозаменяемы**.

## Приложение FireLamp для Android

**Стабильный Android:** [⬇ EvaGarland 1.2.19 APK](https://github.com/jeronimo701/FireLamp-Portable/releases/download/android-v1.2.19/EvaGarland-1.2.19.apk) · [релиз и исходники](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/android-v1.2.19). Установите поверх прежней стабильной сборки, подпись сохранена.

**Тестовая версия (отдельная установка):** [⬇ EvaGarland 1.2.26 TEST7 APK](https://github.com/jeronimo701/FireLamp-Portable/releases/download/android-v1.2.26-test7/EvaGarland-1.2.26-TEST7.apk) · [pre-release, исходники и QA](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/android-v1.2.26-test7). Ставится рядом со стабильной версией, отдельный пакет и подпись. Автоматический перенос холста TEST7 на физическом контроллере ещё требует проверки.

[Все Android-релизы](https://github.com/jeronimo701/FireLamp-Portable/releases?q=android-). Приложение находит FireLamp в локальной сети, поддерживает ручной ввод адреса и управление с телефона без интернета. APK — приложение, не прошивка лампы.

## Wemos / LOLIN S2 Mini (ESP32-S2): актуальные патчи

| FireLamp 3.8.1 | FireLamp 4.2 |
| --- | --- |
| **[⬇ Единый патч EvaGarland 17.8](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.8/FireLamp-3.8.1-S2Mini-EvaGarland-17.8.zip)** | [⬇ Патч стабильности 4.2](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-4.2-stability-1) |
| [Полный базовый комплект 3.8.1](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-3.8.1-portable-1) | [Полный базовый комплект 4.2](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-4.2-portable-1) |
| Универсальный BOTH, 16×16, GPIO18, GRB | RAM 22,4%, Flash 82,0% |

### EvaGarland 17.8 — стабильный патч

[⬇ Накопительный ZIP-патч](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.8/FireLamp-3.8.1-S2Mini-EvaGarland-17.8.zip) · [⬇ OTA APP](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.8/FireLamp-EvaGarland-17.8-WemosS2-Universal-ota.bin) · [SHA-256](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.8/SHA256SUMS-17.8-public.txt) · [описание релиза](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-3.8.1-evagarland-17.8).

Исправлены сообщение о ходе сброса и защита от повторного сброса, удаление эффекта из списков и устаревший выбор. APP собран, браузерный тест с имитацией контроллера пройден; на физической лампе 17.8 ещё не проверялась. Только APP OTA и исходный патч, без заводских образов. Заводские образы для чистой установки доступны в выпуске 17.6.

### EvaGarland 17.6 — готовые файлы для Wemos S2 Mini 3.8.1

| Файл | Для чего |
| --- | --- |
| [⬇ OTA APP](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.6/FireLamp-EvaGarland-17.6-WemosS2-Universal-ota.bin) | Обновление настроенной лампы; карта, настройки, LittleFS и NVS сохраняются. Выключите свет перед OTA. |
| [⬇ Полный USB-образ](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.6/FireLamp-EvaGarland-17.6-WemosS2-Universal-factory-USB.bin) | Чистая установка по USB, 0x0. **Стирает настройки и карту.** |
| [⬇ LittleFS FACTORY](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.6/FireLamp-EvaGarland-17.6-WemosS2-Universal-littlefs-FACTORY.bin) | Чистая файловая система, 0x330000. **Заменяет существующие файлы настроек; не для обычного OTA.** |
| [⬇ Накопительный ZIP-патч](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.6/FireLamp-3.8.1-S2Mini-EvaGarland-17.6.zip) | Исходники и сборщик; нужен точный полный базовый комплект 3.8.1 S2 Mini. |
| [SHA-256](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-evagarland-17.6/SHA256SUMS-17.6.txt) · [релиз 17.6](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-3.8.1-evagarland-17.6) | Контрольные суммы, подробные изменения и проверка. |

17.6: случайные параметры действуют только при включённом ДЕМО; при выключении возвращаются сохранённые значения. Добавлен подтверждаемый сброс всех параметров эффектов при выключенном свете, сохранены карта, имена, флаги и порядок. Включены 17.3–17.5: яркость калибровки 20–255 и возврат эффекта №48. Реальное APP OTA, порядок 47/48/49 и сброс всех 80 эффектов проверены; визуальный DEMO на этой версии ещё требует проверки. Полные заводские образы собраны и проверены побайтно, физически не прошивались.

**3.8.1:** один накопительный ZIP заменяет все предыдущие патчи 3.8.1. Исправления стабильности, DEMO, расписания и рассвета; режимы матрицы и гирлянды с калибровкой до 500 LED, выбор режима при сборке, импорт и экспорт карты, защита эффектов от некорректных координат и переход на следующий эффект после медленного завершившегося кадра (при полном зависании остаётся watchdog). Три варианта сборки: матрица, гирлянда, оба режима. Билдер исправлен: LittleFS собирается отдельно без старых BIN; APP/Full всегда пересобираются, полная запись требует подтверждения. EvaGarland-15 добавляет настройку геометрии без перепрошивки, группы эффектов, минутный редактор расписания, обновление часов каждую секунду и корректную замену рассвета следующим режимом. Обновлён компактный тёмный веб-интерфейс, облегчён статус Android, исправлено первое включение модулей автоматизации на чистой NVS. Проверены обновление реального Wemos, сохранение карты и задач, управление из приложения на Android-эмуляторе и совместимость с двумя прежними ESP8266. Полное длительное тестирование всех эффектов на любой геометрии не заявляется. EvaGarland-16 добавляет настоящий цветовой рассвет (красный → оранжевый → жёлтый) и обратный закат, включая запуск из выключенного состояния. Проверен рассвет на живой лампе; при переходе с v15 LittleFS менять не нужно.

**4.2:** отдельный патч стабильности, исправления DEMO, OmniCron, рассвета и границ буферов, ограничено ожидание HTTP-погоды. Режим гирлянды добавлен только в 3.8.1.

Скачайте только соответствующий ZIP из Assets, примените к своему полному комплекту: CHECK.cmd → APPLY.cmd → BUILD.cmd (3.8.1). Пересоберите прошивку под свои параметры. Для перехода с ранних версий используйте совместимые APP и LittleFS с сохранением настроек; с совместимой актуальной EvaGarland достаточно APP OTA; для 17.6 подтверждено сохранение карты и настроек. Перед записью сделайте резервную копию устройства. Обе версии с патчами успешно собраны PlatformIO; подробные результаты и ограничения приведены в релизах. **Патчи несовместимы между собой и не подходят для ESP8266.**

## ESP8266 3.2.0: единый патч

### Отдельное обновление событий и DEMO — v4

[Скачать обновление событий v4](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/v3.2.0-esp8266-events-ui-v4) · [Инструкция и точная база](updates/events-ui-v4/README_RU.md)

Исправлены повторное включение DEMO после OFF, пропуск секунды `:00` и повторное исполнение расписания в одной наблюдаемой минуте. Включены предыдущие исправления формы событий, яркости и рассвета. Это **отдельная накладка**, не полный комплект и не замена всех накопительных патчей. База — ESP8266 3.2.0 с накладкой эффектов коммита `7cffd8d1e3cd41b9dede0c50b5c77c671be39f55`; CHECK.cmd проверяет фактическую совместимость исходников. Для S2 Mini 3.8.1/4.2 не подходит.

Сохраните копию комплекта. Папку из ZIP положите рядом с BUILD.cmd, выполните CHECK.cmd, APPLY.cmd и пересоберите приложение со своим профилем. Лампа от обновления файлов на ПК не меняется. Для существующей совместимой лампы требуется отдельное обновление firmware.bin; ради этой накладки не заменяйте LittleFS. Физическая проверка на лампе не выполнена; при несовпадении контрольных сумм не заменяйте файлы принудительно.

[Последние обновления ESP8266](https://github.com/jeronimo701/FireLamp-Portable/releases?q=esp8266). Полные комплекты ниже закреплены намеренно: патч не содержит компилятор, а версии для S2 Mini несовместимы с ESP8266.

**[⬇ Скачать единый патч ESP8266 3.2.0](https://github.com/jeronimo701/FireLamp-Portable/releases?q=esp8266)** · [Инструкция и состав обновления](https://github.com/jeronimo701/FireLamp-Portable/releases?q=esp8266)

Один ZIP заменяет отдельные патчи меню и эффектов. В нём также исправления событий, рассвета и часов и защита буферов эффектов. **Для ESP32-S2 (3.8.1 и 4.2) этот патч не подходит.**

1. Распакуйте [полный комплект ESP8266 v3.2.0-portable.1](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/v3.2.0-portable.1) в короткую папку, например `C:\FireLamp`.
2. Положите папку из ZIP патча целиком рядом с `BUILD.cmd`, `tools` и `project`.
3. Запустите `APPLY.cmd` внутри папки патча: он проверит файлы, сохранит резервные копии и установит обновление. `CHECK.cmd` проверяет без изменений.
4. Запустите `BUILD.cmd` в корне комплекта, выберите параметры матрицы и соберите прошивку. Результат в `output`.

Патч не меняет `settings.ini`, `user_config.h` и `user_extra.h` и сам не прошивает лампу. Проверены установка на чистую базу и сборка для ESP8266 160 МГц, 18×11.

## Выберите свою плату и версию

| ESP8266 · FireLamp 3.2.0 | Wemos S2 Mini · FireLamp 3.8.1 | Wemos S2 Mini · FireLamp 4.2 |
| :--- | :--- | :--- |
| Матрица WS2812/WS2812B, настройки через меню RU/EN или settings.ini. Сборка firmware.bin и LittleFS. | ESP32-S2, 4 МБ Flash. Билдер с окном, кнопкой, энкодером и схемой подключения. 78 эффектов + «Пустота». | ESP32-S2, 4 МБ Flash. Билдер с окном, частичными обновлениями, профилями, OpenWeather, NarodMon и OmniCron. |
| **[⬇ Полный комплект ESP8266](https://github.com/jeronimo701/FireLamp-Portable/releases/download/v3.2.0-portable.1/FireLamp_Portable_ESP8266.zip)** | **[⬇ Полный комплект S2 Mini 3.8.1](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-3.8.1-portable-1/FireLamp-3.8.1-S2Mini-GitHub.zip)** | **[⬇ Полный комплект S2 Mini 4.2](https://github.com/jeronimo701/FireLamp-Portable/releases/download/s2mini-4.2-portable-1/FireLamp-4.2-S2Mini-GitHub.zip)** |
| **[Единый патч ESP8266](https://github.com/jeronimo701/FireLamp-Portable/releases?q=esp8266)** · [Установка](https://github.com/jeronimo701/FireLamp-Portable/releases?q=esp8266) | [Инструкция и схема](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-3-8-1-portable#readme) | [Инструкция и схема](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-4-2-portable#readme) |
| [Подробности](docs/ESP8266.md) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/matrix20x10-esp8266) | [Релиз и отчёт](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-3.8.1-portable-1) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-3-8-1-portable) | [Релиз и отчёт](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-4.2-portable-1) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-4-2-portable) |

## Меню сборки ESP8266

![Меню параметров переносимого билдера](docs/screenshots/builder-menu.png)

Реальный текстовый вывод `builder_menu.py` на демонстрационной конфигурации. Сборка для этого кадра не запускалась.

## Быстрый старт

**ESP8266:** [полный комплект + один патч](#esp8266-320-единый-патч). Настройки в `settings.ini` рядом с `BUILD.cmd`; [описание параметров](SETTINGS_RU.md). Для старого компилятора используйте короткий путь (до 80 символов), желательно латиницей без пробелов.

**S2 Mini:** распакуйте выбранный архив и откройте **FireLamp-<версия>-S2Mini → Portable → Start Builder.cmd**. Все инструменты находятся в Portable; Repository содержит исходники с историей. В окне настройте матрицу, GPIO, кнопку/энкодер и режим. «Собрать образ» работает без подключения платы; для записи нужен распознаваемый Windows USB CDC порт.

Автоматические GitHub-архивы Source code содержат исходники без инструментов. Для работы без установки программ нужен полный комплект по одной из трёх кнопок выше. Переносите папку целиком и размещайте её там, где есть право записи.

## Обновления и настройки

- **ESP8266:** если полный комплект уже скачан, повторно загружать инструменты не нужно. Достаточно единого патча.
- **S2 Mini:** по умолчанию «Только прошивку» сохраняет LittleFS и NVS. «Только LittleFS» умеет переносить настройки с платы; при ошибках чтения или другой разметке запись отменяется.
- **Первая прошивка S2 Mini и переход 3.8.1 ↔ 4.2:** используйте режим «Полностью». Он стирает Flash вместе с прежними настройками. Отдельный littlefs.bin сам по себе настройки с платы не сохраняет.

Варианты используют разные ветки и отдельные теги релизов. Бинарные инструменты находятся в Releases, исходники и история — в Git. При изменении библиотек или компилятора требуются и их файлы.

## Проверки

Отчёты о проверках и SHA-256 приложены к каждому релизу. В документации S2 Mini сохранены сведения автора о прежних автономных сборках и первичной прошивке. В отчётах отдельно отмечены сборка, GUI, отсутствие пользовательской NVS и фактические проверки на оборудовании. Для EvaGarland 17.6 проверено реальное APP OTA, сброс параметров и сохранение карты/флагов; чистые заводские образы не прошивались. Работа всех эффектов на произвольной геометрии требует проверки владельцем.

Для ESP8266 отдельно зафиксированы агентские сборки при доступной сети и сообщение автора об автономной сборке с меню; проверка на другом физическом ПК не проводилась. Комплекты рассчитаны на совместимые Windows 10/11 x64; точные ограничения указаны в инструкции выбранного варианта.

## Происхождение и лицензии

Настоящий форк [vortigont/FireLamp_JeeUI](https://github.com/vortigont/FireLamp_JeeUI). Сохранены история всех трёх вариантов и лицензия GPL-3.0. Исходная документация ESP8266 — [README_UPSTREAM.md](README_UPSTREAM.md); S2 Mini — в соответствующих ветках.

[LICENSE](LICENSE) · [COPYING](COPYING) · [Сторонние компоненты ESP8266](THIRD_PARTY.md). Лицензии Python, ядра, компилятора и библиотек сохраняются внутри полных комплектов. Новые скрипты ESP8266 распространяются под GPL-3.0-or-later.
