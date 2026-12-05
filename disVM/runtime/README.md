[Editor idle waits / Ожидание редактора](EDITOR-IDLE.md) · [Русский](EDITOR-IDLE.ru.md)

[Filesystem volumes](VFS-VOLUMES.md) · [Русский](VFS-VOLUMES.ru.md)

[DisVM RAM upload and remote execution](../examples/ram-launch/README.md) · [Русский](../examples/ram-launch/README.ru.md)

[Local Limbo publication capabilities — runtime0.135](VFS-PUBLICATION.md)

[Prepared trees and publication requests — runtime0.134](VFS-EXPORT.md)

**Master execution policy:** [mandatory native concurrency / обязательная многопоточность](NATIVE-STATUS.md). Single-threaded/exclusive execution modes are removed; older version notes below are historical.

[Native concurrency readiness: broader acceptance and remaining scope](NATIVE-READINESS.md)

[Alias charge sorting: preserve shared retry on native allocation failure](PACKET-CHARGE-RETRY.md)

[Fast service budgets: independent reader retries without starving RC](FAST-SERVICE-FAIRNESS.md)

[Native shutdown borrow cutoff and public C++98 epoch ABI](SEALED-BORROWS.md)

[Strict retirement and drain admission: no legacy destruction after RC refusal](STRICT-RETIREMENT-ADMISSION.md)

[Concurrent large graphs: native bounds, overflow fix and strict packet/claim probes](CONCURRENT-LARGE-GRAPHS.md)

[Strict native concurrency: collector exclusion disabled, audit and remaining failures](STRICT-NATIVE-CONCURRENCY.md)

[Independent Fast queue budgets and bounded refusal visits](FAST-QUEUE-FAIRNESS.md)

[Frame retry without waiting for unrelated Fast backlog](FAST-RETRY-PROGRESS.md)

[Root index and arena search progress under native concurrency](METADATA-PROGRESS.md)

[Duke queue progress and hard-limit fallback routing](DUKE-QUEUE-PROGRESS.md)

[Shared frame packet fairness beside unsupported finalizers](PACKET-FAIRNESS.md)

[Dedicated Cycles without tracing park requests; joined-thread accounting](NATIVE-CYCLES-NO-PARK.md)

[Guarded scalar/raw copies and SELF — runtime0.89](SHARED-BYTES.md)

[Guarded hosted MOVP — runtime0.88](SHARED-POINTER.md)

[Canonical managed object sidecars — runtime0.87](GUARD-REGISTRY.md)

[Atomic collector work consumption — runtime0.86](GC-PENDING.md)

[Checked aggregate tail entries — runtime0.85](AGGREGATE-TAIL.md)

[Checked x64 owner tail entries — runtime0.84](OWNER-TAIL.md)

[Hosted C scalar GC fields — runtime0.83](GC-FIELDS.md)

[Reserved retirement metadata — runtime0.82](RETIREMENT-QUEUE.md)

[Invocation-local stack checking — runtime0.81](STACK-CHECK.md)

[Loader and exception ownership — runtime0.80](BOUNDARY-COUNTS.md)

[Hosted allocator metadata — runtime0.79](HEAP-POOL.md)

[Synchronized external-root metadata — runtime0.78](ROOT-REGISTRY.md)

[Audited x64 pointer-constructor tail entry — runtime0.77](POINTER-TAIL.md)

[Transactional pointer-list C constructor — runtime0.76](POINTER-BUILDER.md)

