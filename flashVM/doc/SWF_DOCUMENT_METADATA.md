# Служебные теги SWF / SWF document tags — v0.1910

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
Аппаратные флаги возвращают UNSUPPORTED. Зарезервированные
биты, дубли, неверные размеры/порядок и повреждённый UTF-8 — INVALID_ARGUMENT.
Это ограниченная реализация, а не завершённая поддержка всех FileAttributes
или sandbox. Правила битов сопоставлены с
[pinned primary types](https://github.com/ruffle-rs/ruffle/blob/2372a4e148a67d68efd796f4477b3cddd4f880cd/swf/src/types.rs).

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
Object и отсутствие подтверждения host FSCommand. Все стадии роудмапа открыты.

## Контейнер ABC

При проверке SWF 9 и выше флаг ActionScript3 открывает чтение таблиц ABC
46.16 из DoABC (82) и DoABCDefine (72). Читаются границы пулов констант,
сигнатур, классов, скриптов и тел методов. Усечённый блок, некорректная
длина или выход за границы возвращают INVALID_ARGUMENT. Для структурно
читаемого фильма за пределами описанного ниже профиля возвращается UNSUPPORTED.
Курсоры скриптов и тел методов дают инициализаторы, диапазоны кода и объявленные
пределы стека, локальных ячеек и области видимости. SymbolClass (76) проверяет
пары «идентификатор символа — имя класса» и извлекает имя класса главной шкалы.
Разрешение имени класса документа ещё не реализовано.
SWF 9 с выключенным ActionScript3 загружается на AVM1 в форматах FWS и CWS.
SWF 9 с AVM2 поддержан для корня контекста и немедленного ABC. При первом входе
на кадр исполняется последний скрипт каждого ABC этого кадра. В блоке с одним
скриптом доступны именованные методы, переменные и константы уровня скрипта.
Имена разрешаются через QName и статические Multiname. Закрытые пространства
имён различаются по идентичности, даже если у них совпадают URI.
Неоднозначное имя отклоняется. Слоты доступны по имени и индексу. Константу
можно инициализировать один раз.

Методы вызываются по индексу через `callstatic` и по имени через
`callproperty`, `callproplex` или `callpropvoid`. Поддержаны скалярные типы
`*`, `Object`, `Boolean`, `Number`, `int`, `uint` и `String`, а также
`void` для возвращаемого значения. Необязательные аргументы в конце списка
заполняются скалярными константами ABC. Приведение типов применяется к
аргументам, результатам и записям в слоты. Обычная арифметика этого профиля
принимает числа. Целочисленные `add_i`, `subtract_i` и `multiply_i`
заворачиваются по модулю 2³². Верификатор проверяет границы инструкций,
переходы, индексы и глубины стеков. У каждого вызова свой кадр с корнями GC.
Бюджет исполнения общий для кадров вызова и шкалы.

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

Ошибка исполнения сохраняется до замены фильма. Последующие циклы шкалы
пропускают уже исполненные инициализаторы. Пока вне профиля классы, в том числе
класс документа, ленивое связывание, замыкания, обработчики исключений,
встроенный AVM1 и отдельная загрузка AVM2 как MovieClip. Привязки запуска задач
и живых переменных из AS3 ещё не реализованы.

Проверки [базовый ABC](../tests/avm2_abc.cpp), [типы и члены скрипта](../tests/avm2_script_traits.cpp)
и [обмен через частный StyxRPC-канал](../tests/avm2_styx_channels.cpp).

## English

Root FileAttributes must be first and exactly four bytes. HasMetadata and
UseNetwork are supported; one declared Metadata tag must contain exactly one
terminated scalar UTF-8 string. XML is neither parsed nor executed. Neutral
container tags are accepted in original older-header fixtures too, without
rewriting headers or removing tags.

UseNetwork is retained as a document preference. File and network access uses
the configured host policy. Protect allows playback of the protected movie.
ScriptLimits preserves authored recursion and timeout values as metadata.
Execution uses the VM's current limits. Hardware flags return UNSUPPORTED. Reserved
bits and malformed/duplicate/misordered data are invalid. This is a limited
subset, with bit definitions checked against the pinned primary source above.

Document flags and owned metadata travel in the private MovieClip frame graph.
The new C89 query reads without script getters and leaves output unchanged on
errors. A clip root or retained value is needed across GC; replacing the context's
loaded SWF bytes does not replace graph-owned metadata. Tests above cover graph
transport, real collection, empty payloads, C89, malformed inputs and exhaustive
allocation-failure retries. Newly retrieved oracle probes still expose other
Array/Object/InitArray and host-command gaps. No roadmap stage is closed.

### ABC container

For SWF 9 and later, inspection uses the ActionScript3 flag to read version
46.16 ABC tables from DoABC (82) and DoABCDefine (72). It reads the extents of
the constant pools, signatures, classes, scripts and method bodies. Invalid
lengths, truncated data and out-of-bounds spans return INVALID_ARGUMENT.
Structurally readable AVM2 movies outside the profile below return UNSUPPORTED.
Script and method body cursors expose initializer indices, code spans and the
declared operand stack, local register and scope limits. SymbolClass (76) checks
character ID and class name pairs and reads the main timeline's class name.
Document class name resolution is still pending.
SWF 9 with ActionScript3 clear uses AVM1 in both FWS and CWS files.
The context root plays SWF 9 AVM2 movies with eager ABC. The final script in
each ABC is executed at first entry to the tag's frame. For a block with one
script, its named methods and fixed variable and constant slots can be linked
through QName and static Multiname. Private namespace identity survives equal
URI spellings. Ambiguous names are rejected. Fixed slots can be addressed by
name or number. A constant can be initialized once.

Methods can be called by index with `callstatic` or by name with
`callproperty`, `callproplex` and `callpropvoid`. Supported signature types
include `*`, `Object`, `Boolean`, `Number`, `int`, `uint` and `String`,
with `void` for a return type. Trailing optional parameters use scalar ABC
defaults. Arguments, return values and writes to fixed slots are coerced to
their declared types. Ordinary arithmetic in this profile uses numeric
operands. `add_i`, `subtract_i` and `multiply_i` wrap modulo 2³².
The verifier checks instruction boundaries, targets, indices and stack depths.
Each activation roots its values. Calls and timeline work share the execution budget.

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

Execution errors persist until movie replacement. Timeline loops skip
initializers already executed. Classes including the document class, lazy
linking, closures, exception handlers, embedded AVM1 and detached AVM2
MovieClip loads are outside this profile. AS3 task launch and live-variable
bindings are pending.

Tests cover [basic ABC](../tests/avm2_abc.cpp), [types and script members](../tests/avm2_script_traits.cpp)
and [private StyxRPC channel exchange](../tests/avm2_styx_channels.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_swf_document_info` | function | [include/flashvm/movieclip.h:42](../include/flashvm/movieclip.h#L42) |
<!-- source-links:end -->
