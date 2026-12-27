# Сборка HTTP(S), RTMP и RTMPS из исходников на CMake 3.10

[English](NETWORK_BUILD.md) · [Встроенные зависимости](README.md) · [Сборка рабочего пространства](../BUILDING.ru.md)

FlashVM имеет два взаимоисключающих HTTP-провайдера: встроенный транспорт
libcurl и нативный C-транспорт сокетов. В Linux desktop каждый может сочетаться
с постоянными сеансами librtmp и RTMPS с проверкой сертификатов. Оба используют
тот же хост плеера и существующий интерпретатор/JIT; не создаётся второй рантайм
скриптов или браузерный плагин. Профиль `player-media` включает закреплённый
FFmpeg для аудио/видео, `player-jit` подходит для меньшей сетевой сборки.

## Требования

- CMake **3.10** или новее, целевой C/C++ toolchain и его обычный инструмент
  сборки. Команды ниже используют исходный синтаксис 3.10 и Unix Makefiles.
- Закреплённые исходники SDL2, libcurl, AWS-LC, librtmp и, при необходимости,
  FFmpeg. В Linux диалог выбора файлов генерируется из AS3 с закреплённым
  ASC и Java; Python 3 используется для создания тестов из исходников.
  Программа `openssl` нужна только тестовому серверу для создания
  сертификатов; TLS плеера — **статический AWS-LC**.
- В Windows встроенный curl использует Schannel. macOS использует AWS-LC с
  системным хранилищем доверия, Android — каталог сертификатов системы.
  Постоянные RTMP/RTMPS-сеансы пока относятся к Linux desktop. Старый режим
  curl RTMP loopback по-прежнему требует явно предоставленного SDK старого
  curl с этим протоколом.

Из корня репозитория:

```sh
git submodule update --init external/sdl2/upstream external/curl/upstream \
  external/aws-lc/upstream external/librtmp/upstream external/ffmpeg/upstream
mkdir -p build-network
(cd build-network && cmake ../flashVM -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/../flashVM/cmake/profiles/player-media.defs" \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_ENABLE_SDL_AUDIO=ON \
  -DFVM_PLAYER_HTTP=ON -DFVM_PLAYER_RTMP_SESSIONS=ON -DFVM_PLAYER_RTMP_TLS=ON)
cmake --build build-network --target flashvm_player -- -j4
build-network/frontend/flashvm_player --version
```

На поддерживаемой нативной архитектуре JIT метаданные должны содержать
`network_provider=curl http=yes https=yes`, `rtmp_sessions=yes`,
`rtmp_tls=yes` и `jit_backend=available`. Работа протоколов подтверждается
реальными тестами, не только метаданными. Для выбора нативного транспорта
сокетов вместо `-DFVM_PLAYER_HTTP=ON` задайте `-DFVM_PLAYER_HTTP=OFF`,
`-DFVM_PLAYER_SOCKET_HTTP=ON -DFVM_PLAYER_SOCKET_TLS=ON`;
используйте отдельный каталог сборки или переконфигурируйте старый со всеми
тремя параметрами.

## Механизм совместимости

[Адаптер curl](curl/PrepareSources.cmake) проверяет хеш закреплённого upstream
CMakeLists и готовит копию неизменённых исходников в каталоге сборки.
Команда `list(PREPEND ...)` заменяется на `list(INSERT ... 0 ...)`, а порядок
диагностических списков возможностей адаптируется к прежней сортировке.
Для старого CMake отключена сборка примеров самой библиотеки curl (не
FlashVM), не используются неподдерживаемые схемы shared/object-библиотек,
параметры статической сборки записываются в кэш, так как `option()` до CMP0077
не учитывает обычные переменные родителя. Код curl, протоколы, проверка
сертификатов, политика CA и ревизии зависимостей неизменны. На CMake 3.18+
используется исходный сценарий upstream. В диагностике компилятора исходные
и build-local заголовки curl помечены SYSTEM: MinGW/LLP64 использует
расширение для curl_off_t, но ядро и C-хост сохраняют строгий C90. Обёртки [AWS-LC](aws-lc/CMakeLists.txt)
и [librtmp](librtmp/CMakeLists.txt) собирают закреплённые исходники напрямую.
[Настройка TLS-моста](Dependencies.cmake) применяет свойство исходника
`COMPILE_FLAGS` CMake 3.10 для выбора нового режима C только у двух адаптеров
заголовков AWS-LC. Остальное ядро остаётся C90/C++98. Адаптер распознавания
речи macOS использует Apple Clang Objective-C++ и для CMake без языка OBJCXX.
Для Apple SDL2 [адаптер исходников](sdl2/PrepareAppleSources.cmake) заменяет
сильные и слабые framework-выражения (прежде требовали CMake 3.24)
эквивалентными флагами линкера Clang, сохраняя определение возможностей.
Проверка всех 20 записей формата:

```sh
mkdir -p build-sdl2-apple-check
(cd build-sdl2-apple-check && cmake ../external/tests/sdl2-apple)
```

Это проверка преобразования, не нативной сборки macOS.

## Повторить сетевые тесты на Linux

[Сценарий проверки](tests/network-build.sh) собирает реальный плеер, тест
идентичности SDK и транспортные клиенты, запускает локальные HTTP/HTTPS,
RTMP/RTMPS, проверку сертификатов и отказ от downgrade, перенаправления,
отмену и сценарии интерпретатора/JIT. Также компилирует и исполняет SWF
целочисленного ShaderJob с оптимизацией ASC и без неё, независимо проверяя
счётчики нативных входов JIT. Пропущенный обязательный тест считается
ошибкой. Проверяются прямые динамические зависимости исполняемого файла:
системные network/media SDK не должны подставляться. Диагностика хранится
только в каталоге сборки. SWF, сертификаты, архивы и исполняемые файлы в Git
не добавляются.

```sh
CMAKE=/path/to/cmake CTEST=/path/to/ctest JOBS=4 \
  bash external/tests/network-build.sh /tmp/flashvm-net-curl curl player-media
CMAKE=/path/to/cmake CTEST=/path/to/ctest JOBS=4 \
  bash external/tests/network-build.sh /tmp/flashvm-net-socket socket player-jit
```

Для приёмки минимальной версии используйте CMake/CTest 3.10.3.
[CI](../.github/workflows/network-cmake310.yml) выбирает именно эту версию,
также задаёт сборки Intel Windows/macOS с проверкой идентичности SDK и
нативную сборку CMake на ARM64. Это не приёмка физических устройств звука,
микрофона или дисплея; проверенные границы и открытые платформенные тесты
приведены в [журнале ограничений](../flashVM/doc/SWF_HOST_LIMITS.ru.md).
