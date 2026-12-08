# SWF/SWD source debugging / отладка с исходниками

For the supported AVM1 generations, authoring source/line information can live
in a companion **SWD** file, associated with the SWF's 16-byte **DebugID**.
FlashVM already validated/preserved SWF DebugID/EnableDebugger tags; the new
`flashvm/source_debug.h` API imports the matching SWD source data explicitly.

The reader is an independent bounded implementation based on the record layout
in Apache Flex SDK's primary
[DebugDecoder](https://github.com/apache/flex-sdk/blob/master/modules/swfutils/src/java/flash/swf/DebugDecoder.java)
and [DebugEncoder](https://github.com/apache/flex-sdk/blob/master/modules/swfutils/src/java/flash/swf/DebugEncoder.java).
It does not incorporate their source code. Supported inputs are FWS/CWS paired
with FWD versions 6–8. Records: SCRIPT (0: module/bitmap/name/text), OFFSET
(1: module/line/absolute uncompressed SWF offset), BREAKPOINT (2), ID (3),
REGISTERS (5), explicit end (0xffffffff). Integers are little-endian; names and
source contents are terminated byte strings. Line records may precede modules.

[`fvm_debug_load_swd`](../include/flashvm/source_debug.h#L25) validates the matching root DebugID, complete framing,
unique module IDs, valid module/line references and conflicting line offsets
before atomically adding the bundle to the context catalog or replacing the
bundle for the same canonical SWF. It rejects unknown records and
unsupported versions. Breakpoint records are validated but not automatically
enabled. No password check is presented as a security boundary, and authoring
source paths never trigger file or network access. Inputs and sources are copied.
The catalog supports up to 32 bundles and 256 MiB of canonical SWF and input SWD
data in total. Module selectors are unique within the catalog. Colliding labels
receive distinct debugger paths under `/.swd/`.

The API exposes complete source contents, a current line view, copied-body lookup
and materialized register names. A loaded SWF retains canonical offsets for its
frame actions, initializers, ClipActions and authored Button actions. For
KeyPress handlers, the offset starts at the bytecode after the event header
and key selector. The interpreter and JIT use these offsets to distinguish
identical code in different locations. SWD can be attached after
the main timeline or a separate SWF has been imported. For separate imports
with a DebugID, FlashVM keeps the decoder's canonical bytes and shares that
image between imports with identical bytes. In traced string mode, collecting
the last associated action string releases the image. Arena mode releases
remaining images with the context. Graph serialization carries the action bytes
and drops the native location. A copied-body lookup still returns NOT_FOUND
when the same bytes map to conflicting locations.

Ordinary reports and breakpoint callbacks resolve source on demand. With
source breakpoints or a source step active, FlashVM resolves a unique mapped
body origin once per activation, then searches its offset records at each
checkpoint. Both engines use the same source controls and leave generated
code intact. Symbols keep borrowed source views available with crash action
`NONE`. A JIT crash callback can read the executing source line. Manual
action maps take precedence for the copied report location.
[Source breakpoint API](DEBUG_API.md#fvm_debug_set_source_breakpoint)

Limits: 64 MiB canonical SWF decoding, 16 MiB SWD, 65536 SWD records, 4096 body
candidates and 128 MiB compared body bytes per lookup. Exceeding cold lookup
limits returns UNSUPPORTED. Malformed input and atomic failure preservation are tested;
this does not certify every historic authoring tool's SWD dialect. AVM2/ABC
embedded debug opcodes, automatic external file loading and multi-document
symbol registries remain outside this implementation.

When SWD resolves a crash frame, its filename/line and executing source line are
copied into the report. ZIPs also include available embedded sources under
`sources/moduleN.txt` with original-name/module metadata in `sources/index.json`.
These names are archive-generated; author paths cannot escape the archive.
Clearing symbols invalidates live source views while copied report lines remain
valid. See [complete API reference](DEBUG_API.md), [RU reference](DEBUG_API.ru.md)
and [source breakpoint example](../examples/debugger/source_breakpoints/README.md).

## Русский

Для AVM1 связь с исходниками читается из отдельного SWD, который должен совпасть
с DebugID в SWF. Импорт принимает FWS/CWS и FWD6–8, исходный текст, строки,
имена register-переменных и идентификаторы модулей. Старые символы заменяются
только после полной успешной проверки. Карта того же канонического SWF
заменяется, а карта другого SWF добавляется в каталог контекста. Обрезанные данные, несовпадающий DebugID,
неизвестные записи и неверные ссылки отвергаются. Breakpoint из файла сам по
себе не включает остановку. Имена файлов используются как метки: никакие пути
автоматически не открываются и не загружаются.

Интерпретатор и JIT используют точные смещения действий кадров,
инициализаторов, ClipActions и действий авторских кнопок в загруженном SWF.
У обработчика KeyPress отсчёт начинается с байткода после заголовка события
и селектора клавиши. Движки различают одинаковый байткод в разных местах.
SWD можно подключить после импорта основной шкалы или отдельного SWF.
При отдельном импорте SWF с DebugID FlashVM удерживает канонические байты
декодера и использует тот же образ для побайтно одинаковых импортов. В режиме
трассировки строк сборка последней связанной строки действий освобождает
образ. В режиме арены оставшиеся образы освобождаются вместе с контекстом.
Сериализация графа переносит байты действий без нативной привязки. Если копия
байткода соответствует нескольким позициям, поиск по ней возвращает NOT_FOUND.
API выдаёт полный текст файла, текущую строку без CR/LF и известные имена
регистров. При активной точке или шаге по строкам VM один раз за активацию
сопоставляет тело с картой и затем ищет в ней смещения. Интерпретатор и
JIT проверяют команды в общих точках останова. В обработчике доступно
имя файла и строка, в том числе при политике сбоя `NONE`.
[Точки останова по исходнику](DEBUG_API.ru.md#fvm_debug_set_source_breakpoint)

В отчёт копируется выполнявшаяся строка; ZIP получает также встроенные исходники.
После удаления символов postmortem-копия остаётся доступной. На контекст
поддерживается до 32 наборов и до 256 МиБ канонических SWF и входных SWD
суммарно. Номера исходников уникальны в каталоге, а совпадающие имена
получают отдельные пути под `/.swd/`. AVM2, автоматическая загрузка исходников
и все исторические диалекты пока не заявлены.
Обычный и FORCE сохраняют прежнее разделение стоимости и доступности данных.

Validation / проверки v0.534: 1110 CTest cases in each Linux minimal and JIT
profile; five targeted ASan/UBSan cases. swd_sources covers ordered/unordered
records, every truncated input prefix, DebugID/version/record rejection, CWS,
ambiguous duplicate bodies, source lines after symbol removal, JIT fault stops
and interpreter breakpoint registers. swd_allocation checks atomic OOM retries
without replacing a pending exception. The independent Python ZIP reader checks
source module contents, index, executing line, CRC and JSON. The tutorial checker
checks line comments, absence of assertions and every public debugger function's
reference entry and README links. These checks do not certify foreign OS/CPU
execution or every historic SWD producer.

For conditional source breakpoints, see [fvm_debug_set_source_condition](SWD_CONDITION.md)
and [описание на русском](SWD_CONDITION.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_debug_load_swd` | function | [include/flashvm/source_debug.h:25](../include/flashvm/source_debug.h#L25) |
| `fvm_debug_set_source_breakpoint` | function | [include/flashvm/source_debug.h:58](../include/flashvm/source_debug.h#L58) |
| `fvm_debug_set_source_condition` | function | [include/flashvm/source_debug.h:69](../include/flashvm/source_debug.h#L69) |
<!-- source-links:end -->
