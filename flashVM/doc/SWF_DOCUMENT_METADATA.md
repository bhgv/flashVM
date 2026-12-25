# Служебные теги SWF / SWF document tags — v0.2067

FileAttributes (69) принимается первым тегом с ровно четырьмя байтами:
поддержаны HasMetadata (0x10) и UseNetwork (0x01). Metadata (77) принимается один раз
при установленном HasMetadata; это ровно одна завершённая NUL строка корректного
скалярного UTF-8. Объявленные метаданные должны присутствовать. XML не разбирается
и не выполняется. Эти нейтральные контейнерные теги принимаются и у старых
заголовков SWF, включая исходные SWF 6, произведённые тестовым компилятором;
заголовки не меняются и теги не удаляются для сравнения.

UseNetwork сохраняется в атрибутах фильма. Сетевые и файловые операции
по-прежнему идут через заданную хостом политику. Protect разрешает воспроизведение
защищённого фильма. ScriptLimits сохраняет значения рекурсии и тайм-аута как
метаданные. Время выполнения и вложенность контролируют текущие лимиты VM.
С v0.2497 в профиле контейнера SWF 10 сохраняются также подсказки
UseDirectBlit (0x40) и UseGPU (0x20). Они не включают аппаратный backend
и не обещают ускорения: доступный программный рендерер работает как раньше.
В SWF 9 и ниже эти флаги отклоняются с UNSUPPORTED. Зарезервированные
биты, дубли, неверные размеры/порядок и повреждённый UTF-8 — INVALID_ARGUMENT.
Это ограниченная реализация, а не завершённая поддержка всех FileAttributes
или sandbox. Правила битов сопоставлены с
[pinned primary types](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/swf/src/types.rs).
Определения подсказок сверены также с [SWF specification v10, p. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).