[Direct rooted capture into local cleanup — runtime0.75](MANAGED-OWNERS.md#runtime075-capture-directly-into-the-cleanup-ledger)

[Tracked replacement of published owners — runtime0.74](OWNER-SLOTS.md#runtime074-replacement-without-an-untracked-predecessor)

[Checked pointer-list construction in mixed JIT — runtime0.73](JIT-COUNTS.md)

[Actual Sys descriptor owners and retirement — runtime0.72](SERVICE-COUNTS.md)

[Native MCALL and remaining reviewed observations — runtime0.71](CALL-COUNTS.md)

[Heap header observations — runtime0.70](HEAP-SNAPSHOTS.md)

[Module/link ownership — runtime0.69](MODULE-COUNTS.md)

[Explicit opcode retains — runtime0.68](OPCODE-COUNTS.md)

[Retained Heap ownership — runtime0.67](HEAP-COUNTS.md)

[Retained heap Type counts — runtime0.66](TYPE-COUNTS.md)

[Shared strong-owner slots — runtime0.65](OWNER-SLOTS.md)

[Retained object bitmaps and dirty flags](RETAINED-SCENE.md) / [RU](RETAINED-SCENE.ru.md)

Runtime0.118.0: [native UI/Dis owner split](THREADING.md) / [русский](THREADING.ru.md). The graphical host keeps UI on main and Dis on an OS worker by default; `--gc-worker` additionally runs deferred RC and cycle collection on separate Fast/Cycles OS threads at stopped-world safepoints (`--gc-inline` remains the default).

[Scalar asinc capture publication prototype](../../compiler/runtime/ASINC-VIEWS.md) / [RU](../../compiler/runtime/ASINC-VIEWS.ru.md)

[Explicit binary/debug export — Ctrl+F7 / Ctrl+Shift+F7](../../ide/ARTIFACT-EXPORT.md)

[Desktop gestures and rendering](../../ide/DESKTOP-WORKSPACE.md) · [Session clipboard](../../ide/DESKTOP-CLIPBOARD.md) · [Launch menu](../../ide/ENTRYPOINTS.md)

[F7 Build / F8 diagnostics — v0.1671](../../ide/BUILD-PANEL.md) · [Русский](../../ide/BUILD-PANEL.ru.md)

# Experimental runnable Dis and IDE services (NC64)

[Captured Sys calls and result ownership](SYS_CAPTURE.md) / [RU](SYS_CAPTURE.ru.md):
fixed native frames, packed result spans and callback-safe operands.

The desktop captures immutable native commands and rasterizes dirty tiles on up to four workers.
[Ownership and async behavior](../../flashVM/doc/RENDER_ASYNC.md) / [RU](../../flashVM/doc/RENDER_ASYNC.ru.md).

Runtime **0.32.1** — [OS filesystem contracts](FILESYSTEM.md) / [RU](FILESYSTEM.ru.md).

Use `python3 build_menu.py`, select `all` or `disvm-runtime`, and accept the
defaults. After building, choose **4** for the Dis channel example or **5** for
IDE workspace services. Installed commands also work independently:

```sh
bash out/disvm-runtime/run-console.sh
bash out/disvm-runtime/run-ide.sh
```

This is an actual native executable loading and executing compiled Limbo modules:
production Dis decoding, instructions, architecture-selected AMD64/ARM64/RV64 guarded native leaves, stacks,
module linking, reference counting and cycle collector are retained. `up` and its
named `R` subobject use the existing OS TLS context. Blocking Dis channels and
spawned Limbo processes run above one native owner using a FIFO scheduler. This
console runtime keeps that ownership model. The graphical executable runs its FlashVM/SDL owner concurrently on main and its exclusive Dis heap owner on a real OS worker; parallel shared-heap Limbo spawn remains the next scheduler stage.

The workspace example executes production idecore/ideworkspace modules and the callable
workspace tutorial: it creates document owners, takes a revision-bound build
snapshot and stops all services through channels. It does not fabricate compiler
output. The [interactive terminal editor](../../ide/dis/examples/editor-console/README.md)
also provides editing, Undo/Redo, search, AS/Limbo declarations/call tips and actual
UTF-8 file save/load. The optional `disvm-editor` executable now connects these document/input services to actual FlashVM TextField rendering; see the graphical tutorial below. The FlashVM
windowed examples remain separately launchable from the same build menu.

## Explicit experimental ABI

Classic bootstrap output uses four-byte cells; native host pointers and legacy
WORD are eight bytes on these 64-bit Linux builds. Silently mixing them corrupts frames,
pointer maps, alt tables and Sys arguments. This runner therefore uses a separate
**NC64** experimental cell target with magic **819264** (classic **819248**).
Native cells, int slots and pointer-map slots are eight bytes. Sys frames and
maps are generated by the matching compiler. This is not the proposed standard
Dis ABI64 with 32-bit int, nor a claim of complete classic Limbo integer-overflow
semantics. Classic modules are rejected, not reinterpreted. Existing compiler,
SDK and IDE packages keep their classic format unchanged.

`limbo-native` is installed beside `disvm` solely for this target. Example:

```sh
./limbo-native -g -I include/limbo -o console-check.dis examples/console-check/main.b
./disvm console-check.dis
```

The installed program is `limbo_dis`. It uses Coco/R and verified semantic
passes to build FIR, then links a native image. The build uses it for runtime
modules, embedded services and the paired IDE. Debug symbols ship alongside the
modules. The [built-in debugger](DEBUGGER.md) supports session-bound run control
and stack/object inspection. [Compiler pipeline](../../compiler/limbo/OWN_COMPILER.md).

## Host boundary

The native Linux build selects AMD64, ARM64 or RV64 from the actual CPU and checks the C compiler target. See [platforms and verification](PLATFORMS.md). Normal Sys support includes production string
formatting/tokenization/UTF helpers, stdout printing and read-only module/file
opening plus read/readn through FlashVM's file port.
[Existing write-only opens](WRITE-OPEN.md) support OWRITE without create/truncate. Unavailable Sys calls report
explicit failures. One stdout message is bounded to a 4096-byte formatting buffer.
No successful empty Sys service, external emu, Inferno Draw or full
Inferno filesystem is substituted. Create/write supports actual files with OWRITE/0666 plus standard output/error.
Standard descriptors 0/1/2 are borrowed through FlashVM's common standard-stream
port. Other open/create flags and permissions are rejected. Network namespaces, Styx,
full environment/namespace control remain to be connected. Hosted Processctl supplies
child termination/wait cancellation, live resident metadata and coherent arena counters.
The built-in supervisor supports pause/continue/step/terminate through a separate
endpoint. Guest supervisor capabilities and portable priority control remain pending.
[Inherited namespaces](VFS-NAMESPACE.md) support FORKNS/NEWNS, chdir, [directory union bind](UNION-NAMESPACE.md),
unmount and retained file/module operations; full provider VFS remains pending. See [current API readiness and
next control-plane contracts](CONTROL-PLANE.md).

The standalone executable owns one bounded 64 MiB arena. Stable block headers
allow the retained Inferno RC and cycle collector to traverse it; first-fit
allocation currently splits blocks without coalescing, so fragmentation can hit
the limit. The allocator is private to this experimental host and can be replaced.
Cycle collection runs between scheduler slices on the owner, not concurrently;
existing collector-worker/safepoint APIs remain the future shared-owner path.
The runner bounds simultaneous processes and total scheduler slices, diagnoses
blocked-process deadlock, and relies on OS process teardown for its final native
resources. It is not yet a reusable independently destructible embedding object.

`--jit` and `--no-jit` select guarded leaves or interpretation. `--test-control`
explicitly enables an isolated `/dev/sysctl` halt node for unchanged IDE regression
clients. It is disabled during normal examples. Test automation checks exit
status and PASS/FAIL text because those existing tests intentionally halt on both
successful and failed assertions.

Local source-view adaptations are kept in `prepare.py`; imported files retain
manifest hashes. The byte-array descriptor fix is also supplied as an upstream
patch: legal byte arrays have module-local descriptors, so pointer identity with
`Tbyte` cannot be required. Alt headers are adapted only for NC64, with checked
narrowing to internal native counters.


The normal and native-cell bootstrap builds reserve a real sentinel slot in the
old generated yacc parser stack. This avoids forming `&yys[-1]`, which UBSan
identified during Sys-interface compilation. The adaptation runs after either
the pinned parser or a fresh iyacc generation; no grammar action is changed.


Module resource names resolve relative to the entry module's directory. The
runner and launch scripts preserve the caller's working directory for ordinary
Sys file paths. Installed applications can therefore find their sibling modules
while loading/saving relative user paths. This is resource lookup, not a filesystem
sandbox. Embedded NUL paths are rejected before any native open or truncation.


### File positioning and IDE resource windows

Native `Sys->seek` now uses the shared
[`fvm_port_file_seek`](../../flashVM/ports/file_port.h) adapter. `SEEKSTART`,
`SEEKRELA` and `SEEKEND` support negative relative offsets where the resulting
position remains nonnegative. A failed seek returns `big -1` without changing
the logical cursor. The native port currently uses checked `long` positions;
Linux AMD64 supports offsets above 2 GiB. Platforms with narrower `long` reject
unrepresentable offsets rather than truncating them. No wider-platform runtime
acceptance is implied. Standard descriptors and the isolated test-control node
are not seekable. Read-only handles reposition reads; write-only handles
reposition writes and may create holes if a later write extends the file.
Existing FlashVM `rw` channel handles retain independent read/append positions
and explicitly reject this new positioning API.

The installed terminal IDE offers `inspect PATH`: a separate
[Idefiles process](../../ide/dis/bridge/idefiles.README.md) measures the actual
file and returns a bounded binary window over typed channels. The console shows
the first sixteen bytes in hexadecimal. The service can also read arbitrary
start/end-relative windows up to 64 KiB for future debugger and source views.
It closes each file before replying and never retains a descriptor or array
between requests. Measurement/read are not a transactional file snapshot; another
writer may change the file between native operations. This is ordinary native
file access, not complete Inferno namespaces, Styx, or a sandbox.

Позиционирование `Sys->seek` работает через общий файловый порт FlashVM.
Команда IDE `inspect ПУТЬ` читает бинарный заголовок через отдельный Limbo-сервис
с каналом запросов/ответов. Смещения проверяются до сужения типа, ошибки не
меняют логическую позицию, стандартные потоки не перематываются. Для существующих
каналов FlashVM `rw` сохранён прежний режим независимого чтения и дописывания.


### Selected standard modules (runtime 0.2.0)

The package now registers actual $Srv, $Math and $Loader. Eight selected Limbo
libraries are compiled/installed with debug symbols: Bufio, String, Arg, Readdir,
Debug, Dis, Styx and Styxservers. Canonical /dis/lib paths for exactly those names
resolve to package siblings; ordinary Sys file paths keep their original native
meaning. `run-modules.sh` or post-build menu **7** executes the fully commented
[module tutorial](../examples/standard-modules/README.md). It is included in
installed checks. [Per-module executed coverage and open services](../libraries/README.md)
is authoritative: /prog, complete Sys/namespace/directory services and live Styx
serving have not been supplied by copying a library.

$Srv retains upstream error cleanup/GC roots and uses the shared native resolver
with a real lock. $Math retains checked wrappers/vector operations; scalar IEEE
functions use native libm. $Loader returns actual module instruction/type/link
snapshots. Unsupported services still fail explicitly. The default single-owner
scheduler/GC restrictions remain; synchronous DNS is not an asynchronous worker.

The NC64 runtime keeps private eight-byte numeric tables. New upstream classic
native ICASE/ICASEL/IGOTO leaves are deliberately declined for NC64; checked C
adapters execute those forms. The core retains and separately tests upstream
classic native table leaves. Tests verify all three opcodes are actually emitted,
selected destinations are correct and malformed full-width/unaligned table data
cannot silently truncate a destination PC.

Модули доступны без внешнего emu. Наличие debug.dis не означает готовый /prog,
а наличие Styx-кодека — готовую VFS. Проверочный пункт 7 исполняет реальные
поддержанные функции и проверяет ошибочные входы; подробные ограничения указаны
в таблице готовности модулей.

### Graphical editor (runtime 0.3.0)

[English tutorial](../../ide/dis/examples/graphical-editor/README.md) ·
[Русское руководство](../../ide/dis/examples/graphical-editor/README.ru.md).
Build [our AS2 display compiler](../../compiler/as2/view/README.md), then build
`disvm-editor` with `DVM_RUNTIME_EDITOR=ON` and
`DVM_AS_VIEW_COMPILER=/absolute/path/as2_viewc`, `DVM_FIR_COMPILER`,
`DVM_FIR_OPTIMIZER` and `DVM_SWF_LINKER` paths; SDL windows additionally require
`DVM_EDITOR_SDL=ON` and an explicit SDL2 SDK. The console `disvm` keeps its existing
graphics-free build. `$Unibus` is registered by the shared runtime; operations
resolve the current process's [native launch binding](host_interface/README.md).
The optional local editor backend borrows stack-rooted channels until Limbo
explicitly detaches. No cross-heap
pointers are transmitted. File/save/history policy runs in Limbo; TextField
presentation uses FlashVM, and the thin SDL host only presents pixels/events.
The Dis-selected viewport, mouse/scrolling, search/path fields and bundled-font scaling are documented in the tutorial; AS-worker/debugger integration remains open. `--events` is offscreen replay, not physical UI proof.

### Bundled font and size (runtime 0.4.0)

Noto Sans Mono/OFL is packaged beside the module; no font selection is required.
Default size is 11. Ctrl+wheel and SDL two-finger pinch propose bounded Dis-owned
zoom with actual row geometry, including desktop touch-capable adapters.
[English contract](../../ide/dis/ZOOM.md) · [Русский](../../ide/dis/ZOOM.ru.md).
The signed-int32 envelope fix is exercised by real NC64 codec tests.


## Current real numeric/string and graphical examples

[Decimal/Unicode append](../examples/decimal-append/README.md) ships runnable
`decimal-append.dis`, its fully commented source and bilingual instructions.
The [editor resize contract](../../ide/dis/RESIZE.md) describes component 0.5.0
Canvas/Style matching, allocation bounds and retained Dis-owned prompt/source
state. Keep the host/controller pair together when updating packages.


## Source clipboard, component 0.6.0

Ctrl+C/X/V uses acknowledged native clipboard values and a private Dis transfer
owner. Multi-fragment Unicode paste is one source Replace/Undo; empty clipboard
is a no-op and failed Cut cannot delete source. [Bilingual protocol/tutorial](../../ide/dis/CLIPBOARD.md).
Ship the host, controller and ideclipboard.dis together. Ordinary replay remains
process-local; explicit --clipboard-events tests use SDL's clipboard API under
the selected video driver. Native file saving is a separate action.

## Dis input fields, component 0.7.0

The [field contract and runnable example](../../ide/dis/FIELDS.md) cover reusable
Idefield Unicode navigation/selection, glyph-based native caret/drag proposals
and modal clipboard ownership. All field edits remain Dis policy and preserve
source history; Enter alone submits a document/file command. Rebuild the matched
host, controller, idefield.dis, ideinput.dis and interfaces together.
[Русский](../../ide/dis/FIELDS.ru.md).

## Our compiler and scalar inspection, component 0.8.0

The [direct FIR→Dis target](../../fir/v1/doc/DIS_BACKEND.md) executes actual code
from our C99 emitter and Coco/R numeric Limbo frontend without limbo-native.
`--inspect-words OFFSET COUNT` captures the completed entry-instance scalar data
with bounds/alignment checks and a retained owner; pointer-bearing descriptors
are rejected. It does not expose a live frame, mutate code/data or implement
breakpoints. [Русский контракт](../../fir/v1/doc/DIS_BACKEND.ru.md).

Configure optional cross-project tests with DVM_FIR_COMPILER and
DVM_FIR_SOURCE_COMPILER pointing to our built fir1/fir1_source. The standalone
runtime builds without those optional tools. The native IDE compiles with the
[native module toolchain](../../compiler/limbo/OWN_COMPILER.md).

## Exact instruction quota and scalar CFG, component 0.9.0

`--max-instructions COUNT` bounds total admitted instruction attempts across
scheduler slices and processes. The guard follows the GC poll and precedes
C/native execution; a declined native leaf is still one attempt. Completion
at the exact count succeeds. Failure reports the current unexecuted PC and
`--stats` counters, releases inspection ownership and prints no incomplete DATA.
This is not a wall-clock limit; stdin/UI progress does not reset it.
Runtime 0.27.0 makes an explicit instruction quota supersede the legacy slice
budget, so quantum 1 no longer fails prematurely at 100000 slices. Without an
explicit quota the previous busy-work slice policy remains in force.

Our [Coco/R terminal Limbo decisions and Dis CFG](../../fir/v1/doc/DIS_BACKEND.md)
now execute without bootstrap emission. For N static traces, N captured words
precede N executed flags. The [conditional tutorial](../../fir/v1/examples/dis/decision.b)
returns 42 in the second slot, with flags `[0,1,0]`. Slots are not an event log;
source loops/phi, module ABI and Dis SBL remain separate work.
[Русский](../../fir/v1/doc/DIS_BACKEND.ru.md).

## Binary64 capture view, component 0.10.0

Our direct FIR emitter now executes f64 constants/copy and four real arithmetic
operations, including numeric AS1/2/3 Coco/R inputs. `--inspect-reals OFFSET COUNT`
uses the existing retained pointer-free entry-data inspection with explicit
binary64 interpretation and `REAL offset value` output (17 significant digits).
It is mutually exclusive with --inspect-words, has the same aligned bounds and
error cleanup, and emits no snapshot on execution/quota failure. Executed flags
are still integer words. See the [bilingual backend contract](../../fir/v1/doc/DIS_BACKEND.md)
and [commented source/SDK example](../../fir/v1/examples/dis/README.md#binary64-as-source).

Добавлены явное чтение binary64 и прямой числовой путь AS1/2/3→FIR→Dis.
Тип диапазона задаёт клиент; флаги trace читаются как words. Полного AS/Limbo,
динамических преобразований и самодостаточного отладочного описания типов нет.

## Our homogeneous Limbo real compiler

FIR compiler 0.9.0 selects `value(): real` through Coco/R, emits explicit f64 and
`limbo_real` provenance, and executes through our direct Dis backend. The new
[commented example](../../fir/v1/examples/dis/README.md#limbo-real) also relinks
from the installed C99 SDK. Seven supported function bodies are compared against
independent binary64 bit oracles and the Inferno compiler in both dispatch modes.
The reference path is only an oracle; our programs use our emitter.

[Hybrid big-table builtin](../examples/hybrid-table/README.md): dynamic numeric/string keys, prefix length, copied slices and immutable key snapshots. Hosted-only extension; it is not exported to Inferno.

## Generated table programs

Our Coco/R/FIR compiler now emits [native table Dis images](../../fir/v1/doc/TABLES_DIS.md) using checked Bigtable imports and precise GC maps. Runtime 0.15 provides the matching eager validation helpers. `--quantum 1` exercises GC between instructions; default scheduling stays 2048. `--stats` includes collector passes/epochs and live table/key-owner counts. Scalar inspection checks the requested range's GC bits, so captures can coexist safely with mapped String data.

[Direct scalar big CFG (FIR 0.17 / runtime 0.20)](../../fir/v1/doc/BIG_CFG.md) · [Русский](../../fir/v1/doc/BIG_CFG.ru.md).

[Big source comparisons/decisions (FIR 0.18 / runtime 0.21)](../../fir/v1/doc/BIG_DECISIONS.md) · [Русский](../../fir/v1/doc/BIG_DECISIONS.ru.md).

[Acyclic table decisions (FIR 0.19 / runtime 0.22)](../../fir/v1/doc/TABLE_CFG.md) · [Русский](../../fir/v1/doc/TABLE_CFG.ru.md).

[Typed 64-bit shifts and int counts (FIR 0.20 / runtime 0.23)](../../fir/v1/doc/BIG_SHIFTS.md) · [Русский](../../fir/v1/doc/BIG_SHIFTS.ru.md).

## IDE application entry

On Linux64 with SDL2 the graphical package ships `desktop-paired.dis`,
`desktop-view.swf` and `run-desktop-ide.sh` for menu 8. The launcher connects
DisVM to the FlashVM daemon over a private Unix StyxRPC socket.
The workspace package builds and installs `disvm` and `flashvm_styx_player`
as its runtime executables. The older embedded editor can be built separately
with `DVM_RUNTIME_EDITOR=ON` in the runtime CMake project.
[Entry points](../../ide/ENTRYPOINTS.md). Portable lifecycle and pointer clients
remain available in both runtime packages. The console launcher in the paired
package is `run-ide-console.sh`.
F7 Build/F8 diagnostics are implemented; Run/Debug controls and full Dis debugger wiring remain unfinished.

Compiler 0.21/runtime 0.24 table helpers are documented in
[TABLE_MUTATION](../../fir/v1/doc/TABLE_MUTATION.md) ·
[Русский](../../fir/v1/doc/TABLE_MUTATION.ru.md).

## Complete JIT entries and NC64 policy (v0.1647)

Inferno 637d618 adds `Jit.dispatch` beside guarded `Jit.entry`. AMD64/ARM64 have
complete decoded entries for 173 active opcode IDs; 166 retain guarded native
fast paths and seven enter the shared C executor through a tail bridge. These
are separate availability metrics. Original Dis PCs, scheduler behavior, GC
metadata and C exception frames remain in use. See the
[upstream contract](../upstream/libinterp/tests/README.complete-dispatch.md).

The hosted NC64 runtime sends direct and complete fast callbacks through the
same `native_leaf.c` policy. Classic CASE/CASEL/GOTO native leaves use four-byte
table cells and therefore decline to the checked NC64 C adapters. Only a
nonzero native fast completion increments `native` statistics; C-only complete
entries do not become native fast successes merely because a tail stub ran.
No Jit pointer is reread after a callback. The prepared source transformation
checks its exact executor anchor rather than silently dropping this adaptation.
`disvm_complete_tail_nc64_policy` checks both routes, callback counts and zero/
positive/negative completion under the same production policy implementation.

Входящие complete JIT-входы импортированы без правок снимка. Обе ветки исполнения
сохраняют нашу NC64-политику таблиц и счётчиков. Это не блоковый JIT и не обещание
полной нативной реализации всех состояний opcode. C-обработчики сохраняют своё
владение, выделение памяти, блокировки и исключения. Расширения языка компилятора
и адаптация хоста остаются в FlashVM.

## OS filesystem services — v0.1650

[English contract](FILESYSTEM.md) · [Русский контракт](FILESYSTEM.ru.md) · [Executable tutorial](../examples/filesystem/README.md).

Sys stat/fstat/dirread and actual Readdir now run through selected platform ports.

[Channel-owned directory browsing, console commands and lifecycle](../../ide/dis/DIRECTORIES.md) / [RU](../../ide/dis/DIRECTORIES.ru.md).

[Graphical selected-entry browser and checked UI requests](../../ide/dis/GRAPHICAL-BROWSER.md) / [RU](../../ide/dis/GRAPHICAL-BROWSER.ru.md).

[Native C modules: ABI, GC, errors, workers](NATIVE_MODULES.md) · [Русский](NATIVE_MODULES.ru.md) · [Runnable every-line-commented example](../examples/native-module/README.md).

## Optional compiler service — v0.1903

[Contract EN](../../ide/COMPILER-SERVICE.md) / [RU](../../ide/COMPILER-SERVICE.ru.md).
DVM_RUNTIME_COMPILER exposes the C99 FIR/SWL libraries and the packaged
Coco/R compiler through Fircompiler. Named Limbo builds from the IDE emit Dis
and `.sbl` through FIR and the NC64 linker. DisVM resolves includes in the
caller's namespace while the compiler works in a separate process. The
Idecompiler worker coordinates workspace tickets for F7 Build and F8 diagnostics.

[Exact integer identities in the compiler library](../../fir/v1/doc/INTEGER_IDENTITIES.md) / [RU](../../fir/v1/doc/INTEGER_IDENTITIES.ru.md): verified optimization before Dis/SWO emission; rebuild matching FIR libraries and relink this service.

[Native owner-scope error checkpoints and exact limitations](NATIVE-UNWIND.md).

[Rooted managed owners across native workers](MANAGED-OWNERS.md).

Preallocated root groups: [ROOT-BATCH.md](ROOT-BATCH.md), reservation/publication/clear without allocation in the publication interval.

Guarded mapped replacement: [SHARED-MAPPED.md](SHARED-MAPPED.md), opt-in MOVMP with rooted retirement outside access locks.

Rooted list-head projection: [SHARED-HEAD.md](SHARED-HEAD.md), opt-in HEADMP with actual allocation bounds and source-container lifetime.

Measured costs and pending investigations: [PERFORMANCE-COSTS.md](PERFORMANCE-COSTS.md).

Pointer-list head/tail: [SHARED-LIST-POINTER.md](SHARED-LIST-POINTER.md), rooted source capture and guarded interior MOVP.

Runtime0.94 adds [guarded scalar/raw list heads](SHARED-LIST-BYTES.md), an installed
[Limbo example](../examples/guarded-list-bytes/README.md) and measured cost tracking.

Runtime0.95 adds [jointly guarded integer conversions](SHARED-INTEGER.md) and an
installed [commented example](../examples/guarded-integer/README.md).

Runtime0.96 adds [15 jointly guarded integer operations](SHARED-ARITHMETIC.md)
and a native three-span API in the existing canonical guard domain.

Runtime0.97 replaces generic arithmetic guard metadata with [compact small ranges](SMALL-RANGES.md)
while preserving canonical-domain exclusion and managed admission.

Runtime0.98 extends guarded arithmetic to [products, quotients and remainders](PRODUCT-DIVISION.md),
preserving zero-divisor precedence and signed MIN/-1 behavior.

Runtime0.99 adds [eight guarded shifts](SHARED-SHIFTS.md), with native WORD count
slots even for BYTE and count-error precedence. Six actual emitted tails are
checked separately from two native-only LSR dispatch paths. NativeWorld remains.

Runtime0.100 isolates [POSIX error transfers](NATIVE-UNWIND.md#sanitizer-aware-posix-transfer--runtime0100)
so TSan observes nonlocal unwinds even with glibc fortification. Normal builds
retain the fortified symbol. This fixes the prior cumulative shift-fixture
sanitizer failure, without changing NativeWorld or shared-heap admission.

Runtime0.101 adds [eighteen guarded integer branches](SHARED-BRANCHES.md),
including conditional target reads and owner-local PC publication. Actual x64
tails use the same handlers. General NativeWorld serialization remains.

Runtime0.102 adds [continuous source/field guards and LENA](ARRAY-LENGTH.md).
The native extension preserves the original access on BUSY/refusal; callers
end it before retry/error. No temporary roots/owners or allocation in LENA.
NativeWorld and caller-proven root/referent lifetimes remain required.

Runtime0.103 adds [continuous list traversal and LENL](LIST-LENGTH.md), using
try-only generic span extension while keeping source/visited links held. No
temporary roots/owners or allocation, with retained Brent/error semantics.
Caller root/lifetime exclusion and NativeWorld remain required.

Runtime0.104: [guarded LENC](STRING-LENGTH.md) preserves source/output guards
while adding the signed int length field. ASCII/Rune normalization, H/NULL and
INT_MIN semantics stay exact; no temporary root/allocation is introduced.
Caller root/referent lifetime and NativeWorld remain required. See the
[commented Limbo example](../examples/guarded-string-length/README.md).

Runtime0.105: [six guarded string branches](STRING-BRANCHES.md) retain both
source cells, validated len/max fields and common-prefix payloads through
conditional PC publication. Signed32 Rune ordering and lazy targets remain exact.
No temporary owner/root/allocation is introduced. NativeWorld remains required;
string builders and mutations need their own compatible protocols.

Runtime0.106: [six guarded REAL branches](REAL-BRANCHES.md) snapshot both inputs
under one union, release it before FP evaluation, and sample a taken target in a
separate interval. Current FP behavior and lazy targets are retained; input pair
and target have explicitly separate observation points. NativeWorld remains.

Runtime0.107: [atomic root-group replacement](ROOT-REPLACEMENT.md) closes the
registry remove/publish visibility gap with preallocated metadata and no callbacks
or owner transfer. Independent referent/epoch/lock-order requirements remain;
NativeWorld still serializes general managed execution. A commented native C
example and native/actual-GC diagnostics are included in the installed SDK.

Runtime0.108: [four guarded REAL arithmetic operations](REAL-ARITHMETIC.md).
Coherent input capture ends before native FP; output publishes in a later
interval. This is not atomic shared RMW. NativeWorld remains required.

Runtime0.109: [complete guarded C dispatch](GUARDED-DISPATCH.md). Four missing
REAL dispatcher cases are repaired. Reaching a tail is not evidence that it
completed an opcode; new runtime controls require exactly one genuine operation.
The generated85-operation source closure is audited separately. NativeWorld stays.

Runtime0.110: [six FP conversions](REAL-CONVERSION.md) snapshot under source
exclusion, convert unlocked and publish under output exclusion. Four actual
Limbo/x64 tails complete exactly once; CVTRF/FR have actual C dispatch evidence.
Rounded integer refusal preserves output. NativeWorld remains required.

Runtime0.111: [generic rooted Heap holds](HEAP-HOLD.md). Actual list-hold now
uses common slot capture/retain/mark/root and consuming error-safe retirement.
String/List/H, indirect graph Cycles and Fast baselines are checked. This is
owner/GC-root lifetime scaffolding, not pointer provenance or parallel admission.
NativeWorld remains required.

Runtime0.112: [conditional prepared-owner commit](HEAP-COMMIT.md) compares the
rooted observation and publishes under one cell interval, reusing incoming root
metadata for the displaced owner. Stale/refusal preserves the candidate; root
refusal rolls back before unlock. No constructor is switched to this API yet;
NativeWorld and constructor-specific rebuild/lifetime protocols remain required.

Runtime0.113: [prepared pointer-list candidates](POINTER-PREPARE.md) reuse the
transactional constructor stage, root the linked node, and support explicit stale-
tail discard/rebuild before conditional commit. CONSP remains serialized; this
is not a new JIT opcode or general parallel managed allocation.

Runtime0.114: [guarded CONSP integration](POINTER-TRANSACTION.md) connects the
actual selected C constructor and existing x64 tail target to capture/prepare/
conditional commit, bounded stale-tail rebuilds and complete multi-error retirement.
Inline/unselected mode stays serialized; NativeWorld is still mandatory.

Runtime0.115: [scalar/raw candidate preparation](VALUE-PREPARE.md) stages
complete unmapped payloads before monitor/root handoff. No scalar/raw opcode or
direct scalar JIT emitter is switched yet; NativeWorld remains required.

Runtime0.116: [scalar CONSB/W/L/F integration](SCALAR-CONS.md) routes selected
C and x64 profiles through capture/prepare/conditional commit and complete
retirement. CONSM/CONSMP and general NativeWorld removal remain separate.

Runtime0.117: [raw CONSM integration](RAW-CONS.md) captures count and source before
callbacks, reuses one immutable native snapshot across stale-tail rebuilds and
drains it despite managed cleanup errors. CONSMP/NativeWorld removal remain open.

Runtime0.118: [typed CONSMP integration](MAPPED-CONS.md) captures a rooted traced
head, builds/commits candidates from immutable references and drains five leases
across errors. Selected C/x64 now use it; NativeWorld remains mandatory.

Runtime 0.122 routes ordinary descriptor I/O and retirement through internal
[native provider handles](PROVIDER-HANDLES.md); guest provider registration,
credentials and complete VFS remain pending.

Runtime 0.123 admits trusted native provider handles to reserved FD slots and
removes native file/directory kind checks from ordinary Sys I/O. The provider-fd
workload exercises memory-backed read/write/list through real guests; no guest
mount/registration or credentials interface is enabled.

Runtime 0.124 adds [retained namespace providers](PROVIDER-NAMESPACE.md) for
trusted host installation, with copied namespace references and opened handles
surviving unmount. Public Inferno mount/walk compatibility remains incomplete;
unsupported provider operations refuse without falling back to native paths.

Runtime0.125 supports provider-source Sys.bind(MREPL), including frozen directory,
subtree and file aliases. [Environment extensions](ENVIRONMENT-EXTENSIONS.md)
distinguish implemented host APIs from the proposed, unimplemented Vfsctl module.

Runtime 0.126 adds ordered directory bind layers, MCREATE selection, exact-layer
unmount and merged dirread for native/provider branches. Lookup does not retry
writes in lower layers. [Compatibility limits and example](UNION-NAMESPACE.md)
cover the remaining Chan.walk, union cwd and guest-security work.

Runtime 0.127 adds the explicit [MAUTORWX union extension](AUTO-UNION.md):
new open/create/load operations select the top branch permitted for their access.
Create checks parent write/search; native checks use effective host credentials,
providers can supply an optional access callback. Classic Inferno bind remains
the default, and live FD operations do not switch resources.

Runtime 0.128 adds [precise chunk results and failure-only metadata](CHUNK-IO.md):
confirmed bytes survive read/write refusal, short writes reach Sys/fprint, and
success/EOF performs no diagnostic stat. Heartbeat change hints and Styx wire
integration are specified separately from the implemented native foundation.

Runtime 0.129 adds [typed provider notifications and selective refresh](PROVIDER-EVENTS.md):
independent consumer cursors, session/generation checks, conservative coalescing,
and a chunk-hint bridge. Provider reread acknowledges only captured versions;
new events stay pending. Network heartbeat and load-based routing remain future work.

Runtime 0.130 adds [automatic source-driven per-thread system inboxes](SYSTEM-EVENTS.md):
native push subscriptions track provider bindings without owner polling or pauses.
The ordinary `/dev/sysevents` device returns exactly one queued record per read,
including readn. The external format remains experimental. [ORDWR and optional
provider journal views](PROVIDER-EVENT-FILES.md) are separate from automatic delivery.

Runtime 0.131 makes [system-event consumption inbox-wide and atomic](SYSTEM-EVENTS.md):
short reads and FD close/reopen preserve the FIFO head; concurrent readers consume
it once. Resync and final exit use allocation-free flags. A full queue or allocator
failure cannot suppress exit; one read still returns one whole event.

Runtime 0.132 [reconciles source subscriptions by exact binding identity](SYSTEM-EVENTS.md):
unchanged taps retain their sessions/watermarks, allocation failure of a new watch
does not drop valid peers, and removed bindings detach even during partial failure.
Cwd changes stop repeating provider initialization. Exhausted scope counters detach
old sources and signal resync without wrapping or falsely retiring the receiver.

Runtime 0.133 adds [Vfsctl effective-layer inspection and indexed edits](VFS-LAYERS.md):
all candidates/properties, signed MINS slots and revision-guarded moves. Moving a
file inherited from a directory creates an exact-file override without changing
the folder or siblings; unmount restores inheritance. Standard Sys.bind stays unchanged.

Runtime 0.134 adds the [native prepared-publication SDK](VFS-EXPORT.md):
request/owner-selected ordinary tree/grant, explicit PREPARE and direct modes,
deferred one-request review, current per-peer rights and automatic source notices.
It includes confined native root exports and combined provider mount/bind.
The guest publication adapter and Styx transport remain pending.

Runtime 0.135 adds [local Limbo publication capabilities](VFS-PUBLICATION.md):
opaque Root/Owner/Endpoint/Ticket/Request types, immutable tree overlays, one-request
owner review, actual native caller PID, explicit direct/prepared modes and ordinary
VFS notification sources. GC finalizers enqueue native cleanup without global stops.
The [live per-connection Styx/network adapter](STYX-SERVING.md) remains pending;
recursive snapshot transfer is not its serving model.

Runtime0.136 validates the [live per-connection Styx serving contract](STYX-SERVING.md)
against actual existing Inferno handlers and codec: separate roots/fids, live
one-directory reads with stat attributes, fresh walks after membership changes,
permissions, and no implicit per-chunk Twalk. No snapshot API or network service
is claimed by this acceptance checkpoint.

The [native C reuse assessment](STYX-NATIVE.md) identifies Inferno libstyx/devmnt
and links the original already-vendored lib9 C codecs in a dedicated wire-vector
check. C server/client VFS/transport adapters remain pending.

Runtime0.137 imports [complete native Inferno lib9/libstyx](../native/README.md)
from current experiment with upstream native64 server fixes. Separate Linux64
archives and original dispatcher/codec/thread-isolation acceptance are available;
production VFS transport and kernel-client adaptation remain in progress.

Runtime0.138 refreshes original libstyx stream/stat handling: fragmented/coalesced frames, short writes/EINTR, bounded long stat/wstat records and native sanitizer acceptance. See [native library checks](../native/README.md).

Runtime0.139 adds original C Styx per-connection msize/session negotiation, attach rollback/identity protection and ordered fid cleanup, including malformed-frame dispatch retirement. [Scope and checks](../native/README.md).

Runtime0.140 adds live C Styx directory callbacks, whole-record cached pagination, provider-denial confinement and POSIX shutdown ownership. Real two-client TCP read/write/stat/live-view and cleanup acceptance joins the native/sanitizer suite. [Scope](../native/README.md).

Runtime0.141 adds per-fid native context ownership in original libstyx and a scalar [VFS file-grant bridge](../native/vfs/README.md), with TCP tests for separate opens, partial/refused/uncertain writes, read-only publication ceilings and retained handles after unpublish. General directory service, authenticated attach and mount client remain separate.

Runtime0.142 extends the native bridge with confined [directory/node capabilities](../native/vfs/TREE.md), live peek/commit directory records and identity-checked rewind. Retained view handles use captured-object metadata; virtual/composed parents preserve view-defined semantics. Actual TCP tests cover hidden/pending nodes, nested paths, permissions, unpublish and replacement.

Runtime0.143 adds [per-connection native publication admission](../native/vfs/PEER.md),
submit-only endpoints that safely outlive joined owner close, fixed trusted peer
provenance and separately selected live roots. Native/TCP tests cover cancellation,
file/directory kind checks, equal Qid isolation, reset and owner-close lifetime.

## Deferred attach / Отложенный attach (runtime0.144)

[Native deferred Rattach](../native/vfs/DEFERRED.md) now preserves pending tag/fid until a
reviewer signals the socket owner. Flush/reset/disconnect/shutdown retire the
request before any later reply; no client retry or guest suspension is required.
The original Inferno implementation and VFS TCP tests cover dedicated native
review, pipe wakeup, cancellation, denied publication close and shutdown.

## Native mounted client / Native mount-клиент (runtime0.145)

[Native client/provider API and example](../native/vfs/MOUNT.md) use original Inferno lib9 codecs,
independent remote fids, precise chunks and ordinary provider lifetime. Real TCP
tests cover prepared publication, partial writes, lost acknowledgements, bounded
framing/deadlines, directory records and native loss notifications. The first
client serializes one RPC per connection; multiplexer/Tflush, authenticated
transport, stable subroot bind and guest Sys builtin wiring are separate work.

## Native multiplex/flush / Native multiplex/flush (runtime0.146)

[Connected-fd client API](../native/client/MULTIPLEX.md) adds a dedicated native stream owner, bounded
outstanding RPCs, unique/paired flush tags and cancellation/deadline fences.
Original acknowledgements survive cancellation races and flush failure. Final
owner drop does not join; explicit native shutdown can await fd retirement.
The same VFS provider works with this client; no guest execution/pause is used.


## Native terminal events / Native terminal events (runtime0.147)

[Automatic connection notifications](../native/client/EVENTS.md) now connect idle fd-owner EOF and
terminal failures to each mounted provider journal without another RPC or guest
execution. Native subscriptions retain journals independently; unmount does not
wait for callbacks. Shared clients keep independent mount subscriptions. Explicit
shutdown differs from network failure; normal final release is quiet. Heartbeat
and provider-side content/rights/load reports remain separate extensions.


## Native heartbeat / Native heartbeat (runtime0.148)

[Standard Styx heartbeat policy](../native/client/HEARTBEAT.md) optionally detects silent connections
using a reserved no-fid Tflush/Rflush exchange. Native state snapshots distinguish
send stalls, missed replies, recovery and terminal policy timeout. Each mounted
provider observes transitions automatically through its existing journal, without
guest execution or wire-format extensions. An admitted probe retains its tags and
captured deadlines through disable/reconfiguration. Pending reads remain independent.


## Deferred byte reads / Отложенные byte reads (runtime0.149)

[Original C libstyx deferred read API](../native/vfs/READ.md) retains ordinary Tread until a
native producer wakes its socket owner. Other clients and heartbeat requests
continue; flush/reset/disconnect/end safely retire pending requests. One-record
TCP fixtures preserve queued data on short buffers. Actual native client tests
combine pending reads, automatic heartbeat and explicit cancellation. Wire Styx
is unchanged; the public provider event format remains undecided.


## Provider event resource / Ресурс событий провайдера (runtime0.150)

[Native event-resource API and examples](../native/vfs/EVENTS.md) expose a journal as an ordinary
readonly VFS file with explicit native access filtering and host-selected encoding.
One read returns one record; readiness integrates with deferred Styx reads without
guest execution. Cached heads survive short buffers and recheck access at delivery.
Queues are bounded, overflow broadens invalidation, and finish drains before EOF.
No default public wire format/global path is installed; remote client decoding
and subscription discovery remain separate integration work.


## Remote native event feed / Удалённая native-подписка (runtime0.151)

[Configured remote event feeds](../native/vfs/FEED.md) attach a host-selected endpoint/decoder
to an ordinary mount. A native worker holds a cancellable long-lived read and
publishes into the mount journal without guest progress. Health and remote source
generations are independently rebased with atomic local append. Watch admission
keeps ordinary RPC capacity; provider destruction stops without waiting for Rflush
or decoder return. Discovery and a standard record codec remain separate work.


## Live mount event control / Управление подпиской mount (runtime0.152)

[Versioned native mount controls](../native/vfs/CONTROL.md) replace/detach a live mount event feed
without changing ordinary fids. Preparation precedes CAS commit and adopts decoder
state only on success. Clear/retirement can invalidate an admitted preparation.
Native predecessor fences preserve two-slot watch capacity through delayed Rflush
and rapid replacements. Cutover posts conservative invalidation; no guest progress,
pause, transport reconnect or event-codec discovery is required.


## Independent native subscriptions / Независимые native-подписки (runtime0.153)

[Bounded subscription factories](../native/vfs/SUBSCRIPTIONS.md) create separate event queues, caches
and readiness descriptors for independent subscribers under one explicit host policy.
Quota includes setup and retiring callbacks; close/free never joins a publisher.
Original C Styx TCP fixtures verify per-fid readiness, independent short/flush/reopen
behavior and two real native mounts receiving one publication independently.
Shared-inbox APIs remain available; wire encoding and endpoint discovery stay explicit.


## Single-file publication and leaf bind / Публикация файла и точечный bind (runtime0.154)

[Single-file mount/bind and examples](../native/vfs/SINGLE-FILE.md) support true file Styx attach roots,
direct/prepared publication and explicit missing leaves in populated directories.
Sys.bind, Vfsexport.mount and Vfsctl share file-stack ordering; directory reads
show graft names beside existing siblings. No host placeholders, tree freeze or
wire-format extension is required. Original Inferno changes are pinned byte-for-byte.


## Captured live roots / Захват живых корней (runtime0.155)

[Directory/file capture APIs and examples](../native/vfs/CAPTURE.md) anchor a selected remote
fid for Sys.bind, Vfsctl and Vfsexport.capture. Original-path replacement does
not redirect the bound root; directory membership, policy and rights stay live.
Captured origins retain source feeds and forward invalidations automatically.
Native cleanup never waits on the guest thread. No Styx wire extension is added.


## Native control cancellation / Отмена служебных RPC (runtime0.156)

[Native walk/open/stat cancellation](../native/client/CONTROL-CANCEL.md) adds explicit cancel tokens
with original-reply/Tflush fences. A long walk uses one logical token across
fragments; abandoned fid cleanup never delays its cancelled caller. Unknown
sent Topen state forbids open/data replay on that fid. Tstat output remains
untouched on failure. This is native client API integration, not guest kill wiring.


## Provider data cancellation / Отмена provider I/O (runtime0.157)

[FD-to-Styx data cancellation](../native/vfs/DATA-CANCEL.md) keeps an opt-in native operation
registered through admitted read/write, including prepared views and zero writes.
Guest cancelwait/killwait reaches Tflush without guest callbacks or debug pauses.
Acknowledged prefixes survive; readn never starts a fresh chunk after cancellation.
Legacy providers retain their boundary. SDK handle consumers must rebuild.
Guest open/directory/control cancellation remains separate integration.


## Cancellable provider open/metadata / Отмена open/metadata (runtime0.158)

[Control-operation scopes and API](../native/vfs/CONTROL-WAITS.md) extend guest cancelwait/killwait to
opt-in path/open, held-fid fstat and seek. Native Styx walk/stat/open/clunk chains
use fresh tokens under one source scope. Acknowledgements survive; cancelled
union/MAUTORWX lookup never probes lower providers. Callback tables and guest
Sys ABI stay unchanged. Directory enumeration/bind/capture remain separate.

## Native directory cancellation / Отмена native-каталогов (runtime0.159)

[Directory scopes and limits](../native/vfs/DIRECTORY-CANCEL.md) add cancellable
Styx enumeration and policy-checked prepared-view prefixes. Cancelled union
branches stop before lower providers; malformed records fail instead of EOF.
Dynamic namespace cursors do not advertise LIST yet, so admitted guest `dirread`
integration remains pending. No cooperative guest polling or debug pause is used.

## Guest directory cancellation / Отмена гостевого dirread (runtime0.160)

[Guest directory waits](../native/vfs/GUEST-DIRECTORY-WAITS.md) connect admitted
cancelwait/killwait to eligible provider/view/union enumeration. Live route guards
reject a late legacy bind before its callback; reopen refreshes eligibility.
Acknowledged batches and checked prefixes survive nested views. Native scopes
retire before managed reentry, while the FD FIFO remains held through protected
batch publication. No cooperative guest polling, debug pause or global stop.

## Capture/bind cancellation / Отмена захвата и bind (runtime0.161)

[Acquisition scopes and commit rules](../native/vfs/ACQUIRE-CANCEL.md) cover eligible
Vfsexport capture/info/mount, Sys.bind and Vfsctl.bind. The native CAPTURE promise
requires PATH; stable aliases can avoid fresh callbacks. Cancelled preparation
releases staged roots and preserves the prior target/revision. The final check
is under the namespace mutex; successful commits and acknowledged metadata win
later cancellation. Mixed/native-host routes keep their legacy admission boundary.

## Detached close shutdown / Завершение native close (runtime0.162)

[Close cancellation and ownership](../native/vfs/CLOSE-CANCEL.md) preserve Inferno
FD reference-release semantics. The descriptor/gate retires before backend I/O;
there is no new guest close syscall. Eligible detached callbacks receive a native
service source, requested outside the queue mutex before shutdown join. Dynamic
close queries inspect actual owned streams; legacy callbacks keep their previous
boundary. The native handle layout grows, so SDK consumers must rebuild.

## Layer inspection and moves / Просмотр слоёв и move (runtime0.163)

[Inspection cancellation and transaction rules](../native/vfs/INSPECTION-CANCEL.md)
cover `Vfsctl.layer/layers` metadata/rwx probes and eligible layer moves. Cancelled
inspection returns no partial card/list and cannot trigger a stale retry. Moves
preserve the stack before commit and preserve success after commit. No guest
polling or debugger pause is required. Provider/union cwd remains separate work.

Отмена охватывает просмотр metadata/прав и захват слоёв при move. До commit стек
не меняется; после commit возвращается успех. Проверены реальные interpreter/JIT,
включая kill/cancel, конфликты revision и освобождение native ресурсов.


## Retained provider cwd / Provider cwd (runtime0.164)

[Provider cwd ownership, cancellation and limits](../native/vfs/PROVIDER-CWD.md)
adds single-provider `Sys.chdir`, sticky relative resolution, copied cwd/import
references and automatic cwd-provider events after source unmount. Eligible native
acquisition/commit waits support cancelwait/killwait without guest cooperation.
Union cwd, provider-root NEWNS and provider module byte loading remain unsupported.

Одиночный provider cwd сохраняется после covering bind/unmount и при FORKNS.
Подписка `/dev/sysevents` удерживается автоматически до ухода из этого cwd.

## Pre-init launch environment / Окружение до init (runtime0.165)

[Launch preparation and source identities](LAUNCH-ENVIRONMENT.md) adds a native
SDK for isolated terminal-first root unions, copied `Vfsctl.origin` metadata,
per-file reorder provenance and a persistent installation-ID provisioner.
This is environment preparation; network launch, FD/terminal proxies and remote
module execution are still separate work. No local provider-image loader is added.

## Launch request lifecycle / Запрос запуска (runtime0.166)

[Launch tickets and one-use handoff](LAUNCH-TICKETS.md) adds separate requester
status/cancel and provider prepare/take authority, copied startup bytes, native
cancellation forwarding and source change notices. Preparation and handoff are
atomic; transferred environments outlive both capabilities. Network launch,
remote module interfaces and FD/FlashVM terminal proxies remain separate work.

## Bounded launch service / Ограниченная очередь запуска (runtime0.167)

[Native admission queue and lifetime](LAUNCH-SERVICE.md) adds owner/submit-only
endpoint/review capabilities, bounded reservations, FIFO review, native readiness
and close of unfinished requests. Quota spans active reviews and capability
retirement. The interpreter/JIT pre-init fixture uses the complete native service
handoff; network launch and FD/FlashVM terminal proxies remain separate work.

## FlashVM channel handoff / Передача каналов FlashVM (runtime0.168)

[Channel capability and transport boundary](LAUNCH-TERMINAL.md) carries the existing
FlashVM control connection through native launch admission and one-use handoff.
One duplex endpoint or a receive/send pair and live additional bulk channels use
ordinary provider byte I/O, independent of the launch union's ordering. Existing
FlashVM S-record codecs remain responsible for framing. Typed init integration,
authenticated network capability transfer and provider execution remain pending.

## Typed terminal entry / Типизированный terminal init (runtime0.169)

[Terminal Session and capability FD opening](TERMINAL-INIT.md) adds generic
`Terminalcmd.init(session, args)`, the pure Limbo Terminal helper and direct
`Vfsexport.open(root, relative, mode)`. Actual interpreter/JIT applications use
duplex or paired FlashVM streams and live extra channels after source unmount.
Native mode conversion uses existing Inferno provider modes without truncation.
Network launch and automatic host handoff import remain separate integration.

[Vfsexport.recordpipe](RECORD-PIPE.md) exposes virtual send and receive
files for complete S-records with delivery receipts on the same fid.
[Описание на русском](RECORD-PIPE.ru.md).

## Native handoff adoption / Принятие handoff до запуска (runtime0.170)

[Launch import, constructor ownership and Terminal.current](LAUNCH-IMPORT.md)
adopts the prepared namespace and FlashVM channel grant before process publication.
Children inherit independent native channel pins; typed application init uses
the current Session without channel mount/capture. Constructor refusals preserve
uncommitted handoffs and release temporary frames; failures after adoption retire
consumed owners. Authenticated network admission remains separate work.

## Provider-first code / Приоритет кода провайдера (runtime0.171)

[Code/data purpose lookup](CODE-LOOKUP.md) gives Dis loads and their dependencies
provider-first visible union candidates while ordinary data keeps its existing
stack order. Native intent classes also describe `.m`, future native modules and
initial/nested SWF without fixing new wire tags or module formats.
[FlashVM independent/DisVM-managed I/O and selective input](FLASHVM-IO-MODES.md)
records the accepted integration model; the [native SDK](../native/movie/README.md) now supplies actual Styx/S-record acquisition.


## Automatic movie grant / Автоматический movie grant (runtime0.172)

[Terminal.Session.movie and pre-init scope](TERMINAL-MOVIES.md) automatically prepare
one code/data endpoint for a terminal-bearing launch. Children and namespace
replacement receive scoped services; ordinary startup remains without the grant.
Matched Limbo interfaces expose the existing S-record service through ordinary
Sys FDs, without an application-specific loader or guest monitoring loop.


## Endpoint announcements / Объявления endpoint (runtime0.173)

[Native source, ordinary Twalk and generic terminal receiver](TERMINAL-ANNOUNCEMENTS.md)
connect the automatic movie grant to an already authorized Styx directory. READY
follows resident preparation; namespace replacement advances generation and process
retirement closes admission. The receiver rejects stale or interrupted acquisitions
without native fallback. Native push requires no guest polling or suspension.
