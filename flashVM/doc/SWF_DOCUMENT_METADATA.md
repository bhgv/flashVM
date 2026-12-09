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
SWF 9 с AVM2 поддержан для корня контекста и немедленного ABC без классов и
экспортируемых членов. При первом входе на кадр исполняется последний скрипт
каждого ABC этого кадра. Поддержаны скалярные константы, локальные регистры,
операндный стек, базовые области видимости, числовые операции, условные
переходы и публичный trace. Методы в пределах одного ABC вызываются по индексу
через callstatic. Поддержаны позиционные параметры типа * и результаты * или void.
Каждый вызов получает собственные локальные переменные и стек, рекурсия
ограничена общим лимитом глубины и бюджетом исполнения. Границы инструкций, цели переходов, индексы и
глубины стеков проверяются при загрузке. Числовые операции этого профиля
принимают два числа. Вывод идёт в существующий хостовый обработчик trace.
Последующие циклы шкалы пропускают уже исполненные инициализаторы. Ошибка
исполнения сохраняется до замены фильма. Ленивое ABC, классы, обработчики
исключений, встроенный AVM1 и отдельная загрузка AVM2 как MovieClip пока
возвращают UNSUPPORTED. Проверка [avm2_abc](../tests/avm2_abc.cpp).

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
The context root plays SWF 9 AVM2 movies with eager ABC and without classes or
exported traits. The last script in each ABC is executed at first entry to the
tag's frame. This profile covers scalar constants, locals, operand and scope
stacks, numeric operations, branches and public trace. The callstatic instruction
invokes methods by index within their own ABC block. Positional wildcard
parameters and wildcard or void results are supported. Each activation has its
own locals and stacks, with shared execution and call-depth limits. Loading checks instruction
boundaries, branch targets, indices and stack depths. Numeric operations in
this profile accept two numbers. Trace uses the existing host sink. Timeline
loops skip already executed initializers. An execution error persists until the
movie is replaced. Lazy ABC, classes, exception handlers, embedded AVM1 and
detached AVM2 MovieClip loads return UNSUPPORTED. See [avm2_abc](../tests/avm2_abc.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movieclip_swf_document_info` | function | [include/flashvm/movieclip.h:42](../include/flashvm/movieclip.h#L42) |
<!-- source-links:end -->
