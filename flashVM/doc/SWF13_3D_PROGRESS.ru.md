# Ход работ по SWF 10–24

[English](SWF13_3D_PROGRESS.md) · [Роадмап R01–R25](SWF13_3D_ROADMAP.ru.md)

## 0.2499 — R04: проверяемая память домена AVM2

SWF 10 допускает десять ABC-инструкций памяти домена `li8/li16/li32/lf32/lf64`
и `si8/si16/si32/sf32/sf64` с проверкой количества операндов и существующим
общим вызовом из интерпретатора и JIT через C ABI.
[Операции активации](../src/avm2/domain_memory_ops.cpp) преобразуют операнды
до выбора текущего буфера, затем проверяют весь диапазон перед доступом.
Чтение 8/16 бит беззнаковое, 32 бит — знаковое. Вещественные операции используют
IEEE binary32/binary64. Все инструкции имеют порядок little-endian независимо
от ByteArray.endian и не меняют курсор.

[Привязка домена](../src/avm2/domain_memory.cpp) реализует ApplicationDomain.domainMemory
и MIN_DOMAIN_MEMORY_LENGTH (1024) для SWF 10. До назначения ByteArray в домене
есть закрытый нулевой буфер; null освобождает привязку ByteArray. Домен удерживает
выбранный буфер сильной ссылкой, обратные подписки слабые, поэтому отдельный
домен может быть собран GC. Изменение размера и замена данных zlib проверяются
до фиксации. Общий ApplicationDomain использует один буфер в пределах контекста
владельца. Общая память ByteArray между контекстами worker и атомарные операции
этой серией не реализованы.

[Тест памяти домена](../tests/avm2_domain_memory.cpp) охватывает FWS/CWS, десять
инструкций, ошибки границ и типов, знаковость и особые значения IEEE,
независимые и явно общие домены, GC и слабые подписки.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory — R01: переносимость отмены worker

Предыдущая Windows-сборка Bundled dependencies остановилась на
GCC-специфичных операциях `__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` в C worker.
Новый [платформенный флаг](../ports/stop_flag.h) сохраняет acquire/release
для GCC/Clang, использует [interlocked MSVC](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
на Microsoft и не захватывает второй мьютекс при проверке отмены под
мьютексом канала. [Приватная запись worker](../src/capi/worker_state.h)
вынесена из [реализации жизненного цикла](../src/capi/worker_c.c).
Публичный ABI не изменён; интерпретатор и JIT используют существующий
общий механизм кооперативной отмены.

[Тест отмены каналов](../tests/worker_stop_channel.c): 16 повторов
для send/recv ожидающего worker и отмены до старта (64 нативных потока).
Проверяет повторный stop, реальное исключение отмены, неизменность очереди,
снятие регистрации ожидания. Канал не закрывается для пробуждения worker.
[Справочник остановки worker](WORKER_CANCELLATION.ru.md) разделяет
скриптовую обёртку и прямой блокирующий C API.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **397 пройдены,
16 пропущены, 0 упали из 413** тестов SWF/AVM2/кодеков/worker/каналов/мьютексов,
включая предыдущий тест знакового расширения в нативном JIT.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) затем успешно прошёл сборку и запуск desktop Linux, Windows и macOS, а также компиляцию Android ARM64. Это подтверждает сборку/запуск, а не исполнение теста worker на всех четырёх целях.

## 0.2497 — R03/R04: подсказки рендера и знаковое расширение AVM2