Атрибуты и строка сохраняются в приватном графе кадров MovieClip и передаются
в другие контексты. C89 API [`fvm_movieclip_swf_document_info`](../include/flashvm/movieclip.h#L42) читает данные без
пользовательских getter и сохраняет выход при ошибке. `struct_size` обязателен;
metadata — undefined при отсутствии, counted string при наличии. Для чтения
после GC нужен корень клипа или удержанное значение. Замена загруженных байтов
контекста не инвалидирует строку, принадлежащую графу клипа.

Тесты: swf_document, swf_document_allocation, swf_document_api и swf_background.
Проверяются перенос/GC, пустая строка, C89 интерфейс, отрицательные случаи и
каждый отказ выделения памяти до первого успешного выполнения. Новые внешние
пробы ещё не считаются прошедшими: они также выявляют ошибки Array, InitArray,
Object и отсутствие подтверждения host FSCommand. Ход работ см. в [роадмапе FlashVM](ROADMAP.md).

## Контейнер ABC

При проверке SWF 9 и выше флаг ActionScript3 открывает чтение таблиц ABC
46.16 из DoABC (82) и DoABCDefine (72). Читаются границы пулов констант,
сигнатур, классов, скриптов и тел методов. Усечённый блок, некорректная
длина или выход за границы возвращают INVALID_ARGUMENT. Для структурно
читаемого фильма за пределами описанного ниже профиля возвращается UNSUPPORTED.
Курсоры скриптов и тел методов дают инициализаторы, диапазоны кода и объявленные
пределы стека, локальных ячеек и области видимости. SymbolClass (76) проверяет
пары «идентификатор символа — имя класса» и извлекает имя класса главной шкалы.
SWF 9 с выключенным ActionScript3 загружается на AVM1 в форматах FWS и CWS.
Каждый SWF 9 с AVM2 хранит собственный домен. На первом входе на кадр блоки
ABC регистрируются в порядке тегов. Последний скрипт немедленного блока
исполняется при регистрации. Остальные скрипты, включая скрипты ленивых
блоков, запускаются при первом обращении к их объявлениям. Взаимная ссылка
во время инициализации видит уже выделенные слоты с текущими значениями.
Публичные и внутренние имена пакетов разрешаются по QName и статическим
Multiname между блоками одного фильма. Закрытые пространства сохраняют
идентичность внутри пула ABC, даже когда URI совпадают. Дублирующиеся
объявления и неоднозначные имена отклоняются. Строгое обращение к объявлению
ещё не зарегистрированного блока возвращает [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Слоты скрипта
доступны по имени и индексу. Константу можно инициализировать один раз.

AVM2-контент запускается на таймлайне корня либо вложенного клипа. Через
существующий VFS-загрузчик `loadMovie` кадры AVM1 могут загрузить и заменить
SWF с AVM2. Ошибка валидации сохраняет старый фильм. Замена и выгрузка
освобождают старый домен после потери достижимости. [Проверка VFS](../tests/styxrpc/avm2-movies.c)

Методы вызываются по индексу через `callstatic` и по имени через
`callproperty`, `callproplex` или `callpropvoid`. Поддержаны типы
`*`, `Object`, `Array`, `Boolean`, `Number`, `int`, `uint`, `String` и авторские
ссылочные типы, а также `void` для возвращаемого значения. Необязательные аргументы в конце списка
заполняются скалярными константами ABC. Приведение типов применяется к
аргументам, результатам и записям в слоты. Верификатор проверяет границы
инструкций, переходы, индексы и глубины стеков. У каждого вызова свой кадр
с корнями GC. Бюджет исполнения общий для кадров вызова и шкалы.

Арифметика преобразует скалярные операнды в `Number`. Если один из двух
скаляров строка, `add` соединяет их как строки. Целочисленные операции
заворачиваются по модулю 2³². Сдвиги используют младшие пять битов счётчика,
а `urshift` возвращает беззнаковый результат. Две строки сравниваются по
кодовым единицам UTF-16 с учётом встроенных нулей. При NaN обычные
сравнения порядка дают false, а отрицательные переходы `ifnlt`, `ifnle`,
`ifngt` и `ifnge` срабатывают. Равенство двух объектов проверяет их
идентичность. Преобразования авторских и обычных объектов вызывают их
публичные `valueOf` и `toString` в порядке, заданном операцией.
[Обработчики операций](../src/avm2/scalar.cpp) · [Тест SWF 9](../tests/avm2_scalar.cpp)

Строковый профиль включает `length`, `charAt`, `charCodeAt`, `slice`,
`substring`, `substr`, `indexOf`, `lastIndexOf`, `concat`, `split` со
строковым разделителем, смену регистра, `String.fromCharCode` и расширения
`scalarCount` и `scalarOffset`. Извлечённые методы сохраняют получателя для
`Function.call` и `Function.apply`. Доступны числовые константы и функции Math,
включая минимум и максимум с переменным числом аргументов.
[Строки](../src/avm2/string_members.cpp) · [Math](../src/avm2/math_members.cpp) ·
[Проверка](../tests/avm2_text_numeric.cpp)

Методы Array `indexOf` и `lastIndexOf` сравнивают значения строго.
`forEach`, `map`, `filter`, `every` и `some` передают обработчику
текущее значение, индекс и получателя. Обход учитывает исходную длину и
передаёт `undefined` для пропусков. `filter` и `some` выбирают
результат Boolean true, а `every` требует его на каждом вызове.
[Реализация Array](../src/avm2/array_members.cpp) · [Проверка](../tests/avm2_array_members.cpp)

`sort` сравнивает значения, а `sortOn` читает публичные поля и геттеры.
Поддерживаются `CASEINSENSITIVE`, `DESCENDING`, `UNIQUESORT`,
`RETURNINDEXEDARRAY` и `NUMERIC`. Для `sortOn` можно задать флаги по полям.
Компаратор получает два значения. Для SWF 9 знак результата определяется после
усечения к нулю. При сравнении снимок удерживает объекты и живые `Ref`.
[Флаги](../src/avm2/array_sort_flags.h) · [Сортировка](../src/avm2/array_sort.cpp)

`newarray` создаёт плотный `Array`, а `newobject` записывает собственные
публичные свойства из пар «имя, значение». `getproperty`, `setproperty` и
`initproperty` с публичным `MultinameL` берут ключ со стека для нативных
контейнеров. Литералы и доступ по ключу используют общие обработчики
интерпретатора и JIT. [Тест байткода](../tests/avm2_abc.cpp) ·
[Литералы в рабочем потоке](../tests/avm2_worker_values.cpp)

Вычисляемое имя с `MultinameL` сохраняет набор открытых ABC-пространств.
Поиск члена экземпляра начинается с его класса, а через `super` с
лексической базы. Ближайшее объявление выигрывает, а два совпадения на
одном уровне вызывают TypeError 1008. Для записи и чтения проверяется
соответствующая сторона уже выбранного свойства. Открытое динамическое
свойство используется при отсутствии объявленного члена.
[Поиск трейтов](../src/avm2/runtime_traits.cpp) ·
[Тест набора пространств](../tests/fixtures/avm2/demo/ComputedNamespaceMovie.as)

Вычисляемые квалифицированные имена ищут экспортированные объявления ABC
в видимых скриптах. Чтение и запись учитывают объявленный тип и константы.
Верификатор объединяет возможные типы на стыках ветвей и в обработчиках.
Для `getslot` и `setslot` получатель без возможных объектных типов даёт
ошибку загрузки. [Поиск глобалов](../src/avm2/runtime_globals.cpp) ·
[Проверка типов](../src/avm2/verify_types.cpp)

У авторских динамических экземпляров фиксированные слоты отделены от
собственных публичных свойств. Вычисляемые имена подходят для чтения,
записи, удаления и вызова сохранённой функции. `in` проверяет наличие без
доступа к значению. Удаление фиксированного члена возвращает false.
[Обработка ключей](../src/avm2/dynamic.cpp) · [Тест](../tests/avm2_dynamic.cpp)

### Классы документа и символов

Символ 0 в `SymbolClass` привязывает класс документа первого кадра к корню.
Ненулевой ID связывает `DefineSprite` с классом из ранее объявленного ABC
этого фильма. Связывание использует точные имена пакета и класса.
Класс сцены может наследоваться через авторские классы от `Sprite` или
`MovieClip`. Обычные авторские классы наследуются от `Object`. ABC может
быть ленивым. `newclass` вызывает статический инициализатор с захваченной
областью видимости.

Размещение и `new` берут кадры из общего словаря. Каждый экземпляр получает
собственную шкалу и собственные поля с типами и значениями по умолчанию из
ABC. Методы работают с полями получателя, включая закрытые члены объявившего
их класса. Обычный вызов выбирает реализацию по фактическому классу. Вызов,
чтение и запись через `super` начинают поиск с лексической базы.
У нативного клипа доступны `x`, `y`, `rotation` и `getChildByName`.
`MovieClip` даёт читать `currentFrame` внутри сцены и общий `totalFrames`.
Тег 86 добавляет сцены и метки, а существующие теги 43 продолжают задавать
метки кадров. [Справка по сценам, Stage и событиям](AVM2_SCENES_EVENTS.ru.md)

На первом кадре сначала подготавливаются вложенные клипы. Конструктор
получает уже размещённый объект с его координатами. `super()` ведёт по
цепочке конструкторов до нативной базы. Таймлайн вызывает конструктор без аргументов
один раз для каждого экземпляра. Перемещение сохраняет экземпляр и его поля.
Замена символа создаёт новый. Для `DefineSprite`, состоящего из End, при
размещении используется один пустой кадр.

Неизвестный класс, ошибочное наследование, повторное связывание и
отсутствующий ID символа отклоняются до замены текущего фильма.
Значение необработанного `throw`
доступно через [`fvm_exception_get`](../include/flashvm/exception.h#L66). Следующие такты возвращают результат
ошибки до замены фильма, без повторного вызова конструктора.
Авторские интерфейсы поддерживают наследование, типизированные параметры,
`is`, `as` и вызовы методов и аксессоров через интерфейс. Линкер проверяет
сигнатуры реализации до смены фильма.
Статические поля, методы и аксессоры живут на объекте класса в домене SWF.
Лексический поиск внутри класса учитывает статические члены базы и права
доступа. Извлечённый статический метод сохраняет объект класса.
[Классы и интерфейсы](AVM2_INHERITANCE.ru.md#интерфейсы) ·
[Статические члены](AVM2_INHERITANCE.ru.md#статические-члены)

### Исключения и switch

Обработчик исключения выбирается по диапазону инструкции и типу значения
в порядке таблицы ABC. При входе локальные регистры сохраняются, стек
операндов получает одно значение, а код восстанавливает локальные области.
`newcatch` создаёт область для переменной перехвата. Её можно захватить
в замыкании, включая вызов `Async.run` с живой ссылкой `Ref`.
`lookupswitch` выбирает проверенную цель по целому селектору. Flex использует
его и для `switch`, и для продолжения после `finally`.

AS3 `Error` предоставляет `name`, `message`, `errorID` и `toString()`.
Доступны `ArgumentError`, `EvalError`, `RangeError`, `ReferenceError`,
`SecurityError`, `SyntaxError`, `TypeError`, `URIError`, `VerifyError` и
классы `flash.errors.IOError`, `EOFError`, `IllegalOperationError`.
Каждый сохраняет тип при изменении `name`. `EOFError` наследует `IOError`.
[Типы ошибок](../src/avm2/error.cpp).
В `catch (e:Error)` также приходят исключения ресурсов FlashVM. Их
`errorID` совпадает с `code`, а `context` содержит сведения об операции.
Верификатор проверяет границы диапазонов и переходов и глубины стеков.
[Тест исключений](../tests/avm2_exceptions.cpp)

### Исполнение и фоновый GC

По [`fvm_execution_set_mode`](../include/flashvm/execution_mode.h#L79) методы AVM2 исполняются интерпретатором либо
компилируются при первом вызове. Проверенные переходы и возвраты переносятся
в общий JIT-генератор FlashVM. Оба режима используют одни C-обработчики для
операций над значениями, классами и нативными объектами. Код принадлежит
домену фильма и освобождается вместе с ним. При недоступном JIT
автоматический режим выбирает интерпретатор до начала исполнения.
[`fvm_execution_get_stats`](../include/flashvm/execution_mode.h#L92) показывает фактические входы в машинный код.

Функции, созданные через `newfunction`, удерживают внешние области. Два
замыкания из разных вызовов фабрики получают отдельные слоты `newactivation`.
Сохранённые функции можно вызывать через `call` или через фиксированные поля,
а методы, извлечённые из объекта, удерживают свой `this`.
[Тест замыканий](../tests/avm2_closures.cpp)

AVM2 использует тот же фоновый GC, что AVM1. В безопасных точках владелец
снимает порции графа, включая регистры, операнды, захваченные области и
постоянные слоты домена и поля живых экземпляров AVM2.
Потоки GC обходят снимок и освобождают отсоединённую память параллельно с
исполнением. Владелец проверяет и принимает готовый результат и вызывает
финализаторы в штатных точках. [Фоновый сборщик](../src/gc/background/background.cpp) ·
[Тест корней AVM2](../tests/avm2_background_gc.cpp)

### Нативные привязки

В пакете `flashvm` доступны `Channel`, `Mutex` и `Table` как типы и
конструкторы. Они используют существующие управляемые объекты FlashVM.
Для `Table` доступны именованные свойства, `isKey`, `keys` и `slice`.
`Mutex` использует общие `set`, `reset`, `touch`, `close`, `state` и
`origin`. `Channel` использует существующие режимы конструктора и методы
очередей. При наличии локального или подключённого сервиса StyxRPC частный
канал можно создать, передать его `token` другому дескриптору и обменяться
сообщениями через `send` и `recv`. Флаг `Channel.NOWAIT` сохраняет поведение
без ожидания. Доступность транспорта определяется сборкой и настройками хоста.
Публичный `trace` использует существующий обработчик FlashVM.

AS3 `Loader` через `URLRequest` загружает отдельный фильм из VFS. События
`LoaderInfo` доставляются связанным методам по общему пути исполнения ABC.
Выгрузка отменяет отложенные запросы из фильма и убирает его с таймлайна.
[Профиль Loader](AVM2_SWF_LOADER.ru.md)

Следующие этапы охватывают другие типы ресурсов, динамические свойства экземпляров
и дополнительные стандартные классы исключений.
[Роадмап](AVM2_ROADMAP.ru.md#2-загрузка-abc-и-swf-в-одной-сессии)

Проверки [базовый ABC](../tests/avm2_abc.cpp), [домены фильмов](../tests/avm2_movie_domains.cpp), [связанные клипы](../tests/avm2_linked_symbols.cpp), [типы и члены скрипта](../tests/avm2_script_traits.cpp)
и [обмен через частный StyxRPC-канал](../tests/avm2_styx_channels.cpp).
У [фильмов Flex](../tests/fixtures/avm2/README.ru.md) есть исходники и команды сборки.

## English

Root FileAttributes must be first and exactly four bytes. HasMetadata and
UseNetwork are supported; one declared Metadata tag must contain exactly one
terminated scalar UTF-8 string. XML is neither parsed nor executed. Neutral
container tags are accepted in original older-header fixtures too, without
rewriting headers or removing tags.

UseNetwork is retained as a document preference. File and network access uses
the configured host policy. Protect allows playback of the protected movie.
ScriptLimits preserves authored recursion and timeout values as metadata.
Execution uses the VM's current limits. Since v0.2497, the SWF 10 profile
retains UseDirectBlit (0x40) and UseGPU (0x20) as rendering hints, without
enabling or promising hardware acceleration. Software rendering remains
available. These flags are unsupported in SWF 9 and earlier. Reserved
bits and malformed/duplicate/misordered data are invalid. This is a limited
subset, with bit definitions checked against the pinned primary source above.

Document flags and owned metadata travel in the private MovieClip frame graph.
The new C89 query reads without script getters and leaves output unchanged on
errors. A clip root or retained value is needed across GC; replacing the context's
loaded SWF bytes does not replace graph-owned metadata. Tests above cover graph
transport, real collection, empty payloads, C89, malformed inputs and exhaustive
allocation-failure retries. Newly retrieved oracle probes still expose other
Array/Object/InitArray and host-command gaps. See the [FlashVM roadmap](ROADMAP.md) for status.

### ABC container

For SWF 9 and later, inspection uses the ActionScript3 flag to read version
46.16 ABC tables from DoABC (82) and DoABCDefine (72). It reads the extents of
the constant pools, signatures, classes, scripts and method bodies. Invalid
lengths, truncated data and out-of-bounds spans return INVALID_ARGUMENT.
Structurally readable AVM2 movies outside the profile below return UNSUPPORTED.
Script and method body cursors expose initializer indices, code spans and the
declared operand stack, local register and scope limits. SymbolClass (76) checks
character ID and class name pairs and reads the main timeline's class name.
SWF 9 with ActionScript3 clear uses AVM1 in both FWS and CWS files.
Each SWF 9 AVM2 movie owns a domain. On first entry to a frame, ABC blocks
register in tag order. The last script in an eager block executes at registration.
Other scripts, including scripts in lazy blocks, execute on the first reference
to a declaration. A recursive lookup during initialization sees the allocated
slots with their current values. QName and static Multiname resolve public and
package-internal names across blocks in one movie. Private namespaces keep
their identity within the ABC pool even when URIs match. Duplicate declarations
and ambiguous names fail validation. Strict lookup of an unregistered block's
declaration returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Script slots can be addressed by name or
number. A constant can be initialized once.

AVM2 content runs on the canonical root or a nested clip timeline. AVM1 frames
can load and replace an AVM2 SWF through the existing VFS `loadMovie` path.
Validation failure preserves the active movie. Replacement and unload
release the old domain when it becomes unreachable. [VFS test](../tests/styxrpc/avm2-movies.c)

Methods can be called by index with `callstatic` or by name with
`callproperty`, `callproplex` and `callpropvoid`. Supported signature types
include `*`, `Object`, `Array`, `Boolean`, `Number`, `int`, `uint`, `String` and authored
references, with `void` for a return type. Trailing optional parameters use scalar ABC
defaults. Arguments, return values and writes to fixed slots are coerced to
their declared types. The verifier checks instruction boundaries, targets,
indices and stack depths. Each activation roots its values. Calls and
timeline work share the execution budget.

Arithmetic converts scalar operands to `Number`. If either scalar argument is
a string, `add` concatenates them as strings. Integer arithmetic wraps modulo
2³². Shifts use the low five bits of the count, and `urshift` returns an
unsigned result. String pairs compare by UTF-16 code units, including embedded
zeroes. With NaN, ordered comparisons are false and the negated branches
`ifnlt`, `ifnle`, `ifngt` and `ifnge` are taken. Equality between two objects
uses identity. Authored and ordinary data objects can supply public
`valueOf` and `toString` in the order selected by the operation.
[Operator handlers](../src/avm2/scalar.cpp) · [SWF 9 test](../tests/avm2_scalar.cpp)

The String profile includes `length`, `charAt`, `charCodeAt`, `slice`,
`substring`, `substr`, `indexOf`, `lastIndexOf`, `concat`, `split` with a
string separator, case conversion, `String.fromCharCode` and the extensions
`scalarCount` and `scalarOffset`. Extracted methods keep their receiver for
`Function.call` and `Function.apply`. Math supplies numeric constants and
functions, including variadic minima and maxima.
[String implementation](../src/avm2/string_members.cpp) · [Math](../src/avm2/math_members.cpp) ·
[Playback test](../tests/avm2_text_numeric.cpp)

Array `indexOf` and `lastIndexOf` compare values strictly. `forEach`,
`map`, `filter`, `every` and `some` supply the current item, index and
receiver to a callback. Traversal uses the initial length and supplies
`undefined` for holes. `filter` and `some` select the Boolean result
true, and `every` requires it from every call.
[Array implementation](../src/avm2/array_members.cpp) · [Playback test](../tests/avm2_array_members.cpp)

`sort` compares values, and `sortOn` reads public fields and getters.
Both support `CASEINSENSITIVE`, `DESCENDING`, `UNIQUESORT`,
`RETURNINDEXEDARRAY` and `NUMERIC`. Field sorts accept separate flags for each key.
The comparator receives two values. In SWF 9 its numeric result is truncated
toward zero before taking the sign. The comparison snapshot roots objects
and live `Ref` values during callbacks.
[Flags](../src/avm2/array_sort_flags.h) · [Sort implementation](../src/avm2/array_sort.cpp)

`newarray` creates a dense `Array` and `newobject` stores own public
properties from name and value pairs. `getproperty`, `setproperty` and
`initproperty` with public `MultinameL` take a key from the stack for
native data containers. Both interpreter and JIT use the same handlers.
[ABC regression](../tests/avm2_abc.cpp) · [Literals in a worker](../tests/avm2_worker_values.cpp)

Computed `MultinameL` operands retain the open ABC namespaces. Member
lookup starts at the instance class, or at the lexical base for `super`.
A closer trait wins and distinct matches at the same level raise TypeError
1008. The engine chooses the trait before checking its readable or writable
side. Public dynamic properties are available when the set admits public
lookup and no declared trait matches.
[Trait lookup](../src/avm2/runtime_traits.cpp) ·
[Namespace-set test](../tests/fixtures/avm2/demo/ComputedNamespaceMovie.as)

Computed qualified names resolve exported ABC traits in visible scripts.
Reads and writes observe declared types and constants. The verifier merges
possible types at branch joins and handler entries. For `getslot` and
`setslot`, a receiver without any possible object kind fails at load.
[Global lookup](../src/avm2/runtime_globals.cpp) ·
[Type flow](../src/avm2/verify_types.cpp)

Authored dynamic instances store own public names separately from fixed
slots. Computed names can address reads, writes, deletion and calls of
stored functions. `in` checks membership without fetching the value.
Deleting a fixed member returns false.
[Key dispatch](../src/avm2/dynamic.cpp) · [Regression](../tests/avm2_dynamic.cpp)

#### Document and symbol classes

Symbol 0 in `SymbolClass` binds the first frame's document class to the root.
A nonzero ID binds a `DefineSprite` to an earlier ABC class in the same movie.
Linking uses the exact package and class names. Display classes can derive
from an authored subclass of `Sprite` or `MovieClip`. Ordinary authored
classes can descend from `Object`. The ABC may be lazy. `newclass` calls the
static initializer with its captured scope.

Timeline placement and `new` take their frames from the same dictionary.
Each instance has its own timeline and fields with ABC types and defaults.
Methods access their receiver's fields, including private members of their
declaring class. Normal calls dispatch by runtime class. `super` calls,
reads and writes start lookup at the lexical base.
Native clips expose `x`, `y`, `rotation` and `getChildByName`. A `MovieClip` also
exposes the scene-relative `currentFrame` and the complete `totalFrames`.
Tag 86 supplies scenes and labels alongside FrameLabel tags.
[Scenes, Stage and events](AVM2_SCENES_EVENTS.md)

First-frame construction prepares nested clips before calling their parent's
constructor. The constructor receives the native instance with its authored
position. `super()` calls the constructor chain up to the native base. The timeline
invokes it once per instance without arguments. Moving a clip preserves its
fields. Replacement creates a new instance. Placing an End-only `DefineSprite`
uses one blank frame.

An unknown class, invalid inheritance chain, duplicate linkage or missing
character fails before replacing the active movie. An uncaught `throw` exposes its value through
[`fvm_exception_get`](../include/flashvm/exception.h#L66). Later ticks return the failure until movie replacement
and do not reinvoke the constructor.
Authored interfaces support inheritance, typed parameters, `is`, `as`,
and dispatch to methods and accessors. The linker checks implementation
signatures before replacing the movie.
Static fields, methods and accessors live on an exact class object in the
SWF domain. Lexical lookup sees accessible base statics. Extracted static
methods retain the original class receiver.
[Classes and interfaces](AVM2_INHERITANCE.md#interfaces) ·
[Static members](AVM2_INHERITANCE.md#static-members)

#### Exceptions and switch

AVM2 selects the first handler whose protected range covers the failing
instruction and whose type matches the thrown value. Handler entry preserves
locals, places the value alone on the operand stack and starts with the
original outer scope chain. `newcatch` creates the catch variable's scope.
A closure can capture it, including a live `Ref` passed to `Async.run`.
`lookupswitch` selects a checked target using an integer selector. Flex uses
it for `switch` and for continuation after `finally`.

AS3 `Error` provides `name`, `message`, `errorID` and `toString()`.
This profile includes `ArgumentError`, `EvalError`, `RangeError`,
`ReferenceError`, `SecurityError`, `SyntaxError`, `TypeError`, `URIError`,
`VerifyError` and the `flash.errors` classes `IOError`, `EOFError` and
`IllegalOperationError`. Assigning `name` preserves the error's type.
`EOFError` extends `IOError`. [Error types](../src/avm2/error.cpp).
`catch (e:Error)` also receives FlashVM resource exceptions. Their
`errorID` mirrors `code` and `context` describes the failed operation.
The verifier checks protected ranges, branch targets and stack depths.
[Exception test](../tests/avm2_exceptions.cpp)

#### Execution and background GC

Use [`fvm_execution_set_mode`](../include/flashvm/execution_mode.h#L79) to select interpretation or compile AVM2 methods
on first invocation. Verified branches and returns use the common native
emitter. Both modes use the same C handlers for values, classes and native
objects. Generated code lives with its movie domain and is released with it.
When native code is unavailable, automatic mode selects the interpreter
before execution. [`fvm_execution_get_stats`](../include/flashvm/execution_mode.h#L92) counts actual machine-code entries.

Functions created by `newfunction` retain their outer scopes. Closures from
separate factory calls keep separate `newactivation` slots. A saved function
can be invoked by `call` or through a fixed field, and a method extracted from
an object retains its `this`. [Closure test](../tests/avm2_closures.cpp)

AVM2 uses the same background collector as AVM1. At safe points the owner
captures graph slices including AVM2 registers, operands, captured scopes and
persistent movie domain slots and live instance fields.
Collector threads trace the snapshot and release detached storage while the
VM runs. The owner validates and commits completed work and calls finalizers
at safe points. [Background collector](../src/gc/background/background.cpp) ·
[AVM2 root test](../tests/avm2_background_gc.cpp)

#### Native bindings

The `flashvm` package makes `Channel`, `Mutex` and `Table` available as
types and constructors over the existing FlashVM objects. Table exposes named
entries and its `isKey`, `keys` and `slice` methods. Mutex provides its
existing `set`, `reset`, `touch`, `close`, `state` and `origin` members.
Channel uses the existing constructor modes and queue methods. When a local or
hosted StyxRPC service is configured, a private Channel's `token` can enroll a
second handle on the same queue. `send` and `recv` preserve the existing
`Channel.NOWAIT` behavior. The build and host configuration determine which
transports are available. Public `trace` uses the existing FlashVM host sink.

AS3 `Loader` imports a separate movie from VFS with a `URLRequest`.
`LoaderInfo` events use the same ABC execution path for bound listeners.
Unloading cancels deferred work from the movie and takes it off the display list.
[Loader profile](AVM2_SWF_LOADER.md)

The remaining stages cover other resource types, enumeration and additional exception classes.
[Roadmap](AVM2_ROADMAP.md#2-abc-and-swf-loading-within-a-session)

Tests cover [basic ABC](../tests/avm2_abc.cpp), [movie domains](../tests/avm2_movie_domains.cpp), [linked clips](../tests/avm2_linked_symbols.cpp), [types and script members](../tests/avm2_script_traits.cpp)
and [private StyxRPC channel exchange](../tests/avm2_styx_channels.cpp).
The [Flex document fixtures](../tests/fixtures/avm2/README.md) include source and regeneration commands.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_exception_get` | function | [include/flashvm/exception.h:66](../include/flashvm/exception.h#L66) |
| `fvm_execution_get_stats` | function | [include/flashvm/execution_mode.h:92](../include/flashvm/execution_mode.h#L92) |
| `fvm_execution_set_mode` | function | [include/flashvm/execution_mode.h:79](../include/flashvm/execution_mode.h#L79) |
| `fvm_movieclip_swf_document_info` | function | [include/flashvm/movieclip.h:42](../include/flashvm/movieclip.h#L42) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
<!-- source-links:end -->
