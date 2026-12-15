<p align="center"><img src="docs/banner.png" alt="FireLamp Portable — ESP8266 и Wemos S2 Mini" width="100%"></p>

# FireLamp Portable

Переносимые комплекты сборки FireLamp для **Windows 10/11 x64**: Python, PlatformIO, ядро, компилятор и библиотеки включены. Выберите комплект по плате — прошивки **ESP8266 и ESP32-S2 не взаимозаменяемы**.

## Приложение FireLamp для Android

[Скачать APK 1.1.5 и исходники Android](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/android-v1.1.5). Приложение находит FireLamp в локальной сети, поддерживает ручной ввод адреса и открывает управление с телефона. Интернет для связи с лампой не нужен. Версия 1.1.5 сохраняет подпись предыдущих сборок. GyverTwink в этот релиз не входит: поддержка проходит отдельную проверку.

## ESP8266 3.2.0: единый патч

**[⬇ Скачать единый патч ESP8266 3.2.0](https://github.com/jeronimo701/FireLamp-Portable/releases/download/v3.2.0-esp8266-cumulative.1/FireLamp-3.2.0-ESP8266-Cumulative-1215.zip)** · [Инструкция и состав обновления](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/v3.2.0-esp8266-cumulative.1)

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
| **[Единый патч ESP8266](https://github.com/jeronimo701/FireLamp-Portable/releases/download/v3.2.0-esp8266-cumulative.1/FireLamp-3.2.0-ESP8266-Cumulative-1215.zip)** · [Установка](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/v3.2.0-esp8266-cumulative.1) | [Инструкция и схема](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-3-8-1-portable#readme) | [Инструкция и схема](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-4-2-portable#readme) |
| [Подробности](docs/ESP8266.md) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/matrix20x10-esp8266) | [Релиз и отчёт](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-3.8.1-portable-1) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-3-8-1-portable) | [Релиз и отчёт](https://github.com/jeronimo701/FireLamp-Portable/releases/tag/s2mini-4.2-portable-1) · [Исходники](https://github.com/jeronimo701/FireLamp-Portable/tree/codex/s2mini-4-2-portable) |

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

Отчёты о проверках и SHA-256 приложены к каждому релизу. В документации S2 Mini сохранены сведения автора о прежних автономных сборках и первичной прошивке. Проверки при публикации отдельно отмечают создание образов, GUI и отсутствие пользовательской NVS; запись на физическую плату при публикации не выполняется. Новые режимы частичной записи аппаратно не подтверждены, работа эффектов с реальной матрицей требует проверки владельцем.

Для ESP8266 отдельно зафиксированы агентские сборки при доступной сети и сообщение автора об автономной сборке с меню; проверка на другом физическом ПК не проводилась. Комплекты рассчитаны на совместимые Windows 10/11 x64; точные ограничения указаны в инструкции выбранного варианта.

## Происхождение и лицензии

Настоящий форк [vortigont/FireLamp_JeeUI](https://github.com/vortigont/FireLamp_JeeUI). Сохранены история всех трёх вариантов и лицензия GPL-3.0. Исходная документация ESP8266 — [README_UPSTREAM.md](README_UPSTREAM.md); S2 Mini — в соответствующих ветках.

[LICENSE](LICENSE) · [COPYING](COPYING) · [Сторонние компоненты ESP8266](THIRD_PARTY.md). Лицензии Python, ядра, компилятора и библиотек сохраняются внутри полных комплектов. Новые скрипты ESP8266 распространяются под GPL-3.0-or-later.