FileAttributes SWF 10 сохраняет UseDirectBlit (0x40) и UseGPU (0x20)
как подсказки по [спецификации SWF v10, с. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
[Чтение документа](../src/swf/document.hpp) отклоняет зарезервированные
биты и эти подсказки у старых контейнеров. [C-запрос метаданных](../src/swf/movieclip_timeline.cpp)
возвращает те же флаги у корня и отдельного клипа после GC.
GPU backend не выбирается и не обещается; программный рендерер работает
по-прежнему.

AVM2 принимает инструкции Player 10 `sxi1` (0x50), `sxi8` (0x51),
`sxi16` (0x52), описанные в [справочнике операций памяти AS3](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
[Декодер](../src/avm2/instruction_decode.cpp) проверяет исходную версию
контейнера в плане, верификатор учитывает один вход и знаковый целочисленный
выход. Пока допуск ограничен профилем SWF 10 и выше; точное разграничение
версий Player и каталогов ещё не выполнено. [Скалярная операция](../src/avm2/scalar.cpp)
маскирует младшие биты и вычисляет знаковый результат определённой
беззнаковой арифметикой. Преобразования примитивов и объектов идут
существующим числовым путём. Оба движка вызывают один C ABI
[`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) из [handlers.cpp](../src/avm2/handlers.cpp);
отдельные реализации инструкций для каждого процессора не нужны.

[Тест](../tests/avm2_swf10_scalar_hints.cpp) проверяет 17 случаев
(границы, отброшенные старшие биты, преобразования примитивов),
все четыре комбинации подсказок, FWS/CWS, оба режима, корень и отдельный
клип после GC. 544 сравнения трасс в 32 запусках инициализатора;
нативный JIT без входов в интерпретатор или fallback.
Девять ошибочных фильмов проверяют старые версии, резервные биты и
нехватку операндов при проверке и транзакционном импорте.

Воспроизведение в сборке player-images (та же конфигурация, что ниже):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **354 пройдены,
16 пропущены, 0 упали из 370** тестов SWF/AVM2/кодеков.
CI Bundled dependencies предыдущей v0.2496: сборки Ubuntu, macOS и Android
arm64 прошли, Windows MSVC остановился на GCC-специфичных атомарных
операциях `worker_c.c` (job 160264903849). Ошибка переносимости остаётся.
Проверка документации всё ещё находит ранее устаревшие ссылки вне этой
серии; несвязанные автоматические изменения не включены.

R03/R04 продолжаются: есть расширение знака, ещё нет domainMemory
load/store, Vector и их компиляторного lowering. Подсказки рендера
не означают аппаратного ускорения. Linux x86-64 JIT проверен локально;
другие архитектуры и эталоны версий Player ещё предстоит проверить.

## 0.2496 — R01/R02: исходная версия ABC-плана и регрессии

[Версия контейнера в плане](../src/avm2/initializer.hpp#L414) фиксируется
[парсером](../src/swf/parser.cpp#L117), переносится в [домен](../src/avm2/domain_resource.cpp#L99)
и сохраняется при [копировании worker](../src/avm2/worker_plans.cpp#L327).
Домен отклоняет неизвестную версию. Это основание для будущих версионных
ограничений классов и API; сами каталоги Player 10.0/10.1 пока не добавлены.
[Тест смешанных версий](../tests/avm2_container_versions.cpp) загружает SWF
9 и 10 в обоих порядках, сравнивает независимые планы после GC и проверяет
статистику JIT. [Тест worker](../tests/avm2_worker_values.cpp) проверяет
исходную версию непосредственно в исполняемом плане рабочего потока;
шесть вариантов в двух версиях и обоих движках, 24 запуска локального
transport. Проверки нативных входов без fallback сохранены.

Расширенная сборка Linux x86-64 Release, player-images, без StyxRPC:
**353 пройдены, 16 пропущены, 0 упали из 369** программ SWF/AVM2/кодеков.
Первый прогон выявил отсутствие правила skip для desktop toolbar без
внешнего SWF/шрифта и устаревшее ожидание запрета дочернего потока
(воспроизводится с библиотекой v0.2494). Тест теперь подтверждает
заглушение только root, доставку PCM дочернего потока и отклонение
повреждённого дочернего блока. Проверка IDE без fixture корректно
пропущена, не считается пройденной.

Команды после конфигурации player-images из R03:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

Для широкого прогона сначала собрать все соответствующие тестовые цели
(или полный проект). 16 пропусков относятся к внешним SWF, инструментам
или отсутствующим возможностям хоста. Полная сборка всех проектов,
физические устройства, другие ABI, каталог API и R03 остаются открытыми.

## 0.2495 — первая часть R03: DefineBitsJPEG4

R01 и R02 остаются в работе; R03 начат. Общий [парсер](../src/swf/parser.cpp)
и [допуск тегов AVM2](../src/swf/avm2_profile.cpp) теперь допускают тег 90
для SWF 10, а [декодер](../src/swf/bitmap.cpp) проверяет восьмибайтовый
заголовок, смещение и единственный точный zlib-поток альфа-канала после
JPEG. Поддержаны встроенные PNG/GIF без отдельного потока альфа.
Ненулевой JPEG DeblockParam отклоняется как неподдерживаемый: сам фильтр
deblocking пока отсутствует. Для PNG/GIF поле не применяется.
AVM1-допуск и остальные новые теги не изменены.

[Новый тест JPEG4](../tests/image_codecs_swf_jpeg4.cpp) проверяет каждый
обрезанный префикс ресурса, версии, лимиты, JPEG/PNG/GIF, альфа-пиксели
текстурной фигуры, FWS/CWS, транзакционную загрузку и входы JIT без fallback.
Linux x86-64 с player-images: JPEG4, JPEG2/3 и PNG/GIF — 3/3 теста прошли.
Не проверены физические устройства, остальные ABI и ненулевой JPEG deblocking.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — первый аудит и допуск версий

База: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Серия | Статус | Доказательства / остаток |
| --- | --- | --- |
| R01 | В работе | Первая сборка Linux x86-64 Release с player-jit выявила устаревшие вызовы декодера фигур в тестах после добавления аргумента версии SWF. Передаётся исходная версия SWF 8, чтобы сохранить тесты зарезервированных битов. Полный baseline, другие ABI и физические устройства ещё требуют проверки. |
| R02 | В работе | SWF 10 с AVM2 допускает прежний проверяемый профиль ABC и тегов без обязательного флага winding в Shape4. Допуск AVM1 сохранён. Будущие версии контейнера отклоняются до распаковки. Версионные каталоги Player 10.0/10.1, ограничения API домена и межверсионные библиотеки остаются открытыми. |
| R03–R25 | Открыты | См. роадмап. Полная совместимость SWF 10, SWF 13, Stage3D и Player 13 не заявляется. |

[Парсер SWF](../src/swf/parser.cpp) разделяет допуск AVM1 и AVM2.
Проверка ABC и тегов сохраняется: одна смена номера заголовка не означает
поддержку новых возможностей. [Тест ABC](../tests/avm2_abc.cpp) проверяет
SWF 9 и 10 в FWS/CWS, отдельный фильм, замену, неверный ABC и лимит
инструкций. [Скалярный тест](../tests/avm2_scalar.cpp) проверяет по 86
значений trace для каждой версии, неверные методы, неподдерживаемые будущие
версии и статистику входов JIT. На Linux x86-64 он прошёл в интерпретаторе
и реальном машинном коде JIT без fallback.
[Тест AVM1](../tests/swf_movieclip_timeline.cpp) подтверждает сохранение
запрета обычного SWF 10 с AVM1.

Воспроизведение из корня репозитория (CMake и Ninja):

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

Все пять выбранных тестов прошли. Дополнительно собраны и успешно
пройдены все 30 изменённых тестовых программ, включая четыре из
первого прогона (31 уникальная программа с учётом AVM1 timeline).
Обнаружены устаревшие якоря документации из предшествующих изменений;
не связанное с этой серией массовое обновление оставлено отдельной задачей. Эта headless-сборка не включает кодеки
изображений, медиа и шрифты; она не заменяет проверку физических устройств/GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
<!-- source-links:end -->
 -V
```

[Нативный CI 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
подтвердил расширенный тест на Linux x86-64 и ARM64 до публикации:
23 точных значения трассы, FWS/CWS, 20 отказов загрузки, 7 ошибок исполнения
на режим, изоляция доменов, GC и слабые подписки. Проверяются входы именно
в нативный JIT и отсутствие fallback. Выборка регрессий SWF/AVM2/кодеков/
worker/каналов/мьютексов на каждой архитектуре: **398 пройдены, 16 пропущены,
0 упали из 414**. После сборки соответствующих тестовых программ выборку
можно повторить следующей командой.

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

Временная проверочная ветка содержала те же исходники и тесты; её отдельный
CI workflow не включён в данный коммит master. Исполнение новой функции
на Windows, macOS и Android пока не проверено. R04 остаётся открытым для
Vector, параметризованных типов, Dictionary и оставшейся семантики AMF3.
Полная совместимость SWF 10 или выше не заявляется.

## 0.2498 — R01: переносимость отмены worker

Предыдущая Windows-сборка Bundled dependencies остановилась на
GCC-специфичных операциях `__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` в C worker.
Новый [платформенный флаг](../ports/stop_flag.h) сохраняет acquire/release
для GCC/Clang, использует [interlocked MSVC](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
на Microsoft и не захватывает второй мьютекс при проверке отмены под
мьютексом канала. [Приватная запись worker](../src/capi/worker_state.h)
вынесена из [реализации жизненного цикла](../src/capi/worker_c.c).
Публичный ABI не изменён; интерпретатор и JIT используют существующий
общий механизм кооперативной отмены.

[Тест отмены каналов](../tests/worker_stop_channel.c): 16 повторов
для send/recv ожидающего worker и отмены до старта (64 нативных потока).
Проверяет повторный stop, реальное исключение отмены, неизменность очереди,
снятие регистрации ожидания. Канал не закрывается для пробуждения worker.
[Справочник остановки worker](WORKER_CANCELLATION.ru.md) разделяет
скриптовую обёртку и прямой блокирующий C API.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **397 пройдены,
16 пропущены, 0 упали из 413** тестов SWF/AVM2/кодеков/worker/каналов/мьютексов,
включая предыдущий тест знакового расширения в нативном JIT.
Ветка MSVC требует подтверждения реальной компиляцией и исполнением
в Windows CI; пока не считаем её проверенной.

## 0.2497 — R03/R04: подсказки рендера и знаковое расширение AVM2

FileAttributes SWF 10 сохраняет UseDirectBlit (0x40) и UseGPU (0x20)
как подсказки по [спецификации SWF v10, с. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
[Чтение документа](../src/swf/document.hpp) отклоняет зарезервированные
биты и эти подсказки у старых контейнеров. [C-запрос метаданных](../src/swf/movieclip_timeline.cpp)
возвращает те же флаги у корня и отдельного клипа после GC.
GPU backend не выбирается и не обещается; программный рендерер работает
по-прежнему.

AVM2 принимает инструкции Player 10 `sxi1` (0x50), `sxi8` (0x51),
`sxi16` (0x52), описанные в [справочнике операций памяти AS3](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
[Декодер](../src/avm2/instruction_decode.cpp) проверяет исходную версию
контейнера в плане, верификатор учитывает один вход и знаковый целочисленный
выход. Пока допуск ограничен профилем SWF 10 и выше; точное разграничение
версий Player и каталогов ещё не выполнено. [Скалярная операция](../src/avm2/scalar.cpp)
маскирует младшие биты и вычисляет знаковый результат определённой
беззнаковой арифметикой. Преобразования примитивов и объектов идут
существующим числовым путём. Оба движка вызывают один C ABI
[`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) из [handlers.cpp](../src/avm2/handlers.cpp);
отдельные реализации инструкций для каждого процессора не нужны.

[Тест](../tests/avm2_swf10_scalar_hints.cpp) проверяет 17 случаев
(границы, отброшенные старшие биты, преобразования примитивов),
все четыре комбинации подсказок, FWS/CWS, оба режима, корень и отдельный
клип после GC. 544 сравнения трасс в 32 запусках инициализатора;
нативный JIT без входов в интерпретатор или fallback.
Девять ошибочных фильмов проверяют старые версии, резервные биты и
нехватку операндов при проверке и транзакционном импорте.

Воспроизведение в сборке player-images (та же конфигурация, что ниже):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **354 пройдены,
16 пропущены, 0 упали из 370** тестов SWF/AVM2/кодеков.
CI Bundled dependencies предыдущей v0.2496: сборки Ubuntu, macOS и Android
arm64 прошли, Windows MSVC остановился на GCC-специфичных атомарных
операциях `worker_c.c` (job 160264903849). Ошибка переносимости остаётся.
Проверка документации всё ещё находит ранее устаревшие ссылки вне этой
серии; несвязанные автоматические изменения не включены.

R03/R04 продолжаются: есть расширение знака, ещё нет domainMemory
load/store, Vector и их компиляторного lowering. Подсказки рендера
не означают аппаратного ускорения. Linux x86-64 JIT проверен локально;
другие архитектуры и эталоны версий Player ещё предстоит проверить.

## 0.2496 — R01/R02: исходная версия ABC-плана и регрессии

[Версия контейнера в плане](../src/avm2/initializer.hpp#L414) фиксируется
[парсером](../src/swf/parser.cpp#L117), переносится в [домен](../src/avm2/domain_resource.cpp#L99)
и сохраняется при [копировании worker](../src/avm2/worker_plans.cpp#L327).
Домен отклоняет неизвестную версию. Это основание для будущих версионных
ограничений классов и API; сами каталоги Player 10.0/10.1 пока не добавлены.
[Тест смешанных версий](../tests/avm2_container_versions.cpp) загружает SWF
9 и 10 в обоих порядках, сравнивает независимые планы после GC и проверяет
статистику JIT. [Тест worker](../tests/avm2_worker_values.cpp) проверяет
исходную версию непосредственно в исполняемом плане рабочего потока;
шесть вариантов в двух версиях и обоих движках, 24 запуска локального
transport. Проверки нативных входов без fallback сохранены.

Расширенная сборка Linux x86-64 Release, player-images, без StyxRPC:
**353 пройдены, 16 пропущены, 0 упали из 369** программ SWF/AVM2/кодеков.
Первый прогон выявил отсутствие правила skip для desktop toolbar без
внешнего SWF/шрифта и устаревшее ожидание запрета дочернего потока
(воспроизводится с библиотекой v0.2494). Тест теперь подтверждает
заглушение только root, доставку PCM дочернего потока и отклонение
повреждённого дочернего блока. Проверка IDE без fixture корректно
пропущена, не считается пройденной.

Команды после конфигурации player-images из R03:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

Для широкого прогона сначала собрать все соответствующие тестовые цели
(или полный проект). 16 пропусков относятся к внешним SWF, инструментам
или отсутствующим возможностям хоста. Полная сборка всех проектов,
физические устройства, другие ABI, каталог API и R03 остаются открытыми.

## 0.2495 — первая часть R03: DefineBitsJPEG4

R01 и R02 остаются в работе; R03 начат. Общий [парсер](../src/swf/parser.cpp)
и [допуск тегов AVM2](../src/swf/avm2_profile.cpp) теперь допускают тег 90
для SWF 10, а [декодер](../src/swf/bitmap.cpp) проверяет восьмибайтовый
заголовок, смещение и единственный точный zlib-поток альфа-канала после
JPEG. Поддержаны встроенные PNG/GIF без отдельного потока альфа.
Ненулевой JPEG DeblockParam отклоняется как неподдерживаемый: сам фильтр
deblocking пока отсутствует. Для PNG/GIF поле не применяется.
AVM1-допуск и остальные новые теги не изменены.

[Новый тест JPEG4](../tests/image_codecs_swf_jpeg4.cpp) проверяет каждый
обрезанный префикс ресурса, версии, лимиты, JPEG/PNG/GIF, альфа-пиксели
текстурной фигуры, FWS/CWS, транзакционную загрузку и входы JIT без fallback.
Linux x86-64 с player-images: JPEG4, JPEG2/3 и PNG/GIF — 3/3 теста прошли.
Не проверены физические устройства, остальные ABI и ненулевой JPEG deblocking.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — первый аудит и допуск версий

База: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Серия | Статус | Доказательства / остаток |
| --- | --- | --- |
| R01 | В работе | Первая сборка Linux x86-64 Release с player-jit выявила устаревшие вызовы декодера фигур в тестах после добавления аргумента версии SWF. Передаётся исходная версия SWF 8, чтобы сохранить тесты зарезервированных битов. Полный baseline, другие ABI и физические устройства ещё требуют проверки. |
| R02 | В работе | SWF 10 с AVM2 допускает прежний проверяемый профиль ABC и тегов без обязательного флага winding в Shape4. Допуск AVM1 сохранён. Будущие версии контейнера отклоняются до распаковки. Версионные каталоги Player 10.0/10.1, ограничения API домена и межверсионные библиотеки остаются открытыми. |
| R03–R25 | Открыты | См. роадмап. Полная совместимость SWF 10, SWF 13, Stage3D и Player 13 не заявляется. |

[Парсер SWF](../src/swf/parser.cpp) разделяет допуск AVM1 и AVM2.
Проверка ABC и тегов сохраняется: одна смена номера заголовка не означает
поддержку новых возможностей. [Тест ABC](../tests/avm2_abc.cpp) проверяет
SWF 9 и 10 в FWS/CWS, отдельный фильм, замену, неверный ABC и лимит
инструкций. [Скалярный тест](../tests/avm2_scalar.cpp) проверяет по 86
значений trace для каждой версии, неверные методы, неподдерживаемые будущие
версии и статистику входов JIT. На Linux x86-64 он прошёл в интерпретаторе
и реальном машинном коде JIT без fallback.
[Тест AVM1](../tests/swf_movieclip_timeline.cpp) подтверждает сохранение
запрета обычного SWF 10 с AVM1.

Воспроизведение из корня репозитория (CMake и Ninja):

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

Все пять выбранных тестов прошли. Дополнительно собраны и успешно
пройдены все 30 изменённых тестовых программ, включая четыре из
первого прогона (31 уникальная программа с учётом AVM1 timeline).
Обнаружены устаревшие якоря документации из предшествующих изменений;
не связанное с этой серией массовое обновление оставлено отдельной задачей. Эта headless-сборка не включает кодеки
изображений, медиа и шрифты; она не заменяет проверку физических устройств/GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
<!-- source-links:end -->
