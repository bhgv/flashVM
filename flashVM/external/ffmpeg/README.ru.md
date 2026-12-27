# Встроенный статический SDK FFmpeg

[English](README.md) · [API мультимедиа](../../doc/MULTIMEDIA_BRIDGES.md) · [Встроенные исходники](../../../external/README.md).

Штатный профиль FlashVM выбирает `MEDIA` в [DEFS.txt](../../DEFS.txt).
Сборка компилирует FFmpeg 6.1.6 из закреплённого подмодуля
`external/ffmpeg/upstream` (коммит
`f1e3a2bf7a2f2cde936d1ed97f09a26853d20125`).
VM напрямую линкуется со статическим SDK для целевой платформы. Системные
исполняемые файлы FFmpeg и пакеты разработки автоматически не выбираются.
При сборке дерево исходников не изменяется; SDK устанавливается только
в каталог сборки.

## Сборка и проверка

Из корня репозитория один раз инициализируйте подмодуль, затем запустите сборку:

```sh
git submodule update --init external/ffmpeg/upstream
python3 build_menu.py
```

Меню сборки также инициализирует этот подмодуль, если выбранный профиль MEDIA
требует его. Прямая сборка CMake использует тот же рецепт. Команды поддерживают
**CMake 3.10**, POSIX shell и GNU Make:

```sh
ROOT="$PWD"
mkdir -p build-media
cd build-media
cmake "$ROOT/flashVM" -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/media.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_FFMPEG_JOBS=4
cmake --build . --target flashvm_tests_ffmpeg_sdk -- -j4
cmake --build . --target flashvm_tests_multimedia_ffmpeg -- -j4
ctest --output-on-failure -R '^flashvm_tests_(ffmpeg_sdk|multimedia_ffmpeg)$'
```

Первый тест выводит версию слинкованного FFmpeg и проверяет регистрацию
декодеров, второй исполняет реальное декодирование файлов через мост VM.
Штатный профиль дополнительно включает графику, шрифты и остальные компоненты.
`media` — небольшой консольный профиль мультимедиа; для графического плеера
с JIT выберите `--vm-profiles player-media`. Прежние профили `agg`,
`player`, `minimal`, `minimal-jit` и `text-jit` сохраняют NO_MEDIA:
исходники и библиотеки FFmpeg для них не нужны. Свои мосты мультимедиа по-прежнему
могут работать в этих профилях.

`FVM_FFMPEG_JOBS` задаёт параллелизм GNU Make внутри FFmpeg.
`FVM_FFMPEG_CONFIGURE_FLAGS` принимает дополнительные явно заданные аргументы
configure как список CMake. `FVM_FFMPEG_ROOT` явно выбирает префикс готового
статического **целевого** SDK (заголовки и архивы); подстановки системного SDK
нет. `FVM_FFMPEG_SYSTEM_LIBRARIES` — дополнительные библиотеки целевой системы
для явно выбранного SDK или кросс-конфигурации.

Отдельный SDK можно собрать тем же рецептом без компиляции всей VM:

```sh
python3 flashVM/external/ffmpeg/build.py --prefix "$PWD/build/ffmpeg-sdk-install" --jobs 4
```

Скрипт больше не загружает старый архив 6.1.2. Требуется закреплённый подмодуль;
скрипт работает с Python 3.7 и вызывает цель CMake `fvm_ffmpeg_sdk`.

## Кодеки и границы

Связываются avdevice, avformat, avcodec, swresample, swscale и avutil.
Выбраны декодеры файлов PCM, SWF ADPCM, MP3, AAC, Nellymoser, Sorenson Spark,
H.263, VP6/VP6A, ScreenVideo 1/2, H.264, raw video, BMP, PPM, PNG и Vorbis.
ScreenVideo и PNG используют собственную статическую zlib проекта.
В Linux при наличии целевых заголовков включается вход Video4Linux2.

Это SDK декодирования, а не полный набор консольных кодировщиков. Обычные
учебные SWF сами генерируют PCM/ADPCM без FFmpeg. Дополнительные рецепты
кодирования видео могут явно использовать программу с FLV и libmp3lame;
сборка не запускает случайный системный кодировщик. Speex, остальные кодеки,
физические устройства захвата и дополнительные целевые SDK требуют отдельных
проверок. В рецепте отключены сетевые протоколы FFmpeg, автоматический поиск
внешних библиотек, GPL и nonfree. Сеть и мосты данных VM/DisVM от этого не зависят.

Для Windows нужны соответствующий целевой компилятор, POSIX shell и GNU Make.
Для Apple выбирайте одну архитектуру на SDK; для Android передайте toolchain
NDK, ABI и API. Сборка в Linux не означает приёмку кросс-целей. Профили
NO_MEDIA остаются доступными.

При распространении статически слинкованного проекта соблюдайте LGPL FFmpeg,
сохраняйте его уведомления и соответствующие исходники. Архивы SDK, генерируемые
SWF и исполняемые файлы не должны попадать в Git.
