# FlashVM — дорожная карта SWF 10–51, Stage3D, Flash Player 32 и AIR

**0.2974 · R17 / ModelIO.** [Повторное использование VBO по номеру модели](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md): неизменные номера контекста, без CPU-копии при наличии номера, кеш адресов uniform; проверки клона, замены и исчерпания счётчика.

**0.2973 · R17 / ModelIO.** [Сокращённое чтение с GPU](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md): только консервативная видимая область, без чтения глубины и временного массива области; пустая область не требует передачи.

**0.2971 · R17 / ModelIO.** [Аппаратный каркас](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md): сохранённый EBO, один GL_LINES, без сортировки рёбер и без теста глубины. CPU Graphics остаётся резервом; физический GPU ещё требует проверки.

**0.2969 · R17 / ModelIO.** [Аппаратный вывод сохранённой модели](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md): проекция и освещение в вершинном шейдере, постоянный VBO и framebuffer, одно чтение RGBA; камера просмотрщика без работы AS по каждой грани. Резерв CPU и проверка физического GPU остаются отдельными задачами.

**0.2965 · R26.** [Конечные RGBA16F через GLES](GRAPHICS_AGAL2.ru.md#gles-half-mrt-02965): прямые константы REPLACE, разреженный смешанный MRT, точная упаковка half и транзакция D24/S8; общие half-шейдеры и MSAA остаются на CPU.

**0.2963 · R17/R26.** [Независимые маски и коэффициенты MRT на GLES](GRAPHICS_AGAL2.ru.md#gles-indexed-mrt-02963): GLES 3.2, OES/EXT с полным набором функций; точные разреженные выходы, переносимый D24/S8 и CPU fallback. Проверено на программной Mesa.

**0.2962 · R26.** [Диагностический GLES Standard для SWF25](GRAPHICS_AGAL2.ru.md#standard-gles-02962): гостевой RGBA8 MRT, переключение CPU/GLES с сохранением ресурсов, очередь/потеря, fallback смешанных half-целей. Без аппаратного согласования Standard.

**0.2961 · R17/R26.** [Нативный RGBA8 MRT на GLES3](GRAPHICS_AGAL2.ru.md#gles-mrt-02961): четыре/разреженные выходы, атомарное чтение и fallback на CPU; проверено на программной Mesa. Допуск GLES для гостевых Standard/Extended и физический GPU пока открыты.

**0.2915** · [R17 · Автоматический выбор GPU и проверка Stage3D](STAGE3D_GLES.ru.md). Для baseline и baselineConstrained подключён GLES 3 с возвратом на CPU. Пробная отрисовка и сравнение двух сцен прошли на программной Mesa. Физических адаптеров в среде нет. Нужны прогоны на GPU Linux, Android и Windows, а также проверка времени кадра и ресурсов.

**0.2900** · [Поверхность GLB и пять карт PBR](../../common/modelio/doc/modelio_gltf_decode_surface.ru.md). Сетка принадлежит вызывающему, встроенные изображения заимствуют исходный GLB. Поддержан TEXCOORD_0. Декодирование пикселей и отображение остаются открытыми.

[English](SWF13_3D_ROADMAP.md) · [Текущий статус](SWF13_3D_PROGRESS.ru.md) · [История SWF/FP](SWF_HISTORY.ru.md)

Дата подготовки: 2026-12-25. База: `bhgv/flashVM`, `master`, FlashVM 0.2493 (по `flashVM/VERSION.txt`).

Статус: утверждённое направление разработки, не отчёт о реализованных изменениях. Нумерация R01…R48 относится к этому продолжению и не заменяет существующий план SWF 9. Дополнение 2026-12-26 сохраняет R01–R25 и добавляет R26–R48.

Дополнение R49–R55 от 2026-12-26 (база master 32b741f, FlashVM 0.2558): отдельный профиль AIR; существующие R01–R48 и G1–G7 неизменны. [Подробный план AIR и расширений](AIR_COMPATIBILITY_ROADMAP.ru.md).

## Назначение продукта: переносимый движок приложений и мультимедиа

Основная цель — автономный/встраиваемый переносимый движок приложений, в дальнейшем игр с развитой мультимедиа и 2D/3D. Историческое поведение Flash Player/SWF — профиль совместимости и регрессий, а не требование воспроизвести браузерный плагин. Движок также служит графическим и мультимедийным интерфейсным backend для [DisVM/Limbo](../../disVM/README.ru.md); в обратную сторону DisVM предоставляет FlashVM системные, сетевые и распределённо-кластерные службы. Сохраняем и проверяем этот симбиоз, а не дублируем системную часть в обеих VM.

- **Ядро:** переносимость C90/C++98, общий нативный C ABI для интерпретатора и JIT, управляемые значения, отмена, GC, отладчик и явные интерфейсы потоков-владельцев. ActionScript/FIR и Limbo компилируются штатной цепочкой инструментов. CPU JIT независим от компиляции шейдеров.
- **Frontend:** эквивалентные контракты окон, ввода, шрифтов, графики, звука, видео, захвата и устройств для SDL, Clutter/Cogl, framebuffer и встраивающих хостов. Используем имеющийся C API и платформенные адаптеры; эталонная программная реализация и аппаратное ускорение проверяются отдельно. Не приравниваем браузерные/NPAPI/ActiveX функции к обязательному поведению движка. **Виджеты, контролы, компоновка и взаимодействие реализуются средствами FlashVM и её скриптового слоя, а не нативными наборами виджетов.** Тонкий frontend отвечает за окно/поверхность, вывод, нативный ввод/IME и системные/мультимедийные службы. GTK3/Qt5 — существующие исторические необязательные примеры, не являются задачами или условиями приёмки R01–R55; вернуться к ним только по отдельному решению пользователя после R55.
- **Симбиоз:** FlashVM предоставляет дисплей, ввод и мультимедиа клиентам DisVM/Limbo; DisVM предоставляет FlashVM системные, сетевые и распределённые службы, где это уместно. Сохраняем [StyxRPC](../../lib/styxrpc/README.ru.md), [UniBus](../../lib/libunibus/README.ru.md), каналы и владение worker; обе стороны проверяем реальными интерпретаторами и JIT, а не только односторонней заглушкой. Определяем схемы, сериализацию, время жизни, отключение/переподключение, отмену, backpressure и границы прав. Совместимость существующих протоколов обязательна. Не ожидаем чужую VM при удержании блокировок рендера или GC.
- **Профили:** исторические ограничения API SWF и поведение ошибок сохраняем для неизменённого контента. Политика возможностей автономного хоста настраивается и проверяется отдельно; явно разрешённые файлы, устройства и сетевые службы не обязаны наследовать устаревшие браузерные диалоги. Не переносим автоматически браузерную песочницу на весь движок и не снимаем неявно проверки владения, границ, разрешений или источника. Браузерные/DRM/устаревшие службы можно исключить после явного рассмотрения; остальные пробелы не считаются автоматически принятыми.
- **Приёмка R25 и R48:** дополнительно к версионным тестам запускаем оригинальные автономные приложения (UI/события, локальные данные, звук/видео, 2D/3D) и примеры интерфейса и системно-сетевых служб Limbo↔FlashVM в обоих режимах. В R48 фиксируем результаты платформ и интеграций всей целевой функциональности; при отсутствии проверки различаем отсутствующую реализацию, mock/эталон, эмулятор и физическое устройство.

Все разрывы доступа или среды, отказы возможностей, ограничения оборудования/драйвера, исторический допуск API и нерешённые исключения заносим в [двуязычный журнал ограничений и доступа](SWF_HOST_LIMITS.ru.md). Указываем затронутый этап, наблюдаемый результат, причину или неопределённость, обходной путь если есть, оставшиеся доказательства и команду/CI для воспроизведения. Невыполненный тест не считается пройденным. Пользователь позднее решит, какие необязательные плагинные функции и ограничения платформ можно исключить; до исправления или явного согласования запись остаётся открытой.

## 1. Цели и границы

- **G1:** закрепить обратную совместимость SWF 1–9, AVM1 и AVM2.
- **G2:** Flash Player 10.0–10.3, SWF 10–12; 3D-преобразования display list и `Graphics.drawTriangles`, прочие API соответствующих версий.
- **G3:** SWF 13 / Flash Player 11.0 — Stage3D первого поколения, AGAL 1, ZWS/LZMA и весь целевой каталог Player 11.0.
- **G4:** Flash Player 13.0 / SWF 24 — накопительный набор изменений Player 11.1–13.0, включая новые API Stage3D и нативные workers.
- **Сквозное требование:** один и тот же наблюдаемый результат в режиме интерпретатора и JIT; расширения FlashVM (`Async`, `Channel`, `Mutex`, `Ref`, `Table`, UniBus, StyxRPC, DisVM) сохраняются, но не подменяют стандартные AS3 API.
- **G5:** FP14–20 / SWF25–31, новые профили AGAL и изменения API.
- **G6:** FP21–27 / SWF32–38, учёт GPU, безопасность, медиа и хост.
- **G7:** FP28–32 / SWF39–43 и финальная накопительная приёмка R48.

ActionScript 3.0 — язык, ABC — формат байткода, AVM2 — исполняющая виртуальная машина. SWF 13 и Flash Player 13 — разные цели. Не обещать совместимость с AIR-only API, браузерными плагинами, закрытыми DRM-сервисами и недоступными системными механизмами. Для платформенных API фиксировать проверяемые контракты хоста и честно отмечать ограничения. Не объявлять весь Player совместимым только по номеру заголовка SWF.

| SWF | Player |
|---|---|
| 1–8 | 1–8 (AVM1) |
| 9 | 9 (AVM1/AVM2) |
| 10 | 10.0/10.1 |
| 11 | 10.2 |
| 12 | 10.3 |
| 13 | 11.0 |
| 14 / 15 / 16 / 17 | 11.1 / 11.2 / 11.3 / 11.4 |
| 18 / 19 / 20 / 21 / 22 | 11.5 / 11.6 / 11.7 / 11.8 / 11.9 |
| 23 / 24 | 12 / 13 |
| 25–43 | 14–32 (SWF = FP + 11) |

## 2. Что уже есть и на что опираться

По документации в master: AVM1, AVM2, ABC-верификатор, JIT и GC, общая SWF-сцена и медиа, нативная библиотека AS3, существующие механизмы worker/каналов и Dis IDE. План SWF9_COMPLETION отмечает выполненными программные проверки последнего этапа, включая нативный AS3 toolchain; открыты физические проверки IME, дисплея, ввода, звука и захвата. Ранее опубликована матрица из 2 179 деклараций Player 9 с привязанными тестами; это не доказывает исчерпывающую семантическую эквивалентность. В SWF8_ROADMAP по-прежнему указаны открытые регрессии. Свежий прогон в рамках составления дорожной карты не проводился.

В CMake основное ядро сохраняет C90/C++98 (без расширений компилятора). Компиляторы и инструменты — C99/Coco-R. В текущем `src/avm2/` имеются ABC, типы, матрицы, графика, display-конструкции, ByteArray/AMF3 и реализация Dictionary; их следует проверять и расширять, а не писать заново. Документы разных поколений могут отставать от кода. Исходная проверка каждого шага обязательна.

Существующий SDL3 GPU демо использует GPU-рендеринг текстурированных 2D-треугольников, FlashVM растеризует MovieClip. Clutter3D/Cogl удерживает текстуры 2D MovieClip и композитит их акторы. Это полезно для вывода и композиции, но не эквивалентно Stage3D. Для произвольных SWF документация описывает обычный SDL player. Не переписывать AGG/Cairo ради Stage3D.

## 3. Последовательность серий

Каждая серия — законченный блок с тестами, документацией, примерами, возможностью отдельно откатить изменения. Реализация R05–R07 может идти параллельно с R03–R04 после фиксации профилей; R12–R16 зависят от договора GPU ABI. Проверенные серии публикуются в master обычным fast-forward, без force-публикации; отдельный резервный патч сохраняется.

| Серия | Работы | Приёмка |
|---|---|---|
| R01 | Аудит SWF 1–9, текущих деклараций, профилей JIT, старых feature gaps, сборок. Снять baseline трасс, кадров, событий, затрат GC. | Воспроизводимые результаты; физические проверки выделены отдельно. |
| R02 | Ввести версионную модель: SWF container level, API catalogue / target player, возможности платформы. Диффы законно полученных `playerglobal.swc` для 9, 10.0, 10.1, …, 13.0; отдельно минимальные версии API и поведенческие различия. | Нет утечки новых классов в старых профилях, там где эталон их не предоставляет; mixed Loader проверен. |
| R03 | SWF 10 parser/resource profile: проверить DefineFont4, DefineBitsJPEG4, изменения PlaceObject3 и StartSound2 по спецификации, новые звуковые форматы и метаданные; FWS/CWS, неизвестные теги и границы размеров, вложенные фильмы. | Теги поддержаны с реальными ресурсами, не просто разрешены; ошибки транзакционны. |
| R04 | AVM2 Player 10: `Vector.<int>`, `Vector.<uint>`, `Vector.<Number>`, `Vector.<Object>`, `Vector.<T>`, generic TypeName, `applytype`, typed indexing/coercion, fixed/length, AMF3; Dictionary уже есть — аудит слабых ключей. ByteArray, domainMemory и соответствующие ABC load/store/sign extension инструкции по версиям; проверить `int`/`uint`/NaN, JIT. | Положительные и отрицательные ABC, Flex и native fixtures, сборщик и JIT согласованы. |
| R05 | `Vector3D`, `Matrix3D`, `PerspectiveProjection`, `Utils3D`, `Orientation3D`; матрицы 4×4, decompose/recompose, invert, projectVectors. | Численные эталонные тесты, составные и сингулярные преобразования, дробные координаты. |
| R06 | Display list: z, scaleZ, rotationX/Y/Z, Transform.matrix3D, perspectiveProjection, local3DToGlobal, globalToLocal3D, getRelativeMatrix3D; перспективная проекция плоскостей, иерархия родителей, clipping и hit testing. | Прежний 2D-путь без изменений; поворот MovieClip, nested transform, события мыши/touch совпадают с эталоном. |
| R07 | Graphics: drawPath, cubicCurveTo только с версионного рубежа, drawTriangles, GraphicsPath и IGraphicsData, UV/UVT, culling, перспективная интерполяция; расширенный BitmapData и растеризация перспективных масок. | Тесты границ, индексов, winding, клиппинга, пикселей и взаимодействия с фильтрами. |
| R08 | Player 10: `flash.text.engine` (FTE), TextBlock/TextLine, bidi, шейпинг, DefineFont4/CFF, шрифты; Pixel Bender `Shader`, ShaderData/Job/Filter, PBJ-парсер и ограниченное безопасное выполнение. Остальные API 10 по каталогу (FileReference load/save, SampleDataEvent, Speex и т. п.). | Корпус FTE/PBJ и независимых API; явные ошибки для неподдерживаемых хостом возможностей. |
| R09 | Player 10.1 (SWF 10): multitouch/gesture, прогрессивное медиа и буферы, H.264 путь в MEDIA при наличии SDK; проверить API и временную семантику по 10.1. | 10.0/10.1 различаются как нужно; физические touch/audio отдельно. |
| R10 | SWF 11–12: StageVideo, StageVideoAvailabilityEvent, attachNetStream, viewport, native mouse cursor; для 10.3 — Microphone enhanced options / AEC при наличии адаптера, остальные API по каталогу. | Видео и display list правильно наложены, AV-синхронизация, скрытие/resize, отсутствие HW декодера. |
| R11 | SWF 13: ZWS/LZMA, формат длины и properties, строгие лимиты словаря, декодированного размера и входа, экспорт опционально через linker. Player 11.0: прочие API по каталогу (например, ByteArray.compress алгоритмы, JSON, Socket progress и медиарасширения по версиям). | FWS/CWS/ZWS эквивалентны; fuzz/обрезанные файлы отклоняются без смены активного фильма. |
| R12 | C ABI для графического устройства: context, resource handle, pipeline state, command submission, synchronization, present, readback и context loss. Ввести CPU reference backend и независимый GPU mock. | Headless API, лимиты, жизненный цикл, проверки ABI; без нативных GL объектов в значениях AVM2. |
| R13 | `Stage.stage3Ds`, `Stage3D`, `Context3D`, `requestContext3D`, `context3DCreate`, `ErrorEvent`, driverInfo, режимы, configureBackBuffer, clear, present, dispose; единый механизм регистрации нативных AS3 классов. | Создание асинхронно и корректное освобождение/пересоздание, событие один раз на каждое создание. |
| R14 | VertexBuffer3D, IndexBuffer3D, Program3D, TextureBase, Texture, CubeTexture; uploadFromVector/ByteArray/BitmapData; формат/offset/stride, индексные диапазоны, mipmaps, ATF-компрессия целевого профиля. | Оригинальный цветной и текстурированный треугольник; snapshot после upload, запрет чужих/удалённых буферов и out-of-bounds. |
| R15 | AGAL 1: парсер бинарного bytecode, проверка потоков, регистров, swizzle/mask, sampler bits, opcode и границ; AGAL IR; CPU evaluator + GLSL/GLSL ES emitter, тесты инструкций. | Полный набор допустимых инструкций целевого профиля и корректные ошибки; CPU/GPU результаты в согласованном допуске. |
| R16 | Pipeline: indexed draws, vertex/fragment shaders, clip-space, perspective interpolation, depth/stencil, blend/cull/scissor, sampler states, render to texture/backbuffer, MSAA, readback. | Куб, пересекающиеся полигоны, stencil mask, RTT, cube map, alpha, корректная ориентация текстур. |
| R17 | OpenGL и GLES/EGL, нативный Cogl в приоритете, необязательный адаптер bgfx/ANGLE там, где нативный графический API не подходит, затем SDL3 GPU и нативные провайдеры; прямое включение читаемых исходников и автономный CMake 3.10. [Архитектура/сборка](GRAPHICS_BACKEND_CHOICES.ru.md). | Проверка драйверов и устройств, fallback, offline-сборка и изоляция компиляторов провайдеров. |
| R18 | Композиция: StageVideo → Stage3D → Flash display list, несколько viewport, resize/fullscreen/context lost, GC и render thread; capture / drawToBitmapData semantics. | 2D HUD поверх 3D, видео под ним, unload/reload без утечек/потери событий, исходные SWF 1–12 без регрессий. |
| R19 | Интеграция интерпретатора/JIT и FlashVM extensions; общие handlers, GC root snapshots, lifetime native ресурсов, границы render-thread, отмена команд после unload, nonblocking channels. GPU/CPU profiling и debug. | Режимы совпадают в шести ABI; fuzz, большие сцены, многократное создание и потеря context, teardown. |
| R20 | Coco/R AS3 compiler/linker/Dis IDE: каталог выбранного target-player, Vector/type checking, SWF 10–13 output, SWC/ABC linking, ZWS; сборка примеров и отладка. | Независимо скомпилированные Flex и native SWF, адреса исходных строк, одинаковые trace и кадры.  [Цели C99 SWF9–20](../../disVM/compiler/dvm_compile_as3_project_ex.ru.md) и 192 запуска AVM2 проверены; полная приёмка Dis worker и сравнение Flex открыты. |
| R21 | Приёмка SWF 13 / FP 11.0. Полный каталог API по наблюдаемому поведению, 2D/3D/media/cross VM, независимые приложения. | Релиз G3: реально прошедшие тесты, явные исключения и матрица платформ. |
| R22 | SWF 14–16 / Player 11.1–11.3: диффы каталогов и reference behavior; игровые события ввода, улучшенная работа Stage3D/системных API по версиям. | Версионные матрицы и воспроизводимые тесты каждой версии, а не только последней. Проверен [ограниченный допуск SWF14–17](SWF17_SUBSET.ru.md); каталог/семантика остаются открыты. [Постепенная загрузка mip](AVM2_STAGE3D_STREAMING.ru.md) подключён для FP11.3/SWF16 в 0.2771; GPU/историческая приёмка открыты. |
| R23 | SWF 17–20 / Player 11.4–11.7: стандартные Worker/WorkerDomain/MessageChannel, shareable ByteArray, flash.concurrent Mutex/Condition и atomic operations по версии; Context3D profile `baselineConstrained`, развитие ATF. | Workers имеют ABI/семантику стандартного AS3; FlashVM Channel/Async остаются отдельным расширением; профили ресурсов строго ограничены. Проверен [ограниченный допуск SWF14–17](SWF17_SUBSET.ru.md); каталог/семантика остаются открыты. [Допуск COMPRESSED_ALPHA](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) подтверждён для SWF17. [StageVideo.attachCamera](AVM2_STAGE_VIDEO_ATTACH_CAMERA.ru.md) подключён для SWF17/FP11.4 и проверен смешанными доменами.  [LZMA и raw DEFLATE ByteArray](AVM2_BYTE_ARRAY_COMPRESSION.ru.md), допуски доменов и независимый формат проверены.  [Стандартный жизненный цикл Worker и перенос примитивов](AVM2_STANDARD_WORKERS.ru.md) реализованы; [MessageChannel и копии AMF3](AVM2_MESSAGE_CHANNEL.ru.md) реализованы в 0.2763; [Mutex/Condition FP11.5](AVM2_STANDARD_SYNC.ru.md) реализованы в 0.2765: рекурсивное владение, FIFO, отмена и передача ID; [CAS локальной ByteArray](AVM2_BYTE_ARRAY_ATOMIC.ru.md) реализован в 0.2766; [Общая ByteArray и межпоточный CAS](AVM2_BYTE_ARRAY_SHAREABLE.ru.md) реализованы в 0.2767; [Кодеки общей памяти](AVM2_BYTE_ARRAY_SHARED_CODECS.ru.md) реализованы в 0.2768; [Нативные потребители ByteArray](AVM2_BYTE_ARRAY_NATIVE_CONSUMERS.ru.md) реализованы в 0.2769; [Ограниченный профиль Stage3D](AVM2_CONTEXT3D_PROFILE.ru.md) реализован как ограниченное CPU-подмножество в 0.2770; точное поведение дисплея/драйвера constrained, развитие ATF/графики, другие API и историческая приёмка открыты.  [Допуск SWF18–20 и точные цели](SWF20_SUBSET.ru.md) проверены в 0.2764. **0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым. |
| R24 | SWF 21–24 / Player 11.8–13: `baselineExtended`, RectangleTexture, гостевой допуск ATF v2 (SWF21), размеры 4096 при объявленной поддержке, GameInput и stopAllMovieClips (раннее имя stopAllChildren), `requestContext3DMatchingProfiles` и bufferUsage (12), wrap по U/V и дополнительные Unicode-символы в TextField (13), остальные изменения из каталогов 11.9/12/13. | Profile selection / fallbacks, непотерянные surrogate pairs, gamepad и матрица API каждой версии. [Допуск SWF21–24 и точные цели](SWF24_SUBSET.ru.md) проверены в 0.2772; [ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён в 0.2773; [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md) реализован в 0.2774; остальные API и приёмка открыты. [Согласование профилей Stage3D](AVM2_STAGE3D_PROFILE_MATCHING.ru.md) (0.2775): допуск BASELINE_EXTENDED (FP11.8), фактический Context3D.profile и аппаратное согласование (FP12) с асинхронным отказом CPU-провайдера; реальный extended/GPU остаются открыты. [Подсказка bufferUsage](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) (0.2776): FP12/SWF23, константы STATIC_DRAW/DYNAMIC_DRAW, необязательные аргументы обеих фабрик, нативная метаинформация, аппаратная оптимизация открыта. [RectangleTexture BGRA/NPOT](AVM2_RECTANGLE_TEXTURE.ru.md) — FP11.8/SWF21, один уровень до 2048, загрузка, RTT, clamp/no-mip; extended/packed форматы открыты. (0.2777). **0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены. **0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты. **0.2780:** [Нативное состояние fs](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт. **0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым. **0.2782:** [Нативный GameInput](GAME_INPUT_HOST.ru.md) — контекстный реестр, копии, поколения, атомарные снимки; AVM2 и OS-адаптеры открыты. **0.2783:** [Опрос GameInput AVM2](AVM2_GAME_INPUT.ru.md) — FP11.8/SWF21, три класса, идентичность, enabled и выборки; события, кэш и OS-порты открыты. **0.2784:** [Типизированный GameInputEvent](AVM2_GAME_INPUT.ru.md) — четвёртый класс FP11.8/SWF21, device, три константы, clone, ручная доставка AS3 и GC; автоматическая доставка хоста, CHANGE, кэш и OS-порты открыты. **0.2785:** [Автоматические события GameInput](AVM2_GAME_INPUT.ru.md) — deviceAdded/deviceRemoved при опросе владельца, слабые источники, стабильная идентичность и схлопывание снимков; DEVICE_UNUSABLE, CHANGE, sampleInterval, кэш и OS-порты открыты. **0.2786:** [CHANGE контролов GameInput](AVM2_GAME_INPUT.ru.md) — одно событие на изменённый включённый контрол за тик, включая возврат к прежнему значению; новые выборки отложены, выключение сбрасывает отметки; DEVICE_UNUSABLE, sampleInterval, кэш и OS-порты открыты. **0.2787:** [События доступности GameInput](AVM2_GAME_INPUT.ru.md) — явная нативная доступность без отключения, типизированный DEVICE_UNUSABLE, стабильная идентичность и восстановление enabled; sampleInterval, кэш, полный исторический порядок событий и OS-порты открыты. **0.2788:** [Выборки GameInput](AVM2_GAME_INPUT.ru.md) — sampleInterval int, ограниченные сырые предложения с монотонным временем, последняя выборка кадра при нуле и ограничение частоты при положительном интервале, прежняя прямая публикация; кэш и OS-порты открыты. **0.2789:** [Кэш GameInput](AVM2_GAME_INPUT.ru.md) — start/stop/get, кольцо до 32000 байт на маркер, выбор ID, binary64/NaN, endian/append, транзакционное извлечение; физические адаптеры и точное историческое сравнение открыты. **0.2790:** [SDL2-провайдер GameInput](GAME_INPUT_SDL.ru.md) — видимый самостоятельный плеер, сырые оси/кнопки/hat, hotplug, опрос владельца и баланс ссылок SDL; виртуальный тест, физические устройства и другие хосты открыты. **0.2791:** [Сквозной SDL2-гость](GAME_INPUT_SDL.ru.md) — блокировка целостного обнаружения/чтения; виртуальный SDL до реального ABC: события подключения, CHANGE, кадровые и интервальные выборки, ByteArray, GC и повторное подключение в SWF21/24 обоими движками. **0.2792–0.2794:** [Unicode TextField](STANDARD_TEXT.ru.md#геометрия-скрытого-текста-и-unicode-02792): курсор, выделение и нормализация пар; [диапазоны маски](TEXT_COLOR_RANGES.ru.md#диапазоны-скрытого-unicode-02794). SWF23/24 интерпретатор/JIT, нативные тесты шрифтов; одиночные суррогаты, историческая и платформенная приёмка открыты. |
| R25 | Приёмка Flash Player 13 / SWF 24. Полные регрессии SWF 1–24 и API, внешние библиотеки, hardware/software, документация и воспроизводимые пакеты. | Релиз G4, обе VM и оба режима, заявленные платформы проверены, ограничения не скрыты. |
| R26 | FP14 / SWF25: дифф каталога, Stage3D standard и AGAL2. Расширить общие IR/валидатор AGAL, регистры, инструкции и лимиты по историческим спецификациям; согласование возможностей. | Реальные AGAL2-шейдеры, отрицательные тесты регистров/профилей, CPU/GL/GLES, fallback на поддерживаемый профиль, отсутствие новых API в старых профилях.  0.2795: [Версионный допуск SWF25](SWF25_SUBSET.ru.md); R25 открыт.  0.2796: [Нативный допуск AGAL2](GRAPHICS_AGAL2.ru.md).  0.2797: [Версионное согласование Standard](AVM2_STAGE3D_PROFILE_MATCHING.ru.md#standard-02797).  0.2799: [Расширенный банк fc AGAL2](GRAPHICS_AGAL2.ru.md#fc-02799).  0.2800: [Полный банк vc AGAL2](GRAPHICS_AGAL2.ru.md#vc-02800).  0.2801: [Структурные ветвления AGAL2](GRAPHICS_AGAL2.ru.md#flow-02801).  0.2802: [1024 команды AGAL2 и точный учёт хранилища](GRAPHICS_AGAL2.ru.md#tokens-02802).  0.2804: [Десять varying AGAL2 и полный ABI записей C](GRAPHICS_AGAL2.ru.md#varyings-02804).  0.2806: [Шестнадцать семплеров фрагмента AGAL2](GRAPHICS_AGAL2.ru.md#samplers-02806).  0.2807: [Ограничение работы CPU-шейдеров AGAL2](GRAPHICS_AGAL2.ru.md#draw-work-02807).  0.2808: [Выборка TEX без mip в ветвлениях AGAL2](GRAPHICS_AGAL2.ru.md#flow-tex-02808).  0.2810: [Выровненные производные фрагментов](GRAPHICS_AGAL2.ru.md#derivatives-02810).  0.2811: [Производные текстур без mip](GRAPHICS_AGAL2.ru.md#derivative-textures-02811).  0.2812: [Выровненный неявный mip в квадратах производных](GRAPHICS_AGAL2.ru.md#derivative-mip-02812).  0.2813: [Производные после слияния ветвей AGAL2](GRAPHICS_AGAL2.ru.md#derivative-reconvergence-02813).  0.2814: [Отбрасывание после зависимостей квадрата](GRAPHICS_AGAL2.ru.md#derivative-kill-02814).  0.2815: [Программируемая глубина фрагмента AGAL2](GRAPHICS_AGAL2.ru.md#fragment-depth-02815).  0.2816: [Полные результаты фрагмента MRT](GRAPHICS_AGAL2.ru.md#mrt-results-02816).  0.2817: [Атомарный CPU-растр нескольких целей](GRAPHICS_AGAL2.ru.md#mrt-draw-02817).  0.2818: [Квадраты производных на одинаковых пробах MSAA](GRAPHICS_AGAL2.ru.md#derivative-msaa-02818).  0.2821: [Mip после слияния ветвей](GRAPHICS_AGAL2.ru.md#converged-flow-mip-02821).  0.2822: [Нативное хранение и выборка RGBA16F](GRAPHICS_AGAL2.ru.md#rgba16f-storage-02822).  0.2823: [Смешанный нативный MRT RGBA16F](GRAPHICS_AGAL2.ru.md#rgba16f-mrt-02823).  0.2825: [Смешивание RGBA16F](GRAPHICS_AGAL2.ru.md#half-blend-02825).  0.2826: [Цели RGBA16F с выбором грани и MSAA](GRAPHICS_AGAL2.ru.md#half-scope-02826).  0.2827: [MSAA для MRT и смешивание по выходам](GRAPHICS_AGAL2.ru.md#mrt-msaa-02827).  0.2828: [Явное включение Standard на CPU и гостевой AGAL2 в SWF25](GRAPHICS_AGAL2.ru.md#guest-standard-02828).  0.2829: [Гостевые текстуры RGBA16F и отрисовка SWF25](GRAPHICS_AGAL2.ru.md#guest-half-02829).  0.2831: [Несколько целей рендеринга SWF25 Standard](GRAPHICS_AGAL2.ru.md#guest-mrt-02831). |
| R27 | FP15 / SWF26: снятие обязательной очистки после setRenderToTexture, корректное переиспользование depth/stencil; контракт масштаба хоста и пикселей. Отдельно AIR mobile и FP. | Последовательности preserve/clear, форматы attachment, потеря контекста, viewport и hit test при дробном zoom.  0.2832: [Цели SWF26 и профили вызывающего кода FP15](SWF26_SUBSET.ru.md#targets).  0.2833: [Очистка целей FP15 и перенос D24S8](SWF26_SUBSET.ru.md#preserve).  0.2834: [Масштаб Stage и координаты устройства](SWF26_SUBSET.ru.md#zoom). |
| R28 | FP16 / SWF27: standardConstrained, точные лимиты и матрица возможностей. | Согласование контекста и отказ, граничные шейдеры/текстуры на CPU и доступных GPU; без ложной поддержки возможностей.  0.2835: [Инструменты SWF27 и предел FP16](SWF27_SUBSET.ru.md#targets).  0.2837: [Standard Constrained на CPU](SWF27_SUBSET.ru.md#limited). |
| R29 | FP17 / SWF28: аудит исторических SWC/членов API и поведения, исправлений Stage3D/драйверов; только подтверждённые публичные изменения. | Положительные и отрицательные fixture для версии, переходы состояния и регрессии старых профилей.  0.2838: [SWF28, FP17 и сравнение исторических SDK](SWF28_SUBSET.ru.md#targets). |
| R30 | FP18 / SWF29: гостевой допуск ATF v3, Stage3D zoom, resize, HiDPI, embedding; отделить особенности плагина от независимого host-контракта. | Пиксельное совмещение, композиция и ввод при изменении размеров/масштаба во frontend.  0.2840: [SWF29 и raw ATF v3](SWF29_SUBSET.ru.md#targets).  0.2841: [Плотность пикселей Stage3D и масштаб браузера](SWF29_SUBSET.ru.md#scale). |
| R31 | FP19 / SWF30: Array/Vector insertAt/removeAt, coercion, отрицательные индексы и fixed Vector; диагностика ошибок Stage3D. | Типизированные/generic Vector, разреженные Array, исключения, корни GC и реальный JIT, доступность по версии; эталон ошибок GPU.  0.2843: [SWF30 и методы коллекций FP19](SWF30_SUBSET.ru.md#targets). |
| R32 | FP20 / SWF31: метаданные ориентации видео и преобразования, доступные host-опции ускорения; исследовать instancing, AIR-only drawTrianglesInstanced отдельно. | Повёрнутые клипы, timestamps, композиция, смена capability; не добавлять AIR-only метод в FP без доказательств. Рубеж G5 — FP14–20.  0.2844: [SWF31, FP20 и поворот StageVideo](SWF31_SUBSET.ru.md#targets). |
| R33 | FP21 / SWF32: Context3D.totalGPUMemory, учёт и жизненный цикл буферов, текстур, программ и поколений контекста. | Выделение/освобождение/recreate, бюджеты, отложенное удаление, разграничение CPU/GPU.  0.2846: [SWF32 / Context3D.totalGPUMemory](SWF32_SUBSET.ru.md#targets). |
| R34 | FP22 / SWF33: точный дифф API/сборки и стабильность хоста; изменения установщика и AIR HTMLLoader не относятся к VM. | Каталог, смешанный Loader, повреждённые ресурсы и сброс контекста.  0.2846: [SWF32–33, память GPU и восстановление Loader](SWF33_SUBSET.ru.md#targets). |
| R35 | FP23 / SWF34: изменение локальной file/network-песочницы, origin, политики доступа и явные разрешения хоста. | Запрет неразрешённого доступа к сети/файлам, trusted/local-режимы, положительные/отрицательные тесты Loader/URLLoader/Socket/ExternalInterface; без зависимости от браузерного плагина.  0.2847: [SWF34, FP23 и локальные разрешения AVM2](SWF34_SUBSET.ru.md#targets). |
| R36 | FP24 / SWF35: метаданные сферического/equirectangular видео; проверить точные члены NetStream, callback и кодеки; отрисовка отдельно от метаданных. | Оригинальные fixture потоков/метаданных, ориентация, timestamps, seek, отсутствующие поля и fallback хоста.  0.2848: [SWF35 и метаданные сферического видео](SWF35_SUBSET.ru.md#targets). |
| R37 | FP25 / SWF36: проверить раздельные разрешения HTTP/HTTPS для камеры и микрофона из FP24, возможности Linux-хоста, аудит мультимедиа. | Изоляция разрешений, отказ/отзыв, выбор источника, жизненный цикл capture; отдельно mock и физические тесты.  0.2850: [SWF36 и выдача устройств по URL фильма](SWF36_SUBSET.ru.md#targets). |
| R38 | FP26 / SWF37: векторная печать/Direct2D там, где доступно; переносимый контракт PrintJob/backend и аудит API. | Векторный вывод или явный отказ хоста, отмена, геометрия страниц и прежнее поведение PrintJob.  0.2851: [SWF37 и переносимые векторные страницы](SWF37_SUBSET.ru.md#targets). |
| R39 | FP27 / SWF38: AudioDeviceManager/AudioOutputChangeEvent, перечисление, разрешённая пользователем смена устройства вывода, hotplug. | Mock и физическая смена устройства, порядок событий планировщика, сохранение playback, отсутствие deadlock, отказ и неподдерживаемые устройства. Рубеж G6 — FP21–27.  0.2852: [SWF38 и выбор аудиовыхода с разрешения хоста](SWF38_SUBSET.ru.md#targets). |
| R40 | FP28 / SWF39: регрессии памяти Stage3D, файлового диалога, воспроизведения; точный дифф API; закрытый DRM вне цели. | Стресс утечек/teardown GPU, согласие/отмена при выборе файла, поддерживаемое медиа и явная граница DRM.  [0.2853](SWF39_SUBSET.ru.md#targets). |
| R41 | FP29 / SWF40: сопровождение и безопасность; сравнить исторические каталоги/сборки, не предполагать новые AIR API. | Воспроизводимые допуск, traits и поведение версии; корпус регрессий/fuzz парсера, верификатора, декодеров.  [0.2853](SWF40_SUBSET.ru.md#targets). |
| R42 | FP30 / SWF41: исторический дифф API/поведения, безопасность runtime/render/host, переносимость. | SWF41 и старые профили, фактический JIT на шести ABI, повреждённые входы и возможности хоста.  [0.2853](SWF41_SUBSET.ru.md#targets). |
| R43 | FP31 / SWF42: сверка исторических API/сборок и исправлений хоста, медиа, Stage3D. | Регрессии каждого профиля: загрузка, события, медиа, память; без переноса возможностей AIR SDK по предположению.  [0.2853](SWF42_SUBSET.ru.md#targets). |
| R44 | FP32 / SWF43: последняя международная версия Adobe Player, полный подтверждённый публичный каталог и поведение финальных сборок. Не переносить EOL-блокировку запуска и автообновлялку Adobe во FlashVM. | SWF43 положительные/отрицательные/смешанные ролики, строгий рубеж SWF43 против AIR 33.1/SWF44 вне цели, различия сборок и явные неподдерживаемые API.  0.2853: [SWF39–43 в инструментах AS3 и VM](SWF43_SUBSET.ru.md#targets). |
| R45 | Toolchain и IDE для FP14–32/SWF25–43: Coco/R C99, FIR/ABC, каталоги traits, linker, FWS/CWS/ZWS, выбор цели, отладка и глобальная справка RU/EN. | Независимые компиляторы и нативный вывод для каждой цели, отказ future API и неверной версии SWF, source maps, Run/Debug интерпретатор/JIT, ссылки офлайн-справки и примеры.  [0.2853](SWF43_SUBSET.ru.md#targets). |
| R46 | Безопасность и жизненный цикл SWF1–43: sandbox, verifier, ограниченные декодеры, callback, GC/Worker/atomics/остановка очередей, GPU handles и бюджеты. | Отрицательные/fuzz-тесты и санитайзеры, отсутствие новых утечек/deadlock, изолированные host capabilities и воспроизводимые проверки.  [0.2853](SWF43_SUBSET.ru.md#targets). |
| R47 | Полная матрица frontend/backend, платформ и производительности: CPU reference, OpenGL, GLES/EGL, опционально bgfx/ANGLE, SDL3 GPU и Clutter/Cogl, SDL/fbdev и медиа-хосты; шесть CPU ABI. | Физические Linux/Windows x64, Android arm64 отдельно от native/QEMU, допуски пикселей/событий/времени, модель устройств/драйверов, ограниченные нагрузки.  [0.2853](SWF43_SUBSET.ru.md#targets). |
| R48 | Финальная накопительная приёмка Flash Player 32 / SWF43: воспроизводимые сборки, оригинальные примеры/уроки, документация API RU/EN, открытые пробелы и происхождение fixtures; сохранить рубеж R25. | SWF1–43, обе VM и оба режима, точный каталог, внешний корпус, результаты по платформам/backend и явные исключения. G7 только при выполнении или согласованных ограничениях всех заявленных работ.  [0.2853](SWF43_SUBSET.ru.md#targets). |

### Обмен моделями и просмотрщик (независимое расширение)

Параллельно R12–R18 используется [ModelIO](../../common/modelio/README.ru.md) для обмена моделями независимо от графики, см. [план сцен/CAD/просмотрщика](../../common/modelio/doc/ARCHITECTURE.ru.md). Реализованы STL ASCII/binary и нативный обмен STEP в доверенной памяти через C ABI; STEPcode включён по умолчанию, поддерживает AP203/AP203e2/AP214/AP242 и генерирует C99-таблицы. OCCT отложен. OBJ реализован ([API](../../common/modelio/doc/OBJ.ru.md)); [ограниченная плоская триангуляция](../../common/modelio/doc/modelio_obj_triangulate.ru.md) реализована; [ограниченное чтение/запись MTL, типизированные опции карт и точный поиск](../../common/modelio/doc/MTL.ru.md) реализованы; [ограниченный PLY ASCII/binary LE/BE](../../common/modelio/doc/PLY.ru.md) реализован; оставшиеся расширения/разрешение ресурсов MTL, семантика сцены glTF ([контейнер GLB](../../common/modelio/doc/GLB.ru.md) и [извлечение примитива](../../common/modelio/doc/GLTF.ru.md) и [запись сетки](../../common/modelio/doc/modelio_gltf_encode_mesh.ru.md) реализованы), произвольные атрибуты и преобразования PLY, безопасный гостевой допуск, точный импорт сцены, AS-обвязка и просмотрщик открыты. R45/R47 — проверка интерпретатора/JIT и доступных рендереров. Расширение не закрывает R17/R18.

## 4. Два разных 3D-пути

### 4.1 SWF 10: 2.5D в обычной сцене

DisplayObject остаётся плоским, но его плоскость можно трансформировать в 3D. Сохраняется логика display list: порядок потомков, маски, события, hitTest, alpha и blending; глобальный depth buffer для всей display list не нужен и может нарушить совместимость. Для объекта в перспективе использовать пересечение луча с локальной плоскостью в обратном преобразовании, не округлять координаты до int. Учесть клиппинг до деления на w и случай w≈0 по эталонному поведению.

Graphics.drawTriangles принимает спроецированные 2D-вершины и опциональные UVT. Это соседний путь, а не тот же API, что Context3D.drawTriangles. Существующий AGG/Cairo сохраняется для векторных текстур. Там где достаточно аффинного случая, сохранять прежнюю оптимизацию. Для перспективы можно растрировать локальную поверхность и проецировать её с нужным качеством или преобразовать геометрию, проверяя Flash-семантику.

### 4.2 SWF 13: полноценный Stage3D

Stage3D — отдельная программируемая машина рендеринга, в том числе для ускорения 2D Starling. Она не предоставляет готовые объекты Mesh/Camera/Light, физику или модельный формат — этим занимаются AS3-библиотеки, например Away3D, или приложение.

```
              AS1/AS2                  AS3 / ABC
                 |                        |
                AVM1                     AVM2
                 |            +-----------+-----------+
                 |            |                       |
        existing display list +                    Stage3D
                 |            |                       |
         AGG/Cairo raster  3D math/UVT      Context3D state + handles
                 |            |                       |
                 +------------+              command stream + AGAL IR
                 |                            /              \
             2D layers                    CPU backend         GPU backend
                 |                            \              /
                 |                             Stage3D surfaces
                 |                                   |
                 +-------- compositor <--------------+
                              ^
                           StageVideo
                              |
                      platform/window present
```

Снизу вверх: фон и видеоплоскости StageVideo, затем Stage3D viewport, затем обычные объекты Flash. Очерёдность нескольких viewports, права доступа и конкретный readback проверить по историческим API. `present()` публикует backbuffer Stage3D, не обязательно превращает каждый вызов в отдельный swap окна.

## 5. Предлагаемое дерево модулей

Существующие пути не перемещать без необходимости. Ниже — имена новых или расширяемых подсистем, не утверждение об их наличии в master.

```
flashVM/
  src/
    swf/                 # parser, tag profiles, ZWS
    avm2/                # standard native AS3 bindings, Vector, version gates
    avm2/geom3d/         # proposed 3D native objects
    avm2/stage3d/        # proposed native bindings
    render/             # preserve 2D, add compositor/projective path
    render3d/           # proposed independent graphics core
      common/           # resources, state, limits, command stream
      agal/             # decoder, validator, IR, CPU/GLSL emitters
      software/         # reference renderer
      opengl/           # desktop GL backend
      gles/             # EGL/GLES backend, mobile
      sdlgpu/           # optional SDL3 GPU backend
      clutter3d/        # optional integration
    multimedia/         # extend StageVideo and audio/video adapters
  include/flashvm/render3d.h   # proposed stable C ABI
  examples/stage3d/            # original AS3 source + instructions
  tests/stage3d/               # CPU headless, GPU, AVM2, fuzz fixtures
  doc/                         # matrices, API, RU/EN guides
```

В C ABI использовать проверяемые дескрипторы и переносимые типы фиксированной ширины согласно действующему стандарту C90/C++98. Внутреннюю реализацию можно писать на C++98. Backend владеет ресурсами GPU; объект VM ссылается на проверяемый дескриптор с поколением и контекстом-владельцем. Зависимости явно объявлены и опциональны: ядро без графики должно собираться. Не включать тяжёлый компилятор шейдеров незаметно для всех профилей.

## 6. GPU strategy

| Backend | Purpose | Order |
|---|---|---|
| CPU software | Headless, Linux framebuffer, reference images, graceful fallback without GPU | Foundational reference, initially small subset; complete semantics before claim |
| Desktop OpenGL | Existing SDL2 window and Linux/Windows GPUs; GLSL from AGAL | First accelerated implementation |
| OpenGL ES / EGL | Android arm64; common restricted functionality | First mobile port, negotiate required extensions; do not claim GLES2 feature parity by default |
| SDL3 GPU | Existing SDL3 capability, Vulkan/D3D12/Metal as provided by SDL | After graphics ABI; shader formats via AGAL IR and explicit translation pipeline. SDL_RenderGeometry alone is not sufficient. |
| Clutter3D / Cogl | Existing embedding and retained layers; optionally share the host context | After baseline; verify sharing, state restore, presentation ownership |
| GTK3/Qt5 (исторические примеры) | Не обязательные хосты, без роли в реализации виджетов FlashVM | Вне R01–R55; только по отдельному решению пользователя после R55 |

On Linux fbdev, GPU rendering requires another platform facility; direct fbdev output itself is not a GPU API. CPU fallback reliable; optional EGL/DRM/KMS separately. Software fallback can first be deterministic rather than fast; optimize tiled rasterization/SIMD afterwards with scalar fallback. No need to invent GLSL APIs in ActionScript; accept native AGAL bytes via Program3D.upload. AGAL assembly utilities only for examples/dev tooling.

## 7. AGAL and Context3D details

- Stage3D, Context3D, Context3DRenderMode and constants defined by the particular Player version, not all modern AIR-only additions.
- Context3D.createVertexBuffer/createIndexBuffer/createProgram/createTexture/createCubeTexture; typed array and byte uploads; dispose, recreation on context loss.
- Context3D.configureBackBuffer, clear, setProgram, setProgramConstantsFromVector/Matrix/ByteArray, setVertexBufferAt, setTextureAt, drawTriangles, present.
- setBlendFactors, setDepthTest, setCulling, stencil setters, scissor, color mask, render-to-texture/backbuffer, drawToBitmapData. Enforce version-specific limits on constants, attributes, varyings, textures, samples, instructions, formats.
- Decode AGAL 1 binary header/operands; reject invalid registers, instruction encodings, sampler options and stage restrictions. Preserve indirect indexing semantics, component swizzles and write masks. Test mov, add/sub/mul/div, min/max, reciprocal/rsqrt, dot/cross, matrix ops, sin/cos, comparisons, tex, kil, and other listed instructions; do not admit later opcodes inadvertently.
- AGAL IR → GLSL desktop/GLSL ES; CPU interpreter for vertex and fragment shaders. Optional SPIR-V/HLSL/MSL using additional translators on backends that require them. Treat shader compilation/link failures as AS3 errors where specified. Shader cache keyed by bytecode, profile, backend and relevant state.
- Define coordinate convention conversion centrally: depth range, y orientation, viewport origin, texture orientation, winding, packing, color formats, premultiplication, matrix order. CPU reference and GL paths compare against independent Flash fixtures.

Pixel Bender PBJ (Player 10) is **not** AGAL. Reuse backend infrastructure but provide a separate decoder/semantic frontend and reports; no need to change existing ABC interpreter for GPU bytecode except native API calls and marshaling.

## 8. Threads, garbage collection, JIT and interoperability

Интерпретатор AVM2 и JIT вызывают общие нативные обработчики. Сложные операции реализуются один раз через C ABI, а таблица обработчиков используется и интерпретатором, и эмиттером JIT (см. [handlers](../src/avm2/handlers.cpp), [native](../src/avm2/native.cpp)). Ошибки, корни GC и точки отладки сохраняют общий контракт. Тесты должны подтверждать реальный вход в машинный код без fallback. JIT compiles ABC to CPU instructions; GPU programs compile via the separate AGAL path. Do not add a per-CPU JIT for GPU shader logic. Retain all six established Linux ABIs (x86, x86-64, ARMv7, ARM64, RV32, RV64).

Render-thread rules: only the owner thread accesses graphics API handles; record immutable command data and validated bounds on VM side, keep resources alive until GPU completion. Free only after fence completion and invalidation; context lost retires generation. Queued uploads snapshot or pin memory with clear GC roots. Render jobs must not call user code with a GPU lock held; deliver context/error/resize events back to the VM scheduler. Cancel pending jobs on Loader unload, worker cancellation and process shutdown. Preserve `Async`, `Channel`, `Mutex`, `Table`, `Ref` contracts; optional cross-worker render messages through existing channels but do not expose raw GL handles through StyxRPC or allow arbitrary mutation of display objects across threads. GPU budget separate from VM/decoded-SWF budget; check integer overflow, broad resource counts, shader and draw complexity.

Standard Adobe Workers (later milestone) are separate from existing FlashVM workers. Implement WorkerDomain, state, messages, shared bytes, atomics and mutex semantics against reference; reuse proven internal primitives without exposing extensions in standard namespaces or pretending exact correspondence.

## 9. Native compiler, linker and IDE

- Read versioned API definitions and compare declared traits/signatures, including static constants and getters/setters independently. Extend native source compiler to emit actual ABC for new instructions/types and versioned API; verify through Flex-built independent fixtures. Keep existing FIR/AVM1 tutorial path distinct; don't silently replace the working AS3 ABC pipeline with FIR AVM1 bytes. If future FIR is unified, give it explicitly typed AVM2 lowering and a separate backend.
- Linker target must support SWF 10–43 with resource placement, DoABC, SymbolClass, assets and proper FWS/CWS/ZWS options. Keep current build flags intact; expose proposed `--target-swf` and `--target-player` only after defining version compatibility rules.
- IDE target selector, native signatures/code completion, matrix/scene inspector, render statistics and frame capture. Build/Run/Debug reproducible both interpreter/JIT. Debugger can inspect AS3 properties and handles, not raw GPU pointers; optional capture of sanitized AGAL IR and command metadata.
- No need to implement scene graph framework (Away3D) or game engine inside VM. Run compatible open-source examples from their appropriate historical revisions, record licenses and source provenance; core tests should use original minimal samples.

## 10. Test plan and release criteria

1. Per API matrix: SWF version/Player version, AS namespace/member, class traits, expected behavior/error, source/test references, interpreter/JIT, supported backends, result. Counts distinguish pass/fail/skip/unmapped/absent. Existence-only/stub tests do not close behavior scope.
2. SWF parsing: positive/negative FWS/CWS/ZWS, truncated compressed stream, bad tags/lengths and LZMA dictionary limits, nested movies, AVM1/AVM2 mixed load. No regression in old parser transactional behavior.
3. Geometry: vector/matrix operations, projection/unprojection with fractional coordinates, nested transformations, edge-on, near-zero w, hit tests, perspective textures, masks/alpha.
4. Stage3D samples: clear; colored triangle; texture quad; rotating cube; depth intersections; stencil and scissor; blend; mipmaps/cube map; render-to-texture and readback; video behind and 2D HUD above Stage3D; resize, context loss and recreation. AGAL opcode corpus and corrupted shaders, invalid resources, wrong stride/index bounds. No false successful context.
5. Cross-VM: AS3 concurrency/extensions, GC stress during GPU work, unload/reload and resource lifetime, architecture-safe float and integer behavior, independent Flex and native build. No new leaks or deadlocks.
6. Platforms: six Linux ISA interpreter/JIT via native and QEMU where appropriate; physical Linux x64 and Windows x64, Android arm64 GPU, optional macOS/fbdev and Clutter/SDL3 backends. Physical keyboard (desktop), touch (mobile), IME, sound and camera separately. QEMU userspace establishes ABI/CPU behavior, not physical GPU compatibility.
7. Reference: legal existing SWFs/reference runtimes or independent open-source tests. Compare traces, event order and framebuffer captures; numerical tolerances for rasterization recorded rather than exact hardware-independent hashes; original assets. Run original small samples and representative compatible Starling/Away3D versions. Test SWF 1–43 as accumulated regression, report unsupported areas and features that depend on platform/codec.
8. Budget: frame CPU/GPU time, draw calls, uploads per frame, allocations, GPU bytes, GC pause, teardown and compile latency. 30/60 FPS are measured target goals, not promise; report scene/resolution/driver and percentiles. Existing 2D performance regression threshold set after baseline measurements.

Предлагаемые рубежи: G1 после R01 и устранения выявленных блокирующих пробелов; G2 после R10; G3 после R21; G4 после R25; G5 после R32; G6 после R39; G7 после R48. Не заявлять проценты готовности до построения каталога и свежего прогона. Для каждого нового компонента подготовить тесты и соответствующие README/API; документация репозитория — на русском и английском. Сохранить независимую сборку проектов.

## 10.1. Приёмка дополнения FP14–32

Для каждой пары SWF25–43 / FP14–32 хранить отдельные строки матрицы: подтверждённые публичные traits из исторического playerglobal, ограничения платформы, поведение/ошибки по конкретной сборке. Нет доказанного изменения — не изобретать тег, опкод или класс. SWF44 (AIR 33.1) и более поздние AIR-only, современные HARMAN/AIR SDK, закрытый DRM, браузерный плагин и внутренние корпоративные/региональные версии не входят автоматически в историческую цель R01–R48. Отдельная область AIR определена в R49–R55 ниже. Исходные fixtures и собственные C89 API должны работать без зависимости от закрытого плеера; исторические эталоны используются только из законных источников.

На каждом шаге проверить реальный машинный вход JIT вместе с интерпретатором; для сложных функций один C API и общие тесты. Версионные таблицы, примеры, учебные материалы, ссылки глобальной справки и IDE обновляются синхронно RU/EN. R25 остаётся отдельной приёмкой FP13, а R48 — самостоятельной финальной приёмкой FP32. Поддержка Adobe прекратилась 31.12.2020; блокировка воспроизведения с 12.01.2021 не является нужной семантикой свободного проигрывателя.

## Межэтапные и отложенные задачи

Реестр дополняет нумерованные серии, а не закрывает их. Свидетельства
выполненных подэтапов и недоступных проверок — в [журнале прогресса](SWF13_3D_PROGRESS.ru.md)
и [реестре ограничений](SWF_HOST_LIMITS.ru.md).

| Область | Состояние и следующая приёмка |
| --- | --- |
| R14–R17, графика | AGAL1/CPU, цвет, D24S8, RTT, readback и неявный LOD имеются. [2x/4x/8x пробы backbuffer и RTT resolve](GRAPHICS_MULTISAMPLE.ru.md) реализованы. [Допуск AS3 0/2/4/8 backbuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) и [RTT](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) подключён; [Нативный импорт raw ATF старого формата и v2/v3 2D DXT1/DXT5, ETC1 RGB/двойной альфы ETC1, PVRTC1 RGB/RGBA и ETC2/EAC v3](GRAPHICS_ATF.ru.md) реализован; [независимое декодирование и публикация ATF](FVM_GRAPHICS_ATF_IMAGE_DECODE.ru.md) реализованы; [ограниченная фоновая нативная очередь](FVM_GRAPHICS_ATF_QUEUE_CREATE.ru.md) реализована; [синхронный и ограниченный асинхронный AS3 ATF 3 DXT1/ETC1/PVRTC1](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) и логические форматы AGAL подключены; [гостевой COMPRESSED_ALPHA (FP11.4/R23)](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md) реализован для старого raw ATF 5 в обеих формах загрузки; [Постепенная загрузка mip](AVM2_STAGE3D_STREAMING.ru.md) реализован на CPU; асинхронная передача/стриминг GPU, версионные кубы/JPEG XR/LZMA, приёмка ASC, аппаратура и историческое соответствие открыты. [Выбор бэкендов](GRAPHICS_BACKEND_CHOICES.ru.md): нативный Cogl в приоритете, исследование Vulkan, опциональные bgfx/ANGLE, Zink, Diligent Engine, SDL GPU. Включать только необходимые исходники и лицензии; Noop не растеризатор.  [Нативный диапазон mip](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF_IMAGE_AT.ru.md); [ATF v2 для SWF21+](AVM2_STAGE3D_ATF_V2.ru.md) подключён; гостевой sparse ATF и v3 открыты. |
| Вычисления | [Scalar/SIMD FFT](COMPUTE_ACCELERATION.ru.md) и [допуск GPU/DMA](COMPUTE_PROVIDER.ru.md) имеются. Нужны реальные ускорители, DSP, кодеки, криптография/сжатие, SVE/RVV и измерения скорости/задержки; наличие loader не доказывает аппаратную работу. |
| Мультимедиа и AEC | [Расширенный захват](AVM2_MICROPHONE_ENHANCED.ru.md) и опциональный [FFT-эксперимент 5→3](MICROPHONE_SPECTRAL.ru.md) имеются. Проверить разговор, разборчивость, задержку и обратную акустическую связь. Адаптивный AEC с опорным сигналом, оценкой задержки и подавлением остаточного эха — отдельная задача; проверять платформенные адаптеры media/camera/TTS/STT. |
| ModelIO / CAD | [План форматов и просмотрщика](../../common/modelio/doc/ARCHITECTURE.ru.md): STL, индексный OBJ, ограниченная плоская триангуляция вогнутых граней и доверенный обмен STEP имеются. [Чтение/запись MTL, опции карт и точный поиск](../../common/modelio/doc/MTL.ru.md) реализованы. [Чтение/запись подмножества PLY с UV вершин/углов, нормалями/RGBA граней и явными цветными рёбрами](../../common/modelio/doc/PLY.ru.md) реализовано. Оставшиеся расширения/разрешение ресурсов MTL, расширенное PLY, семантика сцены glTF ([контейнер GLB](../../common/modelio/doc/GLB.ru.md) и [извлечение примитива](../../common/modelio/doc/GLTF.ru.md) и [запись сетки](../../common/modelio/doc/modelio_gltf_encode_mesh.ru.md) реализованы), гостевой API сцены и 3D-редактор открыты. [Просмотрщик AS3 в IDE](../../ide/tutorials/viewer-3d.ru.md) работает с отдельными OBJ/SMD, камерой и IK/FK-позами через Graphics. [Проверка Stage3D](../../ide/tutorials/flash-3d-api-host.ru.md) выводит тестовые сетки через CPU или проверенный GLES. Прямой мост ModelIO и дальнейшее расширение исполнения AGAL на GPU остаются в плане. Сохранить STEPcode по умолчанию в полной сборке и четыре отключаемых схемы; C99-дескрипторы не полная C-реализация. Исследовать exp2c вместо exp2cxx; OCCT оставить отложенным опциональным ядром B-rep, булевых операций, NURBS и тесселяции без полного импорта. [Статическая иерархия GLB](../../common/modelio/doc/modelio_gltf_decode_scene.ru.md) реализована; полная сцена открыта.  0.2860 · [Переносимые таблицы имён STEPcode](../../external/stepcode/README.ru.md#portable-names). 0.2875: [Камеры GLB и матрицы проекции](../../common/modelio/doc/modelio_gltf_decode_camera.ru.md). 0.2878: [Метаданные PBR-материала GLB](../../common/modelio/doc/modelio_gltf_decode_material.ru.md).  0.2884: [Метаданные текстур и sampler GLB](../../common/modelio/doc/modelio_gltf_decode_texture.ru.md). 0.2892: [Заимствованный срез встроенного изображения GLB](../../common/modelio/doc/modelio_gltf_view_image.ru.md). |
| Инструменты и платформы | R20 и R45: завершить версионные traits/члены, Coco/R и FIR, форматы линкера, target IDE и карты исходников. Сохранить DisVM, каналы, потоки, mutex, отладчик/JIT. Проверить Linux/Windows x64, Android ARM64, ARM/RISC-V, headless, SDL, Clutter3D, framebuffer/ввод с отдельной матрицей физических устройств (R47). |
| R49–R55 | [План AIR](AIR_COMPATIBILITY_ROADMAP.ru.md): подтверждённые SWF44–51/ABC, Float/Vector.float, сеть/файлы/сжатие/криптография, локальные и удалённые контексты, общий C ABI, опциональный ANE/FRE. Многореализационный сотовый формат ожидает описания автора, не заменять другим проектом. |

0.2918: [Просмотрщик отдельных OBJ/SMD и FK-скелет](../../ide/tutorials/viewer-3d.ru.md), [автовыбор EGL/GLES и смена живого Stage3D](STAGE3D_RUNTIME_RENDERERS.ru.md) реализованы. Остаются мост ModelIO → SWF/Stage3D, полный импорт с анимациями и анатомические ограничения IK, отдельные GPU-провайдеры и физическая приёмка.

0.2919: [Двухзвенная IK кистей и стоп](../../ide/tutorials/viewer-3d.ru.md) с сохранением длин костей, ограничением досягаемости и сбросом позы.

**0.2926 · ModelIO / SMD.** [Разреженные ключи](../../ide/tutorials/viewer-3d-time.ru.md) наследуют пропущенные локальные преобразования; строки костей могут идти в произвольном порядке без повторов, а time 0 обязан быть полным. Полные и сокращённые клипы совпадают на точных и дробных метках. В woman.smd теперь записаны только изменения после исходной позы.

**0.2922 · ModelIO / SMD.** [Дробное время позы](../../ide/tutorials/viewer-3d-time.ru.md) с вращением кватернионов по короткой дуге и линейным переносом. Проверены Ctrl+Shift+колесо, неравномерные интервалы, точные ключи и сохранение длины костей.

**0.2921 · R17 / ModelIO.** [Заливка в окне с D24 на CPU или GLES3](AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md). [Вогнутые грани OBJ и текстовый STL](../../ide/tutorials/viewer-3d.ru.md), [полные позы SMD и взвешенная привязка](../../ide/tutorials/viewer-3d-rig.ru.md). Проверены CPU и программная Mesa. Остаются физические адаптеры, связь с нативным ModelIO/GLB/STEP, произвольные материалы, автоматическое воспроизведение с интерполяцией.

**0.2925 · R55.** [Коллекции FRE](FRE_ADAPTER.ru.md#collections): Array/Vector, длина, индексное чтение и запись; отдельные корни для извлечённых объектов; проверка разреженных индексов, типов, фиксированной длины, GC и бюджета.

**0.2921 · R55.** [Правка ByteArray AVM2 в локальном обработчике FRE](FRE_ADAPTER.ru.md#byte-array). Копия фиксированной длины с явным освобождением. Общая память Worker, произвольные объекты и чужие бинарные модули SDK остаются за пределами адаптера.

## Продолжение AIR: R49–R55 (G8)

R48 остаётся самостоятельной финальной приёмкой международного Flash Player 32. Новые этапы — отдельное продолжение AIR, без изменения исторического охвата. SWF45–49 не приравниваются к выпускам основной AIR-ветки. Детали, источники и приёмка: [AIR и SWF 44–51](AIR_COMPATIBILITY_ROADMAP.ru.md).

| Этап | Работы и приёмка |
| --- | --- |
| R49 | База SWF44/AIR 33.1: версионные ограничения, каталог по сборкам SDK (например, разрешения, потоки, рабочая папка File, StageWebView), ограниченный разбор/распаковка, отдельный дескриптор, аудит 45–49. Проверить допуск SWF43/44 и неизвестных заголовков; не выдумывать теги/классы.  0.2854: [Явные корни AIR для SWF44, SWF50 и SWF51](AIR_RUNTIME.ru.md#roots). |
| R50 | SWF50/AIR 50.x: изменения дескриптора и API, инвентаризация nullish coalescing и optional chaining, TimeZone, Screen.safeArea, BitmapData.decode, загрузка расширений и шифрование по источникам. Отдельные gates, оригинальные положительные/отрицательные fixtures, отказ неподдерживаемой оболочки. Синтаксис — R52, службы — R53–R55.  [0.2854](AIR_RUNTIME.ru.md#roots). |
| R51 | SWF51/AIR 51.x: допуск версий ABC по fixtures, каталог пулов констант, verifier и traits; план float и `Vector.<float>`, кандидаты float API Stage3D. Раздельные gates заголовка/ABC/API; безопасный отказ на испорченных и неподдерживаемых инструкциях.  [0.2854](AIR_RUNTIME.ru.md#roots). |
| R52 | AS3/Coco/R, FIR, линкер, AVM2-интерпретатор и машинный JIT: подтверждённые float-инструкции и преобразования, арифметика, хранение векторов, сокращённое вычисление nullish/optional chain, карты исходников. Одна семантическая служба на операцию, граничные случаи IEEE binary32, без неявного изменения Number; независимые SDK fixtures, сравнение трасс и реальные машинные входы. Не предполагать float4.  0.2859: [Подстановка и условное чтение членов AS3](AIR_RUNTIME.ru.md#nullish). |
| R53 | Каталог библиотек AIR и общие службы: ByteArray Base64/hex, ZipArchive/ZipEntry, WebSocket, шифрование/дайджест, флаги сокетов и прочие подтверждённые члены; точные имена, версии, значения по умолчанию, ошибки, события, лимиты и недоступные возможности. Использовать текущие буферы, кодеки и сеть.  0.2855: [Base64 и hex для ByteArray AIR 51](AIR_RUNTIME.ru.md#binary-text). |
| R54 | AIR-совместимые системные и мультимедийные адаптеры с доступностью по платформам и разрешениями пользователя/хоста; см. подробный план AIR. Оригинальные приложения и независимые тесты API/хоста, без дублирования ОС.  0.2857: [Разрешения захвата в AIR](AIR_RUNTIME.ru.md#capture-access).  0.2865: [Константы разрешений AIR и видимость свойств](AIR_RUNTIME.ru.md#permission-traits).  0.2868: [Событие AIR PermissionEvent](AIR_RUNTIME.ru.md#permission-event). |
| R55 | Развить имеющийся C ABI/контексты и вызовы Dis по выявленным пробелам; опциональный ANE/FRE-адаптер. Приёмка G8 локального, потокового, межпроцессного и удалённого сценариев, времени жизни/отказов и обоих режимов VM. Сотовый формат открыт до авторского описания.  0.2856: [Отзыв нативной функции](AIR_RUNTIME.ru.md#native-leases).  0.2858: [Групповой отзыв перед выгрузкой модуля](AIR_RUNTIME.ru.md#native-group).  0.2862: [Время жизни модуля в рабочих контекстах](AIR_RUNTIME.ru.md#native-workers).  [0.2866: Согласуемая локальная таблица v3](AIR_RUNTIME.ru.md#native-table-v3). 0.2872: [Локальный загрузчик нативных C-модулей](AIR_RUNTIME.ru.md#native-module-loader). 0.2874: [Уничтожение владельца нативного модуля](AIR_RUNTIME.ru.md#native-module-owner-teardown). 0.2877: [Вызов явно переданных нативных функций из AVM2](AIR_RUNTIME.ru.md#native-module-avm2). 0.2880: [Нативные lease-callbacks Array и Vector](AIR_RUNTIME.ru.md#native-module-collections).  0.2882: [Доставка событий AVM2 нативным lease-функциям](AIR_RUNTIME.ru.md#native-module-events).  0.2883: [Таймеры AS3 с нативными lease-функциями](AIR_RUNTIME.ru.md#native-module-timers).  0.2885: [Нативные lease-callbacks String.replace](AIR_RUNTIME.ru.md#native-module-replace).  0.2889 — [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private). |

G8 после R55 — накопительная приёмка отдельно заявленного AIR-профиля; открытые ограничения и авторский сотовый формат фиксируются явно.

## 11. References

Repository paths reviewed (master at time of planning):

- https://github.com/bhgv/flashVM/blob/master/flashVM/VERSION.txt
- https://github.com/bhgv/flashVM/blob/master/flashVM/doc/SWF9_COMPLETION.md
- https://github.com/bhgv/flashVM/blob/master/flashVM/doc/AVM2_ROADMAP.md
- https://github.com/bhgv/flashVM/blob/master/flashVM/doc/SWF8_ROADMAP.md
- https://github.com/bhgv/flashVM/blob/master/docs/VM-FRONTENDS.md
- https://github.com/bhgv/flashVM/blob/master/flashVM/examples/frontends/clutter3d/LAYERS.md
- https://github.com/bhgv/flashVM/blob/master/flashVM/src/avm2/native_library_table.inc
- https://github.com/bhgv/flashVM/blob/master/flashVM/src/avm2/library_dictionary.cpp
- https://github.com/bhgv/flashVM/blob/master/flashVM/CMakeLists.txt
- https://github.com/bhgv/flashVM/blob/master/compiler/as3/README.md

Historical and technical references:

- SWF version mapping: https://en.wikipedia.org/wiki/SWF#SWF_versions
- SWF specification v19 mirror referenced by the project: https://open-flash.github.io/mirrors/swf-spec-19.pdf
- SWF 10 specification: https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf
- Adobe AVM2 overview: https://burgerlib.readthedocs.io/en/latest/avm2overview.pdf
- Adobe AS3 guide, 3D and StageVideo: https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf
- AIR SDK, distinct display list and Stage3D APIs: https://airsdk.dev/docs/development/display/working-in-three-dimensions
- AIR SDK, drawTriangles: https://airsdk.dev/docs/development/display/using-the-drawing-api/about-using-drawtriangles
- Stage3D/Context3D/Program3D API: https://airsdk.dev/reference/actionscript/3.0/flash/display/Stage3D.html ; https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html ; https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Program3D.html
- Stage3D profile evolution: https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DProfile.html
- Flash Player 11.8 release: https://community.adobe.com/questions-638/7-9-2013-flash-player-11-8-release-announcement-691793
- Flash Player 12 release: https://community.adobe.com/questions-638/1-14-2014-release-flash-player-12-698160
- Flash Player 13 release: https://community.adobe.com/questions-638/4-8-2014-release-flash-player-13-700183
- LZMA version 13: https://pronom.nationalarchives.gov.uk/fmt/757

Modern AIR docs provide useful API descriptions, but exact Player 9–32 signatures and introduction versions must be verified against historical playerglobal catalogs and release notes; later AIR-only capabilities must not be added to the historical profile automatically.

## Late Player sources / Источники поздних версий

Подробные источники по каждой версии и ограничения доказательств: [история SWF и Flash Player](SWF_HISTORY.ru.md#10-источники).

- [Adobe Flash Player EOL](https://www.adobe.com/products/flashplayer/end-of-life.html)
- [FP15 release](https://community.adobe.com/questions-638/9-9-2014-release-flash-player-15-701922)
- [FP19 release](https://community.adobe.com/questions-638/9-21-2015-release-flash-player-19-708651)
- [FP21 release](https://community.adobe.com/questions-638/5-12-2016-release-flash-player-21-711211)
