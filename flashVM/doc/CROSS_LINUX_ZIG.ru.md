# Кросс-сборка Linux/musl через Zig

[English](CROSS_LINUX_ZIG.md) · [приёмка платформ](PLATFORM_VALIDATION.ru.md)

Независимый [toolchain](../cmake/toolchains/zig-linux.cmake) явно выбирает одну
цель Linux. Список целей и эмуляторов для шести ABI приведён в [проверке AVM2](#запуск-avm2-и-фонового-gc-под-qemu). Используются
`zig cc`, `zig c++`, `zig ar`, `zig ranlib`: отдельный архиватор GCC и shell-обёртка
не требуются. Публичные заголовки остаются C89, реализация — C++98. Исполняемые
файлы по умолчанию линкуются статически. Для минимального профиля SDL не нужен.
Это сборка **Linux/musl**, а не Android/Bionic, Windows или macOS. Для последних
нужны собственные NDK/toolchain/SDK; см. руководство по приёмке платформ.

Установите полный дистрибутив Zig для **машины сборки**, CMake, Make либо Ninja
и Python 3 для дополнительной проверки. Укажите абсолютный путь к Zig и сохраните
его стандартную библиотеку рядом с компилятором. Набор SWF 9 ниже проверен с
Zig 0.15.2 и CMake 3.31.10.
При первой сборке компилируются целевые C/C++ runtime-библиотеки Zig: она может
занять больше времени. Каталоги кеша должны быть доступны для записи.
Все команды ниже выполняются **внутри компонента `flashVM/`**. Соседние проекты
компиляторов и линкера не требуются. При отдельной поставке сохраните общую MIT-лицензию.

## Полная минимальная библиотека и программы

Замените `/opt/zig/zig` настоящим абсолютным путём. Для каждой цели, установки
компилятора и набора возможностей создавайте отдельный каталог сборки.

```sh
cmake -S . -B build-arm64-musl \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/zig-linux.cmake \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig \
  -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=ON \
  -DFVM_BUILD_REFERENCE_RUNNER=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-arm64-musl --parallel 4 --target \
  flashvm_reference_swf \
  flashvm_tests_swf_stream_output_segments \
  flashvm_tests_movieclip_playback_info \
  flashvm_examples_multimedia_swf_stream_main
```

Программы линкуются с настоящей `libflashvm.a` и встроенной статической zlib.
Это не проверки отдельных исходных файлов. `minimal.defs` отключает графику,
шрифты, кодеки изображений, SQLite и медиаадаптеры, сохраняя VM, загрузчик SWF
и системные порты. Преобразование подготовленного PCM не требует аудиоустройства.
Для RISC-V64 выберите `riscv64-linux-musl` и новый каталог `build-riscv64-musl`;
для x86-64/musl — `x86_64-linux-musl` и ещё один отдельный каталог.

Отсутствующий/относительный путь к компилятору, каталог вместо файла, неизвестная
или неуказанная цель останавливают настройку. Смена любого из двух параметров Zig
в существующем кеше также запрещена: нужен новый каталог. Ручная подмена CMake
compiler/target flags выходит за предполагаемый контракт toolchain.
Не смешивайте заголовки и библиотеки машины сборки и целевой системы. Программы
ищутся для машины сборки; заголовки, библиотеки и пакеты — в целевых корнях.
Для дополнительных SDK задавайте целевые расположения пакетов и `CMAKE_FIND_ROOT_PATH`.

## Независимая проверка toolchain

```sh
python3 scripts/check_zig_linux_toolchain.py \
  --zig /opt/zig/zig --target aarch64-linux-musl \
  --work /tmp/flashvm-arm64-toolchain-check
```

Каталог результатов должен отсутствовать либо быть пустым. `--cmake` выбирает
исполняемый файл CMake. Скрипт копирует только toolchain в отдельный путь с
пробелами, собирает строгую C89-библиотеку и C++98-программу с исключениями,
проверяет сигнатуру архива, CPU/тип ELF и таблицу сегментов. Затем проверяет
повторную настройку, отказ при смене цели/компилятора и ошибочных параметрах.
Целевая программа **не запускается**. Логи и созданные исходники остаются в
указанном каталоге, вне отслеживаемого исходного дерева. Правильный ELF-заголовок
подтверждает сборку, но не работу инструкций CPU, ОС, сети, аудио и устройств.

## Сборка и линковка SDL-плеера для ARM64

Нужен отдельный неизменённый дистрибутив SDL 2.30.0, например `/opt/src/SDL2`.
[Начальный кеш SDK](../cmake/sdk/sdl2-linux-dummy.cmake) выбирает статическую
библиотеку с dummy-аудио и dummy-видео без графических/аудиозависимостей машины
сборки. Он предназначен для проверки сборки/линковки и программного вывода,
а не физических устройств. Абсолютные пути ниже замените доступными для записи.

```sh
cmake -S /opt/src/SDL2 -B /tmp/sdl-arm64-build \
  -C "$PWD/cmake/sdk/sdl2-linux-dummy.cmake" \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/zig-linux.cmake" \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DCMAKE_INSTALL_PREFIX=/tmp/sdl-arm64-sdk -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/sdl-arm64-build --target install --parallel 4
cmake -S . -B build-player-arm64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/zig-linux.cmake \
  -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=aarch64-linux-musl \
  -DFVM_DEFS_FILE="$PWD/cmake/profiles/player-jit.defs" \
  -DSDL2_DIR=/tmp/sdl-arm64-sdk/lib/cmake/SDL2 \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_ENABLE_SDL_AUDIO=ON \
  -DFVM_BUILD_TESTS=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-player-arm64 --target flashvm_player --parallel 4
```

Плеер находится в `build-player-arm64/frontend/flashvm_player`. Профиль использует
встроенную статическую AGG-отрисовку, отключает шрифты/кодеки изображений/SQLite
и включает выбор JIT. Необязательные HTTP/TLS-провайдеры выключены. Исполнение
ARM64 JIT проверяется отдельно: компиляция backend не означает его исполнения.
На настоящей целевой машине такой SDK допускает `SDL_VIDEODRIVER=dummy` и
`SDL_AUDIODRIVER=dummy` с [ограниченным числом кадров плеера](../frontend/README.md).
Для физических X11/Wayland/аудиоустройств соберите отдельный SDK с заголовками,
библиотеками и драйверами целевой системы. Dummy SDK не подтверждает поддержку
физического окна/устройства. Сохраняйте upstream-лицензии SDL при поставке SDK.

## Запуск на целевой системе

Скопируйте программы и входные данные на совместимую Linux-машину. Сохраните
либо установите право исполнения и запускайте там:

```sh
./flashvm_tests_swf_stream_output_segments
./flashvm_tests_movieclip_playback_info
./flashvm_examples_multimedia_swf_stream_main converted.pcm --convert
```

Аргументы и проверки PCM описаны в [учебном примере](../examples/multimedia/swf_stream/README.md).
Reference runner требует явного SWF: [руководство](SWF_REFERENCE_RUNNER.md).
Запуск чужого бинарника на машине сборки не заменяет приёмку целевой системы.
При установленном эмуляторе можно в новом каталоге задать
`-DCMAKE_CROSSCOMPILING_EMULATOR=/absolute/path/to/qemu-aarch64`.
CTest использует адаптер для тестов, зарегистрированных как исполняемые цели.
Python-тесты, самостоятельно запускающие процессы, в cross-конфигурации FlashVM
исключены: наличие эмулятора их не включает. Без адаптера это **только сборка**;
не запускайте CTest в ожидании автоматического исполнения чужих программ.
`validate_platform.py` намеренно отвергает cross-каталоги: он предназначен
для нативной приёмки платформ.

## Запуск AVM2 и фонового GC под QEMU

| Linux ABI | `FVM_ZIG_TARGET` | Эмулятор |
| --- | --- | --- |
| x86 | `x86-linux-musl` | `qemu-i386` |
| x86-64 | `x86_64-linux-musl` | `qemu-x86_64` |
| ARMv7 hard-float | `arm-linux-musleabihf` | `qemu-arm` |
| ARM64 | `aarch64-linux-musl` | `qemu-aarch64` |
| RV32 | `riscv32-linux-musl` | `qemu-riscv32` |
| RV64 | `riscv64-linux-musl` | `qemu-riscv64` |

Пример для RV32 с установленными Zig и QEMU. Создавайте отдельный каталог
сборки и выбирайте эмулятор соответствующей архитектуры.

```sh
fvm_component="$PWD"
mkdir -p build-avm2-rv32
(
  cd build-avm2-rv32
  cmake "$fvm_component" \
    -DCMAKE_TOOLCHAIN_FILE="$fvm_component/cmake/toolchains/zig-linux.cmake" \
    -DFVM_ZIG_EXECUTABLE=/opt/zig/zig -DFVM_ZIG_TARGET=riscv32-linux-musl \
    -DFVM_DEFS_FILE="$fvm_component/cmake/profiles/minimal-jit.defs" \
    -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_TESTS=ON \
    -DCMAKE_CROSSCOMPILING_EMULATOR=/usr/bin/qemu-riscv32
)
cmake --build build-avm2-rv32 -- flashvm_tests_avm2_abc flashvm_tests_avm2_scalar \
  flashvm_tests_avm2_document_class flashvm_tests_avm2_background_gc \
  flashvm_tests_avm2_movie_domains flashvm_tests_avm2_script_traits \
  flashvm_tests_avm2_linked_symbols flashvm_tests_avm2_loader flashvm_tests_avm2_inheritance \
  flashvm_tests_avm2_interfaces flashvm_tests_avm2_exceptions flashvm_tests_avm2_statics \
  flashvm_tests_avm2_closures flashvm_tests_avm2_async flashvm_tests_avm2_worker_values \
  flashvm_tests_local_ref_cells
(cd build-avm2-rv32 && ctest -V -R '^flashvm_tests_(avm2_|local_ref_cells$)')
```

### Проверки SWF 9 в v0.2208

Для каждой эмулируемой цели Linux/musl используйте приведённую сборку
`minimal-jit.defs`. Соберите фильмы Flex из исходников и передайте CMake
`-DFVM_SWF9_FIXTURES=/абсолютный/путь/к/фильмам`. Соберите цели из предыдущей
команды и четыре дополнительных исполняемых файла. На нативном x86-64 тот
же набор запускается в профиле AGG/JIT со StyxRPC.
[Сборка тестовых фильмов](SWF9_COMPLETION.ru.md#корпус-фильмов-из-исходников)

```sh
cmake --build build-avm2-rv32 --target flashvm_tests_avm2_button \
  flashvm_tests_swf_import_assets flashvm_tests_avm2_loader_stream \
  flashvm_tests_avm2_timeline
ctest --test-dir build-avm2-rv32 --output-on-failure -R \
  '^(flashvm_tests_(avm2_(abc|scalar|document_class|background_gc|movie_domains|script_traits|linked_symbols|loader|inheritance|interfaces|exceptions|statics|closures|async|worker_values|button)|local_ref_cells|swf_import_assets)|flashvm_swf9_(LoaderStream|SharedLoaderDomain)_(true|false))$'
```

Сценарии LoaderStream и SharedLoaderDomain передают исполняемым тестам пути
к фильмам. SharedLoaderDomain декодирует два вложенных SWF в AS3. CTest отводит
каждой сборке этого фильма до 120 секунд.
[Проверка Loader](../tests/avm2_loader_stream.cpp) · [Трасса общего домена](../tests/fixtures/avm2/demo/shared-loader-domain.txt)

На каждой цели проверены воспроизведение в интерпретаторе и исполнение
машинного кода JIT. Все шесть сборок прошли выбранный набор.

| ABI Linux | Выполнение | Бэкенд JIT | CTest |
| --- | --- | --- | ---: |
| x86 | QEMU 7.2.0 | `x86` | 22/22 |
| x86-64 | Нативно | `x86-64` | 22/22 |
| ARMv7 hard-float | QEMU 7.2.0 | `armv7-a32` | 22/22 |
| ARM64 | QEMU 7.2.0 | `arm64` | 22/22 |
| RV32 | QEMU 7.2.0 | `riscv32` | 22/22 |
| RV64 | QEMU 7.2.0 | `riscv64` | 22/22 |

### Хостовый StyxRPC в 32-битном Linux

Выберите `x86-linux-musl`, `arm-linux-musleabihf` или `riscv32-linux-musl`
и соответствующий QEMU user-mode. Задайте `FVM_ENABLE_STYXRPC=ON` в профиле
с [`OS_PORTS`](../cmake/BuildDefinitions.cmake#L11), например в `minimal-jit.defs` или в медиа-профиле. FlashVM
собирает Styx, UniBus и StyxRPC из исходников проекта. В отдельной сборке
FlashVM используется установленный SDK для того же ABI. Укажите
`FVM_SWF9_FIXTURES` для фильма URLStream.

```sh
cmake --build "$profile" --target flashvm_tests_styxrpc_avm2_movies \
  flashvm_tests_styxrpc_avm2_url_stream flashvm_tests_styxrpc_named_slots \
  flashvm_tests_styxrpc_node_files flashvm_tests_styxrpc_variable_ref \
  flashvm_tests_avm2_async flashvm_tests_avm2_worker_values \
  flashvm_tests_styxrpc_host flashvm_styx_player
ctest --test-dir "$profile" --output-on-failure -R \
  '^(flashvm_tests_styxrpc_(avm2_movies|avm2_url_stream|named_slots|node_files|variable_ref)|flashvm_tests_avm2_(async|worker_values))$'
```

Для парных проверок настройте нативный C SDK с нативным DisVM. Передайте
исполняемые обёртки QEMU через `STYXRPC_FLASHVM_TEST_HOST` и
`STYXRPC_FLASHVM_PLAYER`. Обёртка запускает гостевую программу и передаёт
ей все аргументы. Пример команды для плеера RV32.

```sh
exec /usr/bin/qemu-riscv32 /absolute/rv32-build/flashvm_styx_player "$@"
```

Передайте собранный штатным Build фильм `Cells.swf` в
`STYXRPC_FLASHVM_SOURCE_ASINC_MOVIE`. Сценарий проверяет обмен между
32-битным FlashVM под QEMU и нативными процессами DisVM и C SDK.
[Парный сценарий и настройки](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.ru.md) · [Результаты портов](SWF9_COMPLETION.ru.md#v02302)

### Предыдущие проверки портов

В v0.2067 эти тесты прошли с Zig 0.15.2 и QEMU 10.0.13 для пяти
гостевых ABI, а также на нативном Linux x86-64. Тестовые программы FlashVM
работали в интерпретаторе и входили в сгенерированный машинный код AVM2.
Тест GC проверил фоновый обход и завершение порции в корневом и вложенном
фильмах AVM2. Скрипт удерживал объекты на стеке, в регистрах и слотах домена.
Тест связанных символов проверил поля экземпляра, включая ссылку на потомка,
снятого с таймлайна до запуска GC.
Тест Loader проверил связанные методы событий, относительные пути VFS, отмену,
выгрузку и восстановление с провайдером в памяти и сборкой между тактами.
Тест наследования проверил классы из разных ABC, конструкторы базы,
виртуальные вызовы, аксессоры и типизированные ссылки на объекты и клипы.
В v0.2086 тесты замыканий и фонового GC прошли на тех же шести ABI.
Тест замыканий зафиксировал восемь входов в машинный код в режиме JIT
и завершение фоновой сборки, пока активацию удерживало только значение функции.
[Тест замыканий](../tests/avm2_closures.cpp)
В v0.2087 тест задач AS3 проверил исполнение в интерпретаторе и машинном
коде на тех же шести ABI. Он охватывает копирование замыкания и Table,
обмен через локальную очередь, результат и исключение, отмену и замену фильма.
[Тест задач](../tests/avm2_async.cpp)
В v0.2088 тест результатов задач прошёл на всех шести ABI. Он проверяет
граф с циклами, общими объектами и локальной очередью, а также сохранение
восстановленного результата при GC. Кросс-сборки используют локальные
ресурсы. Обмен живыми ссылками проверен на нативном Linux x86-64 со StyxRPC.
[Тест значений задач](../tests/avm2_worker_values.cpp)
В v0.2089 тесты автономных ячеек прошли на всех шести ABI.
Тест AVM2 создаёт литералы Object и Array, меняет значение по вычисляемому
индексу в задаче, публикует граф через локальный Ref и проверяет освобождение
мьютекса после завершения. В режиме JIT он проверяет фактический вход рабочего
потока в машинный код.
[Тест значений задач](../tests/avm2_worker_values.cpp) · [Локальные ячейки](../tests/local_ref_cells.cpp)

В v0.2090 `flashvm_tests_avm2_scalar` сверил 86 значений trace и отклонил
шесть некорректных программ. Тест подтвердил вход в машинный код без отката
на нативном Linux x86-64 и на пяти гостевых ABI с Zig 0.15.2 и QEMU 10.0.13.
[Тест скалярных операций SWF 9](../tests/avm2_scalar.cpp)
[Исходники тестовых SWF](../tests/fixtures/avm2/README.ru.md)
документируют входные файлы. Проверки выполнены в headless-профиле.

В v0.2095 фильмы с одним и шестью блоками `DoABC` прошли в интерпретаторе
и машинном коде на всех шести ABI Linux. Тест рабочего потока также
проверяет `is Ref` и `as Ref` после передачи ссылки через штатную
локальную очередь в сборке без графики.
[Тест интерфейсов](../tests/avm2_interfaces.cpp) · [Тест рабочего потока](../tests/avm2_worker_values.cpp)

В v0.2096 оба фильма Flex дали по 63 входа в машинный код без отката в
интерпретатор на всех шести ABI Linux. В режиме интерпретации каждый фильм
сделал 32 вызова. Верификатор отклонил десять некорректных программ.
Замыкание рабочего потока захватило типизированный слот `catch` и сохранило
идентичность `Ref` на всех шести ABI.
[Тест исключений](../tests/avm2_exceptions.cpp) · [Тест рабочего потока](../tests/avm2_worker_values.cpp)

В v0.2097 тест ABC и оба фильма Flex со статическими членами прошли на
всех шести ABI Linux. Проверены вход в машинный код без отката, типизация
слотов класса, извлечённые методы и независимое состояние при перезагрузке.
Фильмы создаёт скрипт сборки из исходников.
[Исходники тестов статики](../tests/fixtures/avm2/README.ru.md#сборка-тестов-статических-членов)

В v0.2099 оба собранных фильма SWF 9 проверили динамические свойства,
вычисляемые ключи, удаление, проверку наличия и типизированные ошибки на
всех шести ABI Linux. У каждого фильма 15 входов в машинный код без отката.
Отдельный тест ABC отклоняет недостаточную глубину стека.
[Тестовые фильмы](../tests/fixtures/avm2/README.ru.md#сборка-тестов-динамических-свойств)

## Подтверждения и оставшаяся работа

Проверка v0.762: полное минимальное ядро Release и четыре перечисленные программы
собраны и слинкованы для всех трёх целей. У двенадцати ELF проверены CPU,
загрузочные сегменты и отсутствие `PT_INTERP`. ARM64 SDL-плеер также статически
слинкован с целевым SDL 2.30.0 и встроенным AGG. Для ARM64 и RV64
в той серии подтверждалась сборка.
Отдельный fixture toolchain прошёл для трёх целей: пути с пробелами, запрет смены
компилятора/CPU и пять случаев ошибочных параметров.
На этой Linux-машине x86-64 действительно запущены x86-64/musl-программы:
прошли fixture PCM-сегментов и MovieClip playback-info, точный PCM и ошибки
учебного примера (включая независимую сверку FFmpeg), созданные SWF-сценарии
reference runner. Это нативное исполнение с другой libc, а не исполнение на другом CPU.
На ограниченной машине сборки применялся незакоммиченный служебный launcher
для определения Zig собственного пути. Поставляемый toolchain вызывает обычный
Zig напрямую и не устанавливает/не требует эту обёртку.
Логи, установленные SDK и кеши инструментов находятся вне исходного репозитория.

См. [состояние стадий](ROADMAP_STATUS.md). Физические окна/устройства Linux,
совместимость с эталонным Flash, остальные ОС и запуск SDL-плеера на
чужих архитектурах требуют отдельной приёмки.

Повторяемый параметр `--artifact PATH` дополнительно проверяет уже слинкованные
программы FlashVM по тем же правилам ELF после успешной сборки отдельного fixture.

Windows x64 explicit Zig/static-SDL build instructions (v0.770): [EN](CROSS_WINDOWS_ZIG.md) / [RU](CROSS_WINDOWS_ZIG.ru.md). Build/link evidence remains separate from Windows execution and device acceptance. Кросс-сборка не заменяет запуск на Windows.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `OS_PORTS` | DEFS switch | [cmake/BuildDefinitions.cmake:11](../cmake/BuildDefinitions.cmake#L11) |
<!-- source-links:end -->
