# План завершения FlashVM / FlashVM completion roadmap

The [SWF 1–8 checklist](SWF8_ROADMAP.md) tracks the established player coverage.
The [compatibility register](COMPATIBILITY_STATUS.md#v01960) records the
v0.1960 checkpoint for explicit Microphone capture and timed PCM publication alongside video.

[Список SWF 1–8](SWF8_ROADMAP.ru.md) описывает текущее покрытие плеера.
В [реестре совместимости](COMPATIBILITY_STATUS.md#v01960) отмечена
версия v0.1960 с явным захватом Microphone и публикацией PCM одновременно с видео.

## v0.3189 · Native FRE status wakes / Нативные сигналы статусов FRE

[R55](FVM_FRE_EXTENSION_STATUS_NOTIFY.md): install a host-native wake on a
live extension and read its aggregate [pending count](FVM_FRE_EXTENSION_STATUS_PENDING.md).
The status registry serializes registration, successful posts, consumption
and withdrawal; queue limits and individual FIFO order stay unchanged.
A host can wake its native wait and service manual or AIR guest contexts
without periodic discovery polling. The stock player is not wired to
this opt-in API yet. Linux x64, CMake 3.10.3: native FRE status producer and
the AIR SWF 44/50/51 fixture passed, including interpreter and JIT, pending
counts, pause, listener errors, disposal and concurrent token retirement.

[R55](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md): сигнал хоста живого расширения
и общий [счётчик статусов](FVM_FRE_EXTENSION_STATUS_PENDING.ru.md). Реестр
синхронизирует установку, отправку, извлечение и отзыв; прежние пределы
очередей и порядок FIFO сохраняются. Хост может разбудить нативное ожидание
и обслужить ручные либо AS3-экземпляры без периодического обнаружения
событий. Штатный плеер к этому API пока не подключён. Linux x64, CMake
3.10.3: тест отправителя FRE и AIR SWF 44/50/51 прошли в интерпретаторе
и JIT; счётчики, пауза, исключения слушателей, удаление экземпляра и
параллельный отзыв токена проверены.

## v0.3188 · Automatic snapshot disposal / Удаление автоматических снимков

[GC](GC_BACKGROUND.md#automatic-snapshot-disposal-03188): enqueue canceled
drafts and completed or rejected trace metadata on the native tracing lane
without allocating a new queue item. Exact automatic all-live results carry
a worker-prepared retirement receipt; no object or string is detached by
discarding a replacement draft. Owner-side deletion remains possible before
native lanes exist. Raw capture, candidate-local tracing and live-edge
validation of stale automatic results remain open. Linux x64, CMake 3.10.3:
the explicit-retirement regression observes physical graph deletion on the
worker and verifies that a canceled replacement does not free its borrowed
candidate. Automatic GC, exact GC, AVM2 GC hint and local FRE context, method
and status tests passed; the independent AVM2 timer fixture was skipped.

[GC](GC_BACKGROUND.ru.md#удаление-автоматических-снимков-03188): отменённые
черновики, готовые и отклонённые снимки передаются потоку обхода без нового
элемента очереди. Точный автоматический результат без мусора получает
подготовленный пакет освобождения метаданных. Отмена черновика замены
не удаляет заимствованные объекты и строки. До запуска потоков остаётся
возможность удаления черновика у владельца. Копирование сырых ссылок,
локальный обход кандидатов и проверка устаревших автоматических снимков
ещё открыты. Linux x64, CMake 3.10.3: регрессия ручного освобождения
наблюдает физическое удаление графа потоком GC и сохранение объекта при
отмене черновика замены. Автоматический и точный GC, подсказка GC AVM2,
контексты, методы и статусы FRE проверены; независимый тест таймеров AVM2
пропущен.

## v0.3187 · Manual callback remarks / Ручная перемаркировка

[GC](GC_BACKGROUND.md#manual-callback-remarks-03187) submits all explicit
initial and post-callback traces to the native worker. Weak/sampler/debugger
and arbitrary callback cases apply certified marks, not a DFS on the owner.
A finalizer remark roots newborns; a resource release remark also preserves
previous marks. Original string marks follow the same reset/union contract.
Callback execution and owner bookkeeping/compaction remain owner-affine.
Trace failure aborts final sweep; already executed callbacks are not rolled
back. Consumed snapshots are linked to the retirement batch without further
allocation. Linux x64, CMake 3.10.3: 77 targeted headless GC/timer/native x64,
FRE and native model tests passed, one AVM2 timer fixture skipped. The
additional BitmapData FRE test passed in interpreter and JIT under the
AGG player profile. The generated high woman (109,728 triangles, 17 bones)
alternated GLB/glTF eight times, collected three temporary objects each time,
retained 114 objects and returned traced string counts/bytes to baseline.
This is native import, not interactive IDE or physical GPU measurement.

[GC](GC_BACKGROUND.ru.md#ручная-перемаркировка-после-колбэков-03187) передаёт
в нативный поток все ручные начальные и повторные обходы. При слабых
ссылках, сэмплере, отладчике и произвольных колбэках владелец применяет
точные метки без DFS живого графа. После финализатора сохраняются новые
объекты, после нативного освобождения также прежние метки. Метки исходных
строк сбрасываются или объединяются по прежнему контракту. Колбэки, учёт
и уплотнение таблиц остаются у владельца. Отказ обхода не запускает
итоговый sweep; исполненные колбэки не откатываются. Пакет освобождения
получает использованные снимки без дополнительных выделений.
Linux x64, CMake 3.10.3: 77 проверок GC, таймеров, x64, FRE и нативных
моделей в профиле без графики прошли, один тест таймеров AVM2 пропущен.
Дополнительный тест FRE BitmapData прошёл в интерпретаторе и JIT с AGG.
Сгенерированная woman-high (109 728 треугольников, 17 костей) восемь раз
чередовала GLB/glTF, два движения; каждый раз три временных объекта
освобождались, 114 оставались, счётчик и байты трассируемых строк
возвращались к исходным. Это нативный импорт, не замер IDE или GPU.

## v0.3186 · Manual snapshot trace / Ручной обход снимка

[GC](GC_BACKGROUND.md#manual-snapshot-trace-03186) submits a complete explicit
snapshot to the native tracing lane and waits on its own condition. Wide
unversioned rows are copied rather than omitted. Eligible exact results
install worker-built object/string tables without owner marking, including
with automatic mode suspended; the separate retirement lane acknowledges
physical frees. Arbitrary callbacks, weak observers, sampler and debugger
bookkeeping retain owner-side validation. Allocation failure before
acceptance does not change the live heap. Linux x64, CMake 3.10.3: 61
targeted GC, timer and native nested x64 tests passed; the independent
AVM2 timer fixture was skipped. [Regression](../tests/gc_explicit_retirement.cpp)
covers wide rows, cyclic garbage, interior strings, sparse identities,
and owner/worker separation. A contention-sensitive safe-point test now
waits for submission rather than assuming a first-attempt try-lock succeeds.

[GC](GC_BACKGROUND.ru.md#ручной-обход-снимка-03186) передаёт полный ручной
снимок в нативный поток трассировки и ждёт сигнал по условной переменной.
Широкие неверсионированные записи копируются полностью. Допустимый точный
результат устанавливает подготовленные потоком таблицы объектов и строк
без маркировки владельцем, включая приостановленный режим автоматики;
отдельный поток освобождения подтверждает фактическое удаление. Колбэки,
слабые наблюдатели, сэмплер и отладчик сохраняют проверку владельцем. Отказ
выделения до приёмки не меняет живую кучу. Linux x64, CMake 3.10.3:
61 проверка GC, таймеров и вложенных вызовов x64 прошла; независимый
тест таймера AVM2 пропущен. [Регрессия](../tests/gc_explicit_retirement.cpp)
проверяет широкие записи, циклы, внутренний адрес строки, разреженные
идентификаторы и разделение потоков. Тест безопасной точки учитывает
возможный отказ первой неблокирующей попытки отправки.

## v0.3184 · Penguin and repeated rig import / Пингвин и повторный импорт

[Models](../../ide/as3/models/README.md#penguin-03184) add an original upright
emperor penguin in its own directory: a single connected closed mesh,
10,708 vertices, 21,412 triangles, 16 bones, alternating waddle and articulated
dive. Both two-second loops are exported as BVH, SMD, AMC, MD5Anim, IQE and
text X; GLB and embedded glTF include two clips (linear and cubic).
The viewer harness uses the central model registry rather than a duplicated
sample/clip list. All high-resolution catalog tests passed, including
cross-format motion and topology of the existing models. A full offline
regeneration with --high and the layout/migration check passed (367 files).
After the concurrent x64 change, all 49 GC/timer/register CTests and the
OCCT CAD module regression passed. With ModelIO
enabled the native importer [reload test](../tests/model_preview_generated.inc)
alternated GLB/glTF eight times, loaded both animation tables on each pass
and collected temporary results: three objects reclaimed per round, 114
remaining, string counts/bytes stable. Default native preview fixture passed.
The full production AS3 desktop compiles with DisVM. Interactive dialog and
physical GPU tests are not implied by native import or source compilation.

[Модели](../../ide/as3/models/README.ru.md#пингвин-03184): собственная папка
авторского императорского пингвина, одна связная замкнутая сетка, 10 708
вершин, 21 412 треугольников, 16 костей, чередующаяся ходьба и подвижный
нырок. Два двухсекундных цикла в BVH, SMD, AMC, MD5Anim, IQE и текстовом X;
GLB и glTF со встроенными данными содержат линейное и кубическое движения.
Проверяющий сценарий просмотрщика использует общий реестр имён и клипов.
Прошли все проверки каталога с высокой детализацией, включая прежние
сетки и соответствие движений в разных форматах. Полная автономная
генерация с --high и проверка раскладки/миграции прошли (367 файлов).
После параллельного изменения x64 прошли 49 тестов GC/таймеров/регистров
и регрессия CAD с OCCT. При включённом ModelIO
[нативная регрессия](../tests/model_preview_generated.inc) восемь раз
чередовала GLB/glTF, читала обе таблицы движения и освобождала временные
результаты: три объекта за цикл, 114 оставались, счётчик и байты строк
возвращались к исходным. Штатный нативный тест просмотра прошёл. Полный
производственный AS3-проект IDE компилируется DisVM. Это не проверка
интерактивного диалога или физической видеокарты.

## v0.3183 · Manual GC retirement / Ручное освобождение GC

[GC](GC_BACKGROUND.md#manual-retirement-03183) submits detached objects,
traced strings and audited native payloads from forced collections to the
same native retirement queue used by automatic GC. Explicit requests wait
on their own condition receipt (also while automatic mode is suspended),
not on a polling loop or global runtime quiescence. Mixed batches reserve
payload slots before detachment and no longer fall back to owner-side
audited resource releases on allocation failure. Arbitrary callbacks and
live-heap marking/remark remain on the owner; teardown of live objects is
unchanged. Linux x64, CMake 3.10.3: all 47 targeted GC and timer CTests
passed, including [physical deallocation thread observation](../tests/gc_explicit_retirement.cpp),
userdata/resurrection, nested native roots, allocation failures and JIT
timers. Exact full marking on the worker, candidate-local processing and
legacy reference barriers remain open.

[GC](GC_BACKGROUND.ru.md#ручное-освобождение-03183) передаёт отсоединённые
объекты, трассируемые строки и проверенные нативные ресурсы ручной сборки
в ту же очередь нативного освобождения. Явный вызов ждёт своё завершение
по условной переменной, включая приостановленный режим, без опроса и
ожидания глобального простоя. Для смешанных пакетов места резервируются
до отсоединения; при отказе выделения нет резервного освобождения
проверенного ресурса у владельца. Произвольные колбэки, маркировка и
перемаркировка живой кучи остаются у владельца; уничтожение живых
объектов при закрытии не менялось. Linux x64, CMake 3.10.3: прошли все
47 целевых тестов GC и таймеров, включая [проверку потока фактического
освобождения](../tests/gc_explicit_retirement.cpp), userdata, воскрешение,
вложенные корни, нехватку памяти и JIT-таймеры. Полная маркировка во
вспомогательном потоке, локальная обработка кандидатов и оставшиеся барьеры
открыты.

## v0.3181 · Straight rail width / Ширина по прямым направляющим

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.md) guide-contact mode 2 uses exact
corresponding ruled edges between a profile and its scaled translated copy.
One planar section at the spine start, two single straight edges, common
normal end planes, positive codirectional radial offsets and zero placement
flags are required; the kernel automatic guide law is not used because it
discards other profiles and relies on successful implicit intersections.
CMake 3.10.3, bundled OCCT 7.6.3, Linux x64: both VM modes passed square
expansion/contraction (volume 140/3), circular frustum (35*pi/3), open shell,
OBJ end extents, both length flags and rejection cases. General curved rail
width, multiple support faces and STEP-to-BRep remain open.

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.ru.md), режим контакта 2:
линейчатая геометрия по соответствующим рёбрам профиля и его
масштабированной перенесённой копии. Требуются одно плоское сечение в
начале, два одиночных прямых ребра, нормальные торцевые плоскости,
положительные сонаправленные смещения и нулевые флаги размещения.
Автоматический закон OCCT не используется: он сбрасывает предыдущие
сечения и зависит от успешного неявного пересечения. CMake 3.10.3, OCCT
7.6.3, Linux x64: в обоих режимах прошли расширение/сужение квадрата
(140/3), круглый усечённый конус (35*pi/3), открытая оболочка, габариты
OBJ, два флага сопоставления и недопустимые входы. Кривые направляющие
ширины, многоопорный репер и STEP-to-BRep открыты.

## v0.3180 · Debugger frame readiness / Готовность кадра отладчика

[DisVM](../../disVM/runtime/debugger/debug-events.md) replaces the four
25 ms read/reply attempts with one monotonic 100 ms deadline for each
active socket command or pipe/socket reply. Native readiness and the
shutdown FD drive the wait; idle transports keep their indefinite waits.
The real pipe test checks 16 distinct reads, blocked output and shutdown.
CMake 3.10.3: four of five focused CTests passed (native I/O deadline,
remote reload, local debugger interpreter and JIT). The remote reload test
runs both execution modes; the local tests use the linked compiler,
source stops, stack, edits, stepping, isolated tasks and clean shutdown.
The live Unix socket regression is registered but skipped on this host
because socket creation is forbidden. Scoped native revision and cancellation
test also passed independently.

[DisVM](../../disVM/runtime/debugger/debug-events.ru.md) заменяет четыре
попытки по 25 мс единым сроком 100 мс для активной команды сокета или
ответа сокета/канала. Ожидание по готовности и дескриптору остановки, в
простое — прежнее бессрочное ожидание. Тест настоящих каналов проверяет
16 отдельных чтений, заблокированную запись и остановку. CMake 3.10.3:
четыре из пяти целевых CTest прошли (срок, удалённая перезагрузка,
локальный отладчик в обоих режимах). Перезагрузка проверена в обоих
режимах, локальные тесты используют встроенный компилятор, точки,
стек, правку, шаги, изолированные задачи и завершение. Проверка реального
Unix-сокета зарегистрирована, но пропущена из-за запрета создания сокета
на стенде. Независимый тест ревизий и отмены нативного локального отладчика также прошёл.

## v0.3179 · Scheduled and native roots / Корни таймеров и нативных регистраций

[GC](GC_BACKGROUND.md) records actual retirement of registration captures,
cached native wrappers, revoked leases and cancelled scheduled roots.
Active one-shots/self-cancelled timers record loss at callback exit even
after nested collection; continuing intervals do not charge snapshot loss.
Linux x64 CMake 3.10.3: 10 runtime CTests passed (native captures and leases,
loss debt, JIT timers, allocation/budget, graph, reentry, delay and worker
cancellation); one AVM2 timer fixture skipped for lack of external SWF
compiler. Native compiler also cannot yet build that fixture. Exact root
loss alone wakes one background pass in the native regression, after which
128 clean turns produce no collection. Explicit full collection and parts
of validation/capture still run on the owner.

[GC](GC_BACKGROUND.ru.md) учитывает реальные потери захватов регистраций,
кэшированных нативных обёрток, корней отозванных аренд и отменённых таймеров.
Однократный или отменивший себя таймер учитывает потерю после колбэка даже
после вложенной сборки; постоянный интервал не начисляет долг за снимок.
Linux x64, CMake 3.10.3: 10 тестов CTest прошли, один тест AVM2-таймера
пропущен из-за отсутствия внешнего SWF-компилятора. Собственный компилятор
пока также не собирает этот тест. В регрессии потеря корней без новых
выделений вызвала один фоновый проход, 128 чистых итераций — ни одного.
Явная полная сборка и часть проверки/захвата ещё работают у владельца.

## v0.3178 · Guide and surface frames / Реперы направляющей и опоры

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.md) now supports a second guide
wire with relative-length/normal-plane correspondence and optional contact,
and a frame based on one existing support face. [CAD.edgePath](CAD_CADEDGEPATH.md)
retains the underlying topological edge and surface representation. The
support must share the nondegenerate spine edges; no hidden projection.
Linux x64, CMake 3.10.3, bundled OCCT 7.6.3: both VM modes passed straight
and tapered guided sweeps, circular-section contact, a planar support and a
torus along the circular edge of a cylindrical face (volume 1.5*pi*pi),
mesh export and malformed/foreign arguments. The square contact profile's
initial volume was 19.86538445 instead of 20; contact accuracy for arbitrary
profiles is not certified. Guide-as-boundary width variation, multi-face
support and STEP-to-BRep remain open.

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.ru.md): вторая направляющая с
сопоставлением по доле длины или нормальной плоскости, необязательный
контакт и репер по одной исходной грани. [CAD.edgePath](CAD_CADEDGEPATH.ru.md)
сохраняет точное ребро и его представление на поверхности. Нужны общие
невырожденные рёбра, без скрытой проекции. Linux x64, CMake 3.10.3, OCCT 7.6.3:
в обоих режимах ВМ прошли прямой и переменный проход по направляющей,
контакт круглого сечения, плоская опора, тор по окружности цилиндрической
грани (объём 1,5*pi*pi), экспорт сетки и неверные аргументы. В первоначальной
пробе контакта квадратного сечения получен объём 19,86538445 вместо 20;
точность для произвольных профилей не сертифицирована. Изменение ширины по
границе-направляющей, многоопорная протяжка и преобразование STEP в BRep открыты.

## v0.3176 · Model families / Раскладка по моделям

The [sample layout](../../ide/as3/models/README.md#layout-by-model) keeps
meshes, all motion formats and relative materials together by subject.
All woman resolutions share one directory. The Motion dialog starts beside
its loaded model, independently of the last selected motion. The installer
migrates only known flat sample names: remove identical copies, move missing
ones and preserve conflicting originals in `previous/`. Generator sources
remain in the installed source tree, not the viewer's model directory.
Linux x64 with CMake 3.10.3: 350 generated/reference files in 24 directories,
19 GLB rigs and their two clips independently decoded, layout/migration and
real nested OBJ/STL/SMD VFS tests passed (Dis interpreter and JIT). The native
AS3 compiler built the desktop and rig movies; paired GUI playback and
physical GPU throughput were not measured in this checkpoint.

[Раскладка примеров](../../ide/as3/models/README.ru.md): сетки, все форматы
движений и относительные материалы рядом; все варианты девушки в одной папке.
«Движение…» открывается в папке загруженной модели независимо от последнего
клипа. Миграция только известных плоских имён: удаление одинаковых копий,
перенос отсутствующих файлов, сохранение отличающихся в `previous/`.
Генераторы и сырые данные остаются в исходниках. Linux x64, CMake 3.10.3:
350 файлов в 24 каталогах, независимо прочитаны 19 GLB-скелетов и по два
клипа, пройдены проверки раскладки, миграции и вложенных OBJ/STL/SMD через
VFS (интерпретатор Dis и JIT). Нативный компилятор AS3 собрал IDE и тестовый
SWF скелетов; парный оконный прогон и скорость физического GPU не измерялись.

## v0.3175 · Bulk owner-table loss / Потеря ссылок при массовой очистке

Account for real ownership loss at bulk clear and prepared replacement of
Array base slots, StyleSheet, remote SharedObject, game-controller identities,
retained drawing paths/data and RTMP responders. A possible loss is charged
only from the owner transaction: not from retirement, not from a timer.
The new [test](../tests/gc_loss_debt.cpp) checks mixed object/string/numeric
slots, same-buffer interior views, unchanged swaps, suspension, one quiet
worker submission and subsequent clean turns.

Учёт реальных возможных потерь при массовой очистке и подготовленной
замене слотов базы Array, StyleSheet, удалённого SharedObject, идентичностей
игровых контроллеров, контуров и данных рисования, ответчиков RTMP.
Только транзакция владельца; не поток освобождения и не таймер.
[Проверка](../tests/gc_loss_debt.cpp) охватывает смешанные ячейки,
срезы строк, неизменённые ссылки, приостановку, единственную фоновую
заявку в простое и последующие чистые такты.

## v0.3174 · Multi-section spine sweeps / Протяжка сечений по траектории

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.md) adds up to 16 wire sections,
solid or shell, corrected/Frenet/discrete frames, fixed binormal and parallel
sections with explicit frame axes. The existing independent CAD object
publishes validated shapes; no VM intrinsic or new ABI. With the bundled
OCCT 7.6.3, CMake 3.10.3, Linux x64 and a functional -O0 kernel build,
the native module test passes in interpreter and JIT: tapered solid 140/3,
five frames at volume 20, curved varying-section solid 60.691941, open
shell, OBJ export, invalid flags/directions/handles and independent opens.

[CAD.sweepSections](CAD_CADSWEEPSECTIONS.ru.md): до 16 сечений по одной
траектории, тело или оболочка, исправленный/обычный репер Френе, дискретный,
постоянная бинормаль и параллельные сечения с явными осями репера.
Существующий независимый объект CAD, без встроенной функции ВМ или нового ABI.
Включённый OCCT 7.6.3, CMake 3.10.3, Linux x64 и функциональная сборка ядра
с -O0: пройдены интерпретатор и JIT; объём перехода 140/3, пять реперов
с объёмом 20, криволинейное тело 60,691941, открытая оболочка, OBJ,
отказ для недопустимых флагов/направлений/handle и независимые открытия.

## v0.3173 · Original Bactrian camel / Авторский двугорбый верблюд

[Procedural asset and two clips](../../ide/as3/models/README.md#03173--bactrian-camel):
20,580 triangles, 22 joints, connected closed surface, lateral walk and
articulated kneel; loop seam and all seven motion representations checked
from locally generated files. ModelIO independently decodes both real GLB
clips (49 keys, 2 seconds) and the skin. No binary model files committed.

[Процедурная модель и два клипа](../../ide/as3/models/README.ru.md):
20 580 треугольников, 22 кости, замкнутая связная поверхность, иноходь
и опускание на колени; проверены стык циклов и семь форматов движения
на локально созданных файлах. ModelIO независимо читает оба клипа GLB
(49 ключей, 2 секунды) и сетку. Бинарные модели в Git не добавлены.

## v0.3171 · Local debugger event waits / Ожидание событий локального отладчика

In-process Dis debugger returns ready revisions and one-shot checks without
allocating a cancellation subscription. Outstanding waits remain cancellable
and block without a periodic timer. Validate private event keys at the
native boundary. A standalone CMake 3.10 native test covers independent
readers, notification races, cancellation, close and shutdown without a
managed heap.

Внутрипроцессный отладчик Dis возвращает готовые ревизии и однократные
проверки без выделения подписки отмены. Ожидающие вызовы отменяемы и блокируются
без периодического таймера. На нативной границе проверяются ключи областей.
Самостоятельный тест CMake 3.10 проверяет независимых читателей, гонки событий,
отмену, закрытие и остановку без управляемой кучи.

[Events](../../disVM/runtime/debugger/debug-events.md) ·
[События](../../disVM/runtime/debugger/debug-events.ru.md).

## v0.3170 · Traced string reference loss / Потеря ссылок на строки

Checked property and operand/root retirement detects loss of traced owned
strings, including interior views. Exact-start hash entries carry a balanced
address-range index without a second node allocation. Reordering, replacing
with the same allocation and removing a foreign string do not create debt.
The existing tracing and retirement workers remain responsible for finding
unreachable buffers and releasing their storage. Dense retirement preserves
constant-time loss accounting across string mode changes. The independent
candidate collector and unchecked native stores remain open.

Снятие проверяемых свойств, операндов и корней учитывает потерю принадлежащих
контексту трассируемых строк, включая срезы. Записи хеша начал содержат
сбалансированный индекс диапазонов без второго выделения узла. Перестановка,
замена срезом того же буфера и снятие внешней строки не создают долг.
Недостижимые буферы находит существующий фоновый поток GC, освобождает поток
утилизации. Снятие плотных корней учитывается за постоянное время и после
смены режима строк. Независимая обработка кандидатов и сырые записи
нативного кода остаются открытыми.

[GC](GC_BACKGROUND.md) · [GC RU](GC_BACKGROUND.ru.md) ·
[Regression](../tests/gc_string_loss.cpp).

## v0.3167 · Articulated giraffe / Многозвенный жираф

New original procedural giraffe: 24,520 triangles, 23 joints, one closed
connected surface, four neck links, independent ears, legs and tail.
Two looping two-second animations (pace/walk and articulated bow) are
available in GLB/glTF (linear and cubic keys), X, IQE, AMC, BVH, SMD and
MD5Anim. The source rig verifier checks the neck hierarchy, pacing,
surface topology, sample consistency and loop seam. The new optional
ModelIO file-rig check decodes actual generated GLBs, including 18 rigs
and both clips of woman-high with 109,728 triangles. No generated binary
assets are committed. Full physical GPU playback is not measured.

Новый авторский процедурный жираф: 24 520 треугольников, 23 кости,
одна замкнутая связная поверхность, четыре звена шеи, независимые уши,
ноги и хвост. Два двухсекундных циклических движения (иноходь walk и
поклон bow) доступны в GLB/glTF (линейные и кубические ключи), X, IQE,
AMC, BVH, SMD и MD5Anim. Проверяются иерархия шеи, походка, топология,
соответствие отсчётов и стык цикла. Новый необязательный тест ModelIO
читает реальные сгенерированные GLB: проверены 18 ригов и оба клипа
woman-high с 109 728 треугольниками. Бинарные ресурсы не коммитятся.
Скорость воспроизведения на физическом GPU не измерялась.

[Models](../../ide/as3/models/README.md) · [Модели](../../ide/as3/models/README.ru.md) ·
[Native decoder check](../../common/modelio/tests/gltf_file_rig.c).

## v0.3166 · Independent attached scene events / Независимые события сцены

The attached AS2 preview subscribes to a dedicated event fid
`.debug-movie-events` (Qid 7), with one-byte coalescing notifications.
A native worker reads without a routine RPC deadline and flushes/clunks its
fid on cancellation. Completed captures, scene commands and lifecycle
changes update only the preview revision; ordinary Watch subscribers are
not awakened by frame notifications. The IDE no longer polls the attached
scene on a timer and coalesces new events during snapshot reads. The
native control-stream test exercises independent cursors, quiet waits
beyond the ordinary deadline and cancellation on actual connected sockets.
A real DisVM native mount additionally passed upload, pause, independent
preview cancellation/reopen and step publications in interpreter/socketpair
and JIT/TCP. The paired AS2 presentation compiled; complete visual IDE
interaction acceptance remains separate.

Подключённый предпросмотр AS2 подписывается на выделенный fid событий
`.debug-movie-events` (Qid 7) с объединяемыми однобайтовыми уведомлениями.
Нативная задача читает без обычного срока RPC и отменяет/закрывает свой fid.
Готовые снимки, команды сцены и смена состояния обновляют ревизию
просмотра; кадры не будят обычный Watch. IDE больше не опрашивает
подключённую сцену по таймеру, новые события во время чтения объединяются.
Нативный тест проверяет независимые курсоры, ожидание дольше обычного
срока и отмену на реальных сокетах. Реальная нативная VFS DisVM также
прошла загрузку, паузу, независимую отмену/повторное открытие и шаги
в интерпретаторе/socketpair и JIT/TCP. AS2-представление IDE собрано;
полная визуальная проверка взаимодействий IDE остаётся отдельной.

[Protocol](STYX_RPC_DEBUG.md) · [Протокол](STYX_RPC_DEBUG.ru.md) ·
[AS2 event read](STYX_RPC_FILE_READEVENT.md) · [Regression](../../lib/styxrpc/tests/control_events.c).

## v0.3164 · AVM1 operand and frame retirement / Снятие корней AVM1

Both execution engines record possible object-reference loss when operands are
removed or replaced and when their private register/operand arrays retire.
Nested blocks borrow the surrounding activation, swaps preserve references,
and the persistent bank is not retired. The owner only examines the actual
removed slots; no collection is launched directly by these stores. The raw
arrays still require a local scan on exit; arbitrary native writes, text-only
loss and independent candidate validation remain open.

Оба движка учитывают возможную потерю объектных ссылок при снятии или замене
операндов и завершении частных массивов регистров/операндов. Вложенные блоки
заимствуют активацию, обмен не теряет ссылки, постоянный банк не снимается.
Владелец проверяет только фактически снятые ячейки, а запись не вызывает
сборку. Сырые массивы ещё требуют локального обхода при выходе; произвольные
нативные записи, потеря только строк и независимая проверка кандидатов открыты.

[GC / Сборка](GC_BACKGROUND.ru.md) · [Regression](../tests/gc_root_loss.cpp)

## v0.3162 · AVM1 register overwrite / Перезапись регистров AVM1

Persistent AVM1 register writes (including adopted strings), interpreter
StoreRegister and catch-register writes, Function2 preloads/parameter aliases
and native JIT stores now share an owner-only possible-object-loss barrier.
Rewriting the same reference or a scalar adds no debt. A real AVM1 block
regression verifies the exact overwrite count with actual interpreter and
native entries, in addition to the persistent register service. Discarding
raw AVM1 operand/local banks at frame exit and writes by arbitrary external
native callbacks still require accounting; the barrier is not a new
concurrent candidate collector.

The repeated viewer GC threshold additionally passed three JIT reloads of
woman-high (109728 triangles, 27691211 SMD bytes) with an independent X wave
clip. After full collections the playback checkpoints retained 13188–13201
managed objects and 27728027–27728082 managed string bytes. Load times were
22432/23630/10160 ms; 24/20/16 changed viewport samples over approximately two
seconds each. CPU/dummy-SDL observations, not physical GPU throughput.

Записи постоянных регистров AVM1 (включая принятие строк), StoreRegister и
регистры обработчиков исключений интерпретатора, предзагрузка и параметры
Function2 и записи машинного JIT используют общий барьер возможной потери
объектной ссылки у владельца. Повтор ссылки и запись скаляра не добавляют
долг. Тест исполняет настоящий AVM1-блок в интерпретаторе и машинном коде,
проверяя точное число перезаписей, и отдельно сервис постоянных регистров.
Снятие сырых корней операндов/регистров при выходе из AVM1-кадра и произвольные
записи внешнего нативного callback ещё требуют учёта; это не реализация
нового параллельного сборщика кандидатов.

Парная проверка также выдержала три последовательные загрузки woman-high
(109728 треугольников, SMD 27691211 байт) в JIT с независимым клипом X wave.
После полных проходов осталось 13188–13201 объект и 27728027–27728082 байта
учтённых строк. Загрузки 22432/23630/10160 мс; 24/20/16 изменений области
за приблизительно две секунды. CPU/dummy-SDL тест, не скорость физического GPU.

[GC / Сборка](GC_BACKGROUND.ru.md) · [AVM1/AVM2 regression](../tests/gc_root_loss.cpp) · [Viewer probe](../../ide/as3/FILE_DIALOG.ru.md)

## v0.3161 · Crash revision bridge and repeated viewer GC / Ревизия аварий и GC просмотрщика

AVM2 now admits the registered `crashReportRevision()` terminal method. The
AS3 report window checks its available flag before the native call so that a
normal event can no longer terminate the desktop on this missing bridge.
The paired motion regression compares retained managed objects and string
bytes for the same model kind, same loading stage and same clip ordinal;
its bounded tolerances detect sustained growth instead of merely printing
statistics. Three successive SMD/MD5Anim basset-hound loads on Linux x64
passed in each mode: JIT live objects 13850–13862, string bytes 5711496–5711549;
interpreter 13850, 5711496–5711497. These are managed-heap observations, not
native geometry, total process memory or GPU acceptance.

В AVM2 допущен зарегистрированный метод терминала `crashReportRevision()`.
Окно отчётов AS3 проверяет доступность перед нативным вызовом, устраняя
отказ IDE по этому отсутствовавшему мосту. Парный тест движений теперь
сравнивает остаточные управляемые объекты и память строк для одного вида
модели, этапа загрузки и номера клипа; ограниченный допуск выявляет рост,
а не только печатает статистику. По три последовательные загрузки бассета
SMD/MD5Anim на Linux x64 прошли в обоих режимах: JIT 13850–13862 объекта,
5711496–5711549 байт строк; интерпретатор 13850, 5711496–5711497 байт.
Это не измерения нативной геометрии, всего процесса или физического GPU.

[File dialogue / Диалог файлов](../../ide/as3/FILE_DIALOG.ru.md) · [GC metrics checks](../../ide/tests/test_viewer_gc_metrics.py)

## v0.3160 · Local debugger publications / Публикации локального отладчика

Local movie debug guests notify the native terminal owner when a new stop,
frame, Watch reply, scalar edit, point acknowledgment, asset or source catalog
is published. Worker selection, controls and Watch completions use the same
native notification; closing the handle detaches the callback before teardown.
AS2 and AS3 desktop guests consume mailboxes on real owner wakes; an explicit
rebuild or Watch timeout keeps only its deadline. AS2 crash reports also use
the existing native directory revision, not a recurrent timer. Real Test
Movie playback retains its frame clock. The local guest and worker regressions
exercise event-only stops, asynchronous Watch, stepping and cancellation;
this does not certify every external debugger, platform or idle CPU path.

Локальные отлаживаемые фильмы пробуждают нативного владельца терминала при
публикации остановки, кадра, ответа Watch, правки скаляра, подтверждения точки,
ресурса или каталога исходников. Выбор worker, команды и завершение Watch
также уведомляют владельца; закрытие дескриптора отвязывает callback до
завершения. AS2 и AS3 принимают копии по реальным событиям; для пересборки
и Watch остаётся только крайний срок запроса. AS2 читает отчёты по нативной
ревизии каталога без периодических таймеров. Штатный Test Movie сохраняет
кадровый такт. Тесты локального гостя и worker проверяют остановки, асинхронный
Watch, шаг и отмену по событиям. Это не приёмка всех внешних отладчиков,
платформ или путей нагрузки простаивающей IDE.

[Debugger / Отладчик](../../ide/DEBUGGER.ru.md) · [Local movie regression](../tests/movie_preview_clock.cpp) · [Worker events](../tests/debug_worker_events.cpp)

## v0.3159 · AVM2 frame exit / Выход из кадра AVM2

Indexed locals, lexical scopes and cursor snapshots participate in reference
loss accounting, including parameter coercion, exception scope clear and
constant-time frame exit. Native register-loop writebacks and local aliases
share the checked interpreter store. Tests call methods without managed
allocations in both execution modes and check object-bearing versus numeric
frame exits. Raw native/AVM1 frames, string loss and independent candidate
processing remain open.

Локальные регистры, лексические области и снимки курсоров учитывают потерю
ссылок при преобразовании аргументов, сбросе областей в обработчике
исключения и выходе из кадра за постоянное время. Машинные записи регистров
и копирование локальных ссылок используют проверенный store интерпретатора.
Тесты вызывают методы без новых управляемых выделений в обоих режимах и
проверяют объектные и чисто числовые кадры. Сырые нативные/AVM1-кадры,
потеря строк и независимая обработка кандидатов остаются открыты.

[GC / Сборка](GC_BACKGROUND.ru.md) · [Regression](../tests/gc_root_loss.cpp)

## v0.3158 · Dense root loss / Потеря плотных корней

Dense value buffers now record possible object/metatable loss at the write,
pop, resize and clear operations in the context owner. Native root scopes,
C API stacks and AVM2 operand frames record their remaining object-bearing
slots when unlinked, without scanning those values or the managed heap.
AVM2 Vector mutations participate; reversals and unchanged or primitive
stores do not create loss debt. Resource destructors never write the
owner counter. This extends the scheduling evidence, not the collector
algorithm: exact candidate queues, remaining raw local/frame roots,
strings and owner validation/finalizers are still open. Vector sort checks
also recognize multiple emitted JIT-region entries in a single method,
while retaining exact outputs, exception checks and zero fallbacks.

Плотные буферы учитывают возможную потерю ссылки на объект или метатаблицу
при записи, pop, resize и clear у владельца контекста. Нативные области
корней, стеки C API и операндные кадры AVM2 при отвязке учитывают
оставшиеся объектные ячейки без обхода значений или управляемой кучи.
Изменения AVM2 Vector участвуют в учёте; перестановка reverse, повторная
запись той же ссылки и простые скаляры не создают долг потерь.
Деструкторы ресурсов не пишут в счётчик владельца. Расширены признаки
для планирования, но не сам алгоритм сборки: очереди точных кандидатов,
прочие сырые корни кадров, строки и вынос проверки/финализаторов открыты.
Тест сортировки Vector учитывает несколько входов JIT-областей внутри
одного метода, сохраняя проверку точных результатов, исключений и отсутствия fallback.

[GC / Сборка](GC_BACKGROUND.ru.md) · [Regression](../tests/gc_root_loss.cpp)

## v0.3157 · Remote control completion / Завершение удалённых команд

External FlashVM and Dis debugger controls return admission and one
snapshot; the IDE reads subsequent revisions from their independent
notification streams. DisVM root replacement waits for native entry and
retirement revisions with a single bounded deadline, not 5 ms samples.
The private in-process Dis debugger retains its own scoped cursor.
Explicit busy Watch retry and the local FlashVM preview UI still need
their own completion events.

Внешние команды отладчиков FlashVM и Dis возвращают подтверждение и
один снимок; дальнейшие ревизии IDE получает из независимых потоков
уведомлений. Замена корня DisVM ждёт нативных событий входа и завершения
с единым сроком, а не с опросом каждые 5 мс. Внутрипроцессный Dis
сохраняет собственный курсор области. Повтор Watch после отказа busy
и локальному FlashVM preview ещё нужны свои события завершения.

## v0.3155 · Native worker debugger waits / Нативные ожидания отладчика worker

Stopped AS workers wait on their own lifecycle condition, shared with
cancellation. Debugger commands and Watch requests wake the selected
worker explicitly. Synchronous Watch pages and timeline edits wait for
a reply, invalidated stop or cancellation instead of short timed polls.
A native regression covers worker stops, Watch pages, stale stop IDs,
stepping, cancellation and group continuation in both execution engines.

Остановленные AS-потоки ждут на собственном условии жизненного цикла,
общем с отменой. Команды отладчика и Watch явно пробуждают нужный поток.
Синхронный Watch и изменения переменных timeline ждут ответа, смены
остановки или отмены вместо коротких ожиданий с таймером. Нативный тест
проверяет остановки worker, Watch, устаревшие ID остановок, шаг, отмену и
продолжение группы в обоих движках.

## v0.3154 · Deferred debugger events / Отложенные события отладчиков

The FlashVM control tree advertises `.debug-events`: an independent
read-only fid delivers an initial notification and then waits for a new
revision. The owner completes deferred reads on native wakeups, including
inside a genuine breakpoint. The native Dis VFS delegates these reads
without its ordinary RPC deadline and cancels them with the guest process.
The IDE requires the event stream and no longer observes any debugger with
an idle status timer. Local Dis reload changes the scope; remote reload
retains the open event fid. Explicit command-completion sampling and worker
cancellation/Watch timed waits still need replacement; this is not full
event-driven completion or an end of R55.

Дерево управления FlashVM публикует `.debug-events`: независимый fid на
чтение получает первое уведомление, затем ждёт новой ревизии. Владелец
завершает отложенные чтения по нативному пробуждению, в том числе внутри
настоящей точки останова. Нативная VFS Dis передаёт такие чтения без обычного
срока RPC и отменяет их вместе с процессом. IDE требует поток событий;
фонового таймера опроса состояния больше нет ни у одного её провайдера.
Перезагрузка локального Dis меняет область, удалённая сохраняет открытый fid.
Ограниченный опрос завершения явных команд и таймеры отмены/Watch рабочих
потоков ещё требуют замены. Это не полное событийное завершение и не конец R55.

[Protocol](STYX_RPC_DEBUG.md#change-notifications) ·
[Протокол](STYX_RPC_DEBUG.ru.md#уведомления-об-изменениях) ·
[Transport regression](../../lib/styxrpc/tests/control_events.c) ·
[Mounted test](../../ide/tests/check_flash_debug_events.py)

## v0.3153 · Prompt loss admission / Быстрый допуск потерь ссылок

FlashVM admits a nonzero reference-loss debt on quiet host turns, without
waiting for the adaptive allocation threshold. Hot execution retains its
bounded pressure policy. Automatic snapshot and worker errors no longer
invoke a synchronous full collection; debt remains pending for retry.
A candidate-oriented concurrent collector, complete reference barriers and
owner-side validation/finalizer removal remain open.

FlashVM принимает ненулевой долг потерь ссылок в свободном проходе хоста,
не ожидая адаптивного порога выделений. При исполнении сохраняется
ограниченная политика давления. Ошибка автоматического снимка или
фонового потока больше не вызывает синхронную полную сборку; долг
сохраняется для повторной попытки. Инкрементальный конкурентный GC
кандидатов, полное покрытие барьеров ссылок и вынос проверки/финализаторов
из потока владельца остаются открыты.

[GC / Сборка](GC_BACKGROUND.ru.md) · [Regression](../tests/gc_loss_debt.cpp)

## v0.3152 · Scoped local Dis notifications / События локального отладчика Dis

The local debugger now publishes a launch-scoped revision and waits on a
cancellable native condition with independent cursors, including reload and
scope closure. The desktop uses this channel without an idle observation
timer. External supervisor idle waits and reply reads are blocking and
cancellable. Bounded external control-command completion and the FlashVM
control-file provider still require event-driven completion. The native
local debugger fixture covers two stopped targets, idle/scope isolation,
source reload, Watch and steps in both execution modes.

Локальный отладчик публикует ревизию запуска и ждёт на отменяемом нативном
условии с независимыми курсорами, в том числе при перезагрузке и закрытии.
Стол не использует таймер наблюдения для этой цели. Внешний супервизор в
простое и чтение ответа блокируются с возможностью отмены. Ограниченное
ожидание завершения внешней команды и отладчик FlashVM через управляющий
файл ещё требуют событийного завершения. Штатный тест локального отладчика
проверяет две остановленные задачи, изоляцию уведомлений, перезагрузку,
Watch и шаги в обоих режимах.

[Debugger notifications](../../disVM/runtime/debugger/debug-events.md) ·
[Уведомления](../../disVM/runtime/debugger/debug-events.ru.md)

## v0.3150 · External Dis debugger notifications / Уведомления внешнего отладчика Dis

External IDE attachments now require the Dis change stream. Missing streams
are refused; closure detaches instead of enabling a timer. The desktop no
longer starts its temporary observation timer at startup or for external Dis.
The FlashVM control-file and in-process Dis providers still require actual
notification interfaces before their remaining observation timers can be
removed. These are development gaps, not legacy server compatibility.
The Limbo modules compile and missing-stream refusal was exercised with both
engines on the available prior runtime; full mounted IDE acceptance remains.

Для внешнего подключения IDE к Dis обязателен поток изменений. Отсутствие
потока отклоняет подключение; закрытие завершает сеанс, не включая таймер.
Стол не запускает временный таймер наблюдения при старте или при внешней
отладке Dis. Текущим отладчикам FlashVM через файл управления и
внутрипроцессному Dis ещё нужны собственные уведомления для устранения
оставшихся таймеров. Это незавершённая разработка, а не совместимость со
старыми серверами. Модули Limbo компилируются; отказ при отсутствии потока
проверен в обоих режимах на доступной предыдущей сборке runtime. Полная
приёмка IDE с монтированием остаётся.

[Debugger notifications](../../disVM/runtime/debugger/debug-events.md) ·
[Уведомления](../../disVM/runtime/debugger/debug-events.ru.md)

## v0.3148 · Event-driven idle and GC / Событийный простой и GC

The mounted adaptive exchange now waits on its eventfd with no idle tick;
only queued burst gathering and concrete controller deadlines can shorten
that wait. The DisVM debugger uses its subscribed change stream without
duplicating it with status polls. FlashVM has a separate possible object
reference-loss counter independent of allocation counts. Automatic GC still
uses bounded capture and background trace/retirement; explicit full GC remains
available. Further work covers loss barriers in legacy containers and frame
teardown, event-only debugger providers without a change stream, and actual
device/window CPU and latency acceptance.

Владелец адаптивного обмена ждёт eventfd без периодического такта простоя;
ожидание ограничивают лишь непустой собираемый пакет и конкретные сроки
контроллера. DisVM-отладчик использует подписку без дублирующих запросов.
FlashVM учитывает возможные потери объектных ссылок независимо от выделений;
сборка по-прежнему готовит снимок порциями, обходит и освобождает в фоновых
потоках. Явная полная сборка сохраняется. Остались барьеры потери в старых
контейнерах и при закрытии всех кадров, событийная схема для целей без потока
уведомлений и приёмка CPU/задержек на реальных устройствах.

[Exchange / Обмен](../../lib/styxrpc/MESSAGE_LANES.md) ·
[GC / Сборка](GC_BACKGROUND.ru.md) ·
[Debugger / Отладчик](../../disVM/runtime/debugger/debug-events.ru.md)


## SWF 9 playback and AVM2 / Воспроизведение SWF 9 и AVM2

The [AVM2 roadmap](AVM2_ROADMAP.md) tracks document class startup, ABC and SWF
loading, language semantics, display and events, extension parity, the
compiler and IDE, and SWF 9 acceptance. v0.2067 links authored inheritance
across ABC blocks and supports base constructors, virtual methods and
typed accessors. Display objects retain their native timelines.
[AS3 inheritance](AVM2_INHERITANCE.md) · [AS3 Loader](AVM2_SWF_LOADER.md)

В [роадмапе AVM2](AVM2_ROADMAP.ru.md) описаны запуск класса документа,
загрузка ABC и SWF, семантика языка, сцена и события, паритет расширений,
компилятор и IDE, а также приёмка SWF 9. В v0.2067 авторское наследование
работает между блоками ABC. Доступны конструкторы базы, виртуальные методы
и типизированные аксессоры. Объекты сцены используют нативные таймлайны.
[Наследование AS3](AVM2_INHERITANCE.ru.md) · [AS3 Loader](AVM2_SWF_LOADER.ru.md)

[Current ABC profile / Текущий профиль ABC](SWF_DOCUMENT_METADATA.md)
[Remaining SWF 9, AVM2 and AS3 work](SWF9_COMPLETION.md#remaining-work-in-order) · [Единый план завершения SWF 9, AVM2 и AS3](SWF9_COMPLETION.ru.md#порядок-оставшихся-работ)

### v0.2259 · Combined acceptance profile / Совмещённый профиль приёмки

The Linux x86-64 profile with fonts and StyxRPC passes 252 tests and covers
2,179 declarations. [Results for all three profiles](SWF9_COMPLETION.md#v02259)

Профиль Linux x86-64 со шрифтами и StyxRPC проходит 252 теста с покрытием
2 179 деклараций. [Результаты трёх профилей](SWF9_COMPLETION.ru.md#v02259)

### v0.2258 · Player 9 script grants and text / Доступ к сценариям и текст Player 9

Per-movie cross-script grants and SharedObject scopes, named references from
HTML text, and painted TextSnapshot selections have executable checks. The
matrix also checks System.ime identity and event dispatch in the standalone profile.
[Acceptance](SWF9_COMPLETION.md#v02258)

Корпус проверяет разрешения между фильмами, области SharedObject, именованные
ссылки из HTML-текста и отрисовку выделения TextSnapshot. В автономном
профиле проверяются идентичность System.ime и доставка его событий.
[Приёмка](SWF9_COMPLETION.ru.md#v02258)

### v0.2257 · Player 9 owner commands and string comparison / Команды хоста и сравнение строк Player 9

Host callbacks receive the calling SWF's source for clipboard, settings and
debugger requests. The corpus also checks the SWF 9 rules for
`String.localeCompare`. The font-enabled matrix verifies 2,171 of 2,179
declarations. [Acceptance](SWF9_COMPLETION.md#v02257)

Обработчик хоста получает адрес вызывающего SWF при работе с буфером
обмена, панелью настроек и командами отладки. Корпус также проверяет
правила SWF 9 для `String.localeCompare`. Матрица со шрифтами подтверждает
2 171 из 2 179 объявлений. [Приёмка](SWF9_COMPLETION.ru.md#v02257)

### v0.2256 · Player 9 rich text, XML changes and error messages / Форматированный текст, изменения XML и сообщения Player 9

The corpus verifies FlashRichText interchange, glyph geometry in TextSnapshot,
E4X mutation callbacks, Error templates and XMLSocket policy registration.
[Acceptance](SWF9_COMPLETION.md#v02256)

Корпус проверяет обмен FlashRichText, геометрию глифов TextSnapshot,
уведомления E4X, шаблоны Error и регистрацию политики XMLSocket.
[Приёмка](SWF9_COMPLETION.ru.md#v02256)

### v0.2255 · Player 9 text, host bridge and Loader policy / Текст, мост хоста и политика Loader Player 9

The corpus now checks inline styles, UTF-16 text runs, container calls in
both directions, mouse and keyboard redraw requests, and rejection of AVM1
movies when disabled. [Acceptance](SWF9_COMPLETION.md#v02255)

Корпус проверяет встроенные стили, диапазоны текста в UTF-16, вызовы
контейнера в обе стороны, запросы перерисовки от мыши и клавиатуры и отказ
в загрузке AVM1 при включённом запрете. [Приёмка](SWF9_COMPLETION.ru.md#v02255)

### v0.2254 · Player 9 capture, text and construction / Захват, текст и конструкторы Player 9

The font-enabled matrix verifies 2,120 of 2,179 declarations. All
declarations in `flash.net`, `flash.display` and `flash.media` have
linked passing tests. This checkpoint adds capture controls, stylesheet
conversion, font library playback and direct constructor checks.
The matrix still has 59 declarations without a linked test.
[Acceptance](SWF9_COMPLETION.md#v02254)

Матрица со шрифтами подтверждает 2 120 из 2 179 объявлений. Для всех
объявлений `flash.net`, `flash.display` и `flash.media` есть
пройденные тесты. В этой версии проверены управление захватом,
преобразование стилей, загрузка шрифтов и конструкторы.
У 59 объявлений матрицы пока нет связанной проверки.
[Приёмка](SWF9_COMPLETION.ru.md#v02254)

### v0.2253 · Player 9 storage diagnostics and audio analysis / Диагностика хранилища и анализ звука Player 9

The font-enabled matrix verifies 2,061 of 2,179 declarations. Both
profile-wide SharedObject calls give the errors observed in Adobe's
desktop player. SoundMixer reads admitted stereo output, and 17 more
global classes expose their constructor lengths. Three priority rows
remain in `flash.media`.
[Acceptance](SWF9_COMPLETION.md#v02253)

Матрица со шрифтами подтверждает 2 061 из 2 179 объявлений. Оба
вызова SharedObject для всего профиля дают ошибки, полученные в
настольном плеере Adobe. SoundMixer анализирует разрешённый стереовывод,
ещё 17 глобальных классов возвращают длину конструктора. В приоритетной
группе остались три объявления `flash.media`.
[Приёмка](SWF9_COMPLETION.ru.md#v02253)

### v0.2252 · Remote AS3 SharedObject / Удалённый SharedObject AS3

The font-enabled matrix verifies 2,040 of 2,179 declarations. SharedObject
uses the admitted NetConnection session for subscriptions, synchronization
and client messages. Two `flash.net` and five `flash.media` entries remain
without linked tests.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02252)

Матрица со шрифтами подтверждает 2 040 из 2 179 объявлений. SharedObject
использует разрешённое соединение NetConnection для подписок, синхронизации
и вызовов клиента. Без связанных проверок остаются два объявления
`flash.net` и пять в `flash.media`.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02252)

### v0.2251 · Progressive video pixel access / Доступ к пикселям порционного видео

The matrix verifies 2,034 of 2,179 declarations. NetStream retains
`checkPolicyFile` with each progressive request. Drawing to BitmapData
checks the final origin and policy of the frame actually sampled.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02251)

Матрица подтверждает 2 034 из 2 179 объявлений. NetStream сохраняет
`checkPolicyFile` для каждого порционного запроса. При рисовании в
BitmapData проверяются итоговый источник и допуск прочитанного кадра.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02251)

### v0.2250 · Player 9 Stage fullscreen / Полноэкранный Stage Player 9

The matrix verifies 2,032 of 2,179 declarations. The six remaining
Stage fullscreen declarations run through the native window adapter.
The remaining priority rows cover SharedObject, video security policy,
camera cursor control, microphone echo suppression and mixer analysis.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02250)

Матрица подтверждает 2 032 из 2 179 объявлений. Шесть свойств
полноэкранного Stage работают через адаптер нативного окна. В приоритете
остаются SharedObject, политика доступа к видео, курсор камеры,
подавление эха микрофона и анализ звука.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02250)

### v0.2249 · Display viewports and primitive methods / Области показа и методы примитивов

The matrix verifies 2,026 of 2,179 declarations. Display objects clip
their subtrees to scroll rectangles and can paint opaque backing colors.
The native Dis IDE compiler accepts calls on primitive receivers.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02249)

Матрица подтверждает 2 026 из 2 179 объявлений. Объекты сцены отсекают
поддеревья по области прокрутки и могут рисовать непрозрачный фон.
Нативный компилятор Dis IDE поддерживает вызовы у примитивов.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02249)

### v0.2248 · Player 9 capture, sound and Loader bytes / Захват, звук и байты Loader в Player 9

The matrix verifies 1,992 of 2,179 declarations. Camera controls affect
ScreenVideo packets and preview. Live subscriptions report buffered lead.
Microphone monitoring and display transforms change the mixed PCM.
LoaderInfo returns independent source snapshots.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02248)

Матрица подтверждает 1 992 из 2 179 объявлений. Настройки камеры влияют
на пакеты ScreenVideo и предпросмотр. Прямой эфир сообщает запас данных.
Прослушивание микрофона и настройки объектов сцены меняют выходной PCM.
LoaderInfo возвращает независимые копии исходных данных.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02248)

### v0.2247 · Player 9 native constructors and MP3 tags / Конструкторы и метаданные MP3 Player 9

The matrix verifies 1,976 of 2,179 declarations. Nineteen display
and network option constructors retain their own types and
prototypes. Local SharedObject keeps a session callback client.
Sound publishes ID3 fields for an admitted MP3 response.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02247)

Матрица подтверждает 1 976 из 2 179 объявлений. У девятнадцати классов
констант сцены и сети работают конструкторы, собственные типы и прототипы.
Локальный SharedObject удерживает получателя обратных вызовов в сеансе.
Sound выдаёт поля ID3 для разрешённого ответа MP3.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02247)

### v0.2246 · Player 9 file transfers, display input and audio / Передачи файлов, ввод и звук Player 9

The matrix verifies 1,954 of 2,179 declarations. FileReference
uses the owner chooser and transfer queue with typed AS3 events.
The display corpus checks the last drop target, MovieClip menu
tracking and host-controlled Stage size. The audio corpus verifies
the global SoundMixer transform against the mixed PCM.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02246)

Матрица подтверждает 1 954 из 2 179 объявлений. FileReference
использует выбор файла и очередь передачи у владельца с типизированными
событиями AS3. Проверки сцены охватывают цель сброса, режим меню
MovieClip и размеры Stage под управлением хоста. Звуковая проверка
сверяет общее преобразование SoundMixer с выходным PCM.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02246)

### v0.2245 · Player 9 remoting and presentation / Удалённые вызовы и вывод Player 9

The matrix verifies 1,945 of 2,179 declarations. The corpus checks
both AMF envelopes, decoded FLV tracks and stereo voice
peaks. Display tests verify LoaderInfo provenance, focus across source
domains and the picture shown during BitmapData.lock. Timed camera
frames exercise motion thresholds and quiet intervals.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02245)

Матрица подтверждает 1 945 из 2 179 объявлений. Корпус сверяет оба
формата AMF, дорожки FLV и пики звуковых каналов.
Проверки сцены охватывают происхождение LoaderInfo, видимость фокуса
между доменами и изображение при BitmapData.lock. Кадры камеры с метками
времени проверяют порог движения и интервал покоя.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02245)

### v0.2244 · Player 9 networking, display and media / Сеть, сцена и медиа Player 9

The matrix verifies 1,905 of 2,179 declarations. The corpus checks
AMF0 calls, LocalConnection permissions, XMLSocket framing, FLV playback
and publication through the RTMP host interface. Display hit queries
filter by the caller's origin. Sound downloads and independent voices
are exercised through the owner queue and native PCM mixer.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02244)

Проверки Player 9 охватывают 1 905 из 2 179 объявлений. Корпус сверяет
вызовы AMF0, допуск LocalConnection, сообщения XMLSocket, воспроизведение
FLV и публикацию через интерфейс хоста RTMP. Поиск объектов сцены
учитывает источник вызывающего фильма. Загрузка Sound и независимые
голоса проверяются через очередь владельца и нативный PCM-микшер.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02244)

### v0.2243 · Player 9 test coverage and selected builds / Покрытие Player 9 и выборочная сборка

The matrix verifies 1,821 of 2,179 declarations. Selected fixture builds
compile both Flex variants. The summary lists unlinked declarations and
reports lost passes against an earlier run of the same profile.
The corpus covers more event, display, value and file chooser APIs.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02243)

Проверки Player 9 охватывают 1 821 из 2 179 объявлений. Выборочная
сборка готовит обе версии Flex. Сводка выгружает объявления без связанной
проверки и выявляет потери относительно предыдущего прогона того же профиля.
Добавлены проверки событий, сцены, значений и выбора файлов.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02243)

### v0.2242 · Loader metadata, local AMF3 and host APIs / Метаданные Loader, локальный AMF3 и API хоста

The Player 9 matrix verifies 1,621 of 2,179 declarations. The root
LoaderInfo reports authored SWF metadata. SharedObject handles local
AMF3 graphs alongside AMF0 files. The corpus checks Graphics pixels,
Capabilities and optional host callbacks, and Build and Debug read
typed LoaderInfo.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02242)

Проверки Player 9 охватывают 1 621 из 2 179 объявлений. У главного SWF
появился LoaderInfo с исходными метаданными. SharedObject сохраняет
локальные графы с AMF3 и читает SOL с AMF0. Корпус сверяет пиксели
Graphics, Capabilities и вызовы служб хоста. Build и Debug читают
типизированный LoaderInfo.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02242)

### v0.2241 · Stage clock, button menus and typed libraries / Часы Stage, меню и типизированные библиотеки

The Player 9 matrix verifies 1,542 of 2,179 declarations. Stage
clock changes reach the playback hosts. Menu buttons transfer
pointer capture. The tests cover the typed XML tree, binary
data interfaces and the local SharedObject round trip.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02241)

Проверки Player 9 охватывают 1 542 из 2 179 объявлений. Проигрыватели
используют текущую частоту Stage. Кнопки меню передают захват
указателя. Проверки охватывают типизированное дерево XML,
интерфейсы двоичных данных и перезапуск с локальным SharedObject.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02241)

### v0.2240 · Stage rendering, text, Socket and E4X / Вывод, текст, Socket и E4X

The Player 9 matrix verifies 1,479 of 2,179 declarations. Stage render
broadcasts run at the host presentation boundary. TextField delivers
selected text and wheel scrolling. Source-built tests cover every
declared Socket, XMLList and Date member in the matrix.
[Acceptance and remaining work](SWF9_COMPLETION.md#v02240)

Проверки Player 9 охватывают 1 479 из 2 179 объявлений. Рассылка render
работает на границе вывода сцены. TextField возвращает текст выделения
и прокручивается колесом. Проверки SWF из исходников охватили все
объявленные члены Socket, XMLList и Date в матрице.
[Приёмка и оставшаяся работа](SWF9_COMPLETION.ru.md#v02240)

### v0.2239 · Stage, request and text coverage / Сцена, запросы и текст

The Player 9 matrix records 1,361 declarations with passing tests.
The new cases cover Stage, TextFormat, URLRequest, URLStream input,
LoaderInfo and display order. Native project, QEMU and paired StyxRPC
acceptance is recorded with the checkpoint.
[Acceptance](SWF9_COMPLETION.md#v02239)

В матрице Player 9 есть успешные проверки для 1 361 объявления.
Новые случаи охватывают Stage, TextFormat, URLRequest, чтение через
URLStream, LoaderInfo и порядок сцены. Опубликованы результаты прогонов
проектов, портов QEMU и парных проверок StyxRPC.
[Приёмка](SWF9_COMPLETION.ru.md#v02239)

### v0.2238 · Player 9 member coverage / Покрытие членов Player 9

The matrix records 1,202 declarations with passing tests in the font-enabled
profile. New cases cover SDK constants, filter properties and clone snapshots,
Math, String, Boolean, number conversion and Array callbacks.
[Acceptance](SWF9_COMPLETION.md#v02238)

В профиле со шрифтами прошли проверки для 1 202 объявлений. Новые случаи
охватывают константы SDK, свойства и клонирование фильтров, Math, String,
Boolean, преобразования чисел и колбэки Array.
[Приёмка](SWF9_COMPLETION.ru.md#v02238)

### v0.2237 · VFS data and rounded corners / Данные VFS и скругления

URLLoader and URLStream use the owner VFS queue. URLStream exposes confirmed
bytes while the transfer is active. The native AS3 compiler supports chained
local member statements and both rounded rectangle calls.
[Acceptance](SWF9_COMPLETION.md#v02237)

URLLoader и URLStream используют очередь VFS у владельца. URLStream выдаёт
подтверждённые байты во время передачи. Компилятор AS3 поддерживает операторы
с цепочками членов локального объекта и оба вызова скругления.
[Приёмка](SWF9_COMPLETION.ru.md#v02237)

### v0.2236 · Text character geometry / Геометрия символов текста

TextField supports character bounds and point hits in the shaped layout.
Dis IDE builds typed text metrics and option constants.
[Tests](SWF9_COMPLETION.md#v02236)

TextField выдаёт границы символов и ищет символ под точкой по раскладке.
Dis IDE собирает типизированные метрики строк и константы текста.
[Проверки](SWF9_COMPLETION.ru.md#v02236)

### v0.2235 · Player 9 geometry and display lists / Геометрия и списки сцены Player 9

AVM2 follows Player 9 for rotated boxes and NaN rectangle queries.
Dis IDE builds typed Transform and display-list operations.
[Tests](SWF9_COMPLETION.md#v02235)

AVM2 повторяет поведение Player 9 при повороте матриц и запросах
Rectangle с NaN. Dis IDE собирает типизированный Transform и методы
списка сцены. [Проверки](SWF9_COMPLETION.ru.md#v02235)

### v0.2234 · Native event accessors / Нативные аксессоры событий

Event subclasses can override one accessor and inherit the complementary
side. New Flex and Dis IDE checks cover both lookup paths.
[Tests](SWF9_COMPLETION.md#v02234)

Подклассы событий могут переопределять одну сторону свойства и наследовать
вторую. Оба пути поиска проверяются в фильмах Flex и Dis IDE.
[Проверки](SWF9_COMPLETION.ru.md#v02234)

### v0.2233 · Player 9 event constructors / Конструкторы событий Player 9

Native AS3 projects now derive from 17 more event classes, including mouse,
keyboard, text and error events. [Tests](SWF9_COMPLETION.md#v02233)

В нативных проектах AS3 добавлено наследование от 17 классов событий,
включая мышь, клавиатуру, текст и ошибки. [Проверки](SWF9_COMPLETION.ru.md#v02233)

### v0.2232 · AS3 event calls / Вызовы методов событий AS3

Dis IDE projects support strict equality, public method statements on locals
and native TimerEvent and FocusEvent bases. [Tests](SWF9_COMPLETION.md#v02232)

Проекты Dis IDE поддерживают строгие сравнения, вызовы открытых методов
локальных объектов отдельным оператором и базы TimerEvent и FocusEvent.
[Проверки](SWF9_COMPLETION.ru.md#v02232)

### v0.2231 · Native event inheritance / Наследование нативных событий

Authored event classes retain their fields and use native dispatch. Reusing an
event calls its virtual `clone()` and delivers the result. Calling through
`IEventDispatcher` reaches the same override as calling the class method.
Dis IDE Build and Debug compile `Event`, `ProgressEvent` and `EventDispatcher`
subclasses, including lexical `super` calls and unsigned progress accessors.

Авторские классы событий сохраняют свои поля и используют нативную доставку.
При повторной отправке диспетчер вызывает виртуальный `clone()` и доставляет
его результат. Вызов через `IEventDispatcher` достигает того же переопределения,
что и вызов через класс. Build и Debug в Dis IDE собирают подклассы `Event`,
`ProgressEvent` и `EventDispatcher` с вызовами `super` и аксессорами прогресса `uint`.

[Acceptance](SWF9_COMPLETION.md#v02231) · [Приёмка](SWF9_COMPLETION.ru.md#v02231)

### v0.2230 · Peer graph replacements / Замена классовых графов от другого процесса

FlashVM and DisVM can exchange a new full graph proposal for a class-typed
cell. Its creator validates the replacement and commits it against the
proposal's revision. The paired test transfers 24 KiB of counted text in a
class slot and continues with an ordinary lease and timer. Cancellable
fid closing on paired Styx waits while the owner serves the reverse lane.

FlashVM и DisVM передают предложение полной замены классового графа.
Создатель проверяет значение и записывает его с ревизией предложения.
Парная проверка передаёт 24 КиБ строки в классовом слоте и продолжает
обмен через обычную ячейку с таймером. При отменяемом закрытии fid парный
Styx дожидается ответа, пока владелец обслуживает обратное направление.

[Acceptance](SWF9_COMPLETION.md#v02230) · [Приёмка](SWF9_COMPLETION.ru.md#v02230)

### v0.2228 · Authored Styx cell leases / Классовые аренды Styx

Named Styx channels forward class-typed cell leases. Other processes can
observe the current marker and clear the cell. The issuing AVM2 process
restores the class constraint when it receives the lease again. The
corpus exercises Date in UTC and a daylight-saving zone, Timer callback
order, and pixel dissolve defaults and continuation.

Именованные каналы Styx пересылают классовые аренды. Другие процессы
могут наблюдать текущий маркер и обнулять ячейку. Выдавший процесс AVM2
восстанавливает проверку типа при возврате аренды. Корпус проверяет Date
в UTC и часовом поясе с летним временем, порядок обработчиков Timer,
параметры и продолжение растворения растра.
[SWF 9 status](SWF9_COMPLETION.md#v02228) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02228)

### v0.2227 · Live class slots in AVM2 tasks / Классовые ячейки в задачах AVM2

Local AVM2 heaps share live class-typed cells. Replacements use the exact
ABC declaration and must be readable by each current holder. The Player 9
corpus runs the binary I/O, AMF and RegExp movies and compares every pixel
of a flood fill across closed boundaries.

Локальные кучи AVM2 используют общие живые ячейки классовых типов.
Запись проверяется по точному объявлению ABC, а значение доступно каждому
текущему держателю. Корпус Player 9 запускает фильмы двоичного ввода-вывода,
AMF и RegExp и сверяет все пиксели заливки в замкнутых областях.
[SWF 9 status](SWF9_COMPLETION.md#v02227) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02227)

### v0.2226 · Nested AS3 tasks / Вложенные задачи AS3

Build and Debug compile nested tasks with a lexical `this` and `super`
dispatch. Precompiled ABC can bind a writable activation slot with
`Ref.lexical`. The Player 9 corpus compares overlapping bitmap scrolling
and checks exposed edges and alpha.

Build и Debug компилируют вложенные задачи с лексическими `this` и
`super`. Готовый ABC может привязать изменяемый слот активации через
`Ref.lexical`. Корпус Player 9 сравнивает прокрутку растра с перекрытием,
сохранившиеся края и прозрачность.
[SWF 9 status](SWF9_COMPLETION.md#v02226) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02226)

### v0.2225 · AS3 task closures / Замыкания задач AS3

Build and Debug compile lexical task blocks and anonymous functions.
Each call samples the retained bindings, including after the defining
method returns. The playback corpus compares a clipped channel copy and
links scene navigation and reflection checks to the Player 9 API.

Build и Debug компилируют блоки задач и анонимные функции AS3.
Каждый вызов читает сохранённые привязки даже после выхода из метода
определения. Корпус сверяет копирование канала с обрезкой и связывает
проверки переходов и рефлексии с API Player 9.
[SWF 9 status](SWF9_COMPLETION.md#v02225) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02225)

### v0.2224 · Typed AS3 locals / Типизированные локальные переменные AS3

Live local references preserve their declared ABC types. Detached calls
accept callable local variables, and source conditions inspect local
values backed by private cells. The Player 9 corpus compares both copies
of an edited transparent bitmap.

Живые локальные ссылки сохраняют объявленный тип ABC. Отдельный запуск
принимает функции в локальных переменных. Условия остановки читают
значения из локальных ячеек. Корпус Player 9 сравнивает два независимо
изменённых растра с прозрачностью.
[SWF 9 status](SWF9_COMPLETION.md#v02224) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02224)

### v0.2223 · AS3 package tasks and live locals / Задачи пакета AS3 и живые локальные переменные

Build and Debug compile package tasks and detached calls. A mutable local
of type `*` can back a live `Ref`. Source conditions read declared public
ABC fields, and the Player 9 matrix links E4X members to corpus checks.

Build и Debug компилируют пакетные задачи и отдельный запуск функций.
Изменяемая локальная переменная типа `*` поддерживает живой `Ref`.
Условия остановки читают открытые поля ABC, а матрица Player 9 связывает
члены E4X с проверками корпуса.
[SWF 9 status](SWF9_COMPLETION.md#v02223) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02223)

### v0.2222 · Bound AS3 tasks and class-typed references / Связанные задачи AS3 и ссылки на классовые поля

Native projects compile instance tasks and rest parameters. Class-typed
references enforce the field's type in the declaring VM. The playback
corpus checks authored navigation and Video dimensions.

Нативные проекты компилируют задачи из методов экземпляра и параметры rest.
Живые ссылки на классовые поля проверяют тип в объявляющей VM. Корпус
воспроизведения сверяет авторские переходы таймлайна и габариты Video.
[SWF 9 status](SWF9_COMPLETION.md#v02222) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02222)

### v0.2221 · Typed Styx cells, source tasks and media references / Ячейки Styx, задачи AS3 и эталоны медиа

Live references to primitive fields retain their type through Styx.
Build and Debug compile static source tasks. The playback checks cover
nested Loader cancellation, reentrant focus, ABC conditions and full
H.263, VP6 and VP6A frames.

Живые ссылки на примитивные поля сохраняют тип при обмене через Styx.
Build и Debug компилируют статические задачи из AS3. Проверки
воспроизведения охватывают отмену вложенного Loader, вложенную смену
фокуса, условия остановки ABC и полные кадры H.263, VP6 и VP6A.
[SWF 9 status](SWF9_COMPLETION.md#v02221) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02221)

### v0.2220 · Nested closures, focus and local typed references / Вложенные замыкания, фокус и локальные типизированные ссылки

The original SWF 9 root-focus and mixer-buffer traces pass in the interpreter
and JIT. Local references to writable primitive fields retain their type
coercion across nested tasks.

Исходные трассы фокуса корневого клипа и буфера микшера проходят
в интерпретаторе и JIT. Локальные ссылки на изменяемые поля примитивных
типов сохраняют приведение во вложенных задачах.
[SWF 9 status](SWF9_COMPLETION.md#v02220) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02220)

### v0.2219 · AS3 cleanup and Player 9 reference tests / Очистка в AS3 и эталоны Player 9

Build and Debug emit `finally` for normal and abrupt exits. The Player 9 SDK
check lists declared members by namespace and trait. Independent SWF 9 movies
verify Stage focus and fractional BitmapData rectangles.

Build и Debug выпускают `finally` для обычного и досрочного выхода.
Проверка SDK Player 9 перечисляет объявления по пространствам имён и видам
членов. Внешние фильмы SWF 9 проверяют фокус Stage и дробные прямоугольники
BitmapData.
[SWF 9 status](SWF9_COMPLETION.md#v02219) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02219)

### v0.2218 · AS3 handlers and desktop presentation / Обработчики AS3 и отрисовка стола

Build and Debug emit typed and wildcard exception handlers. The SWF 9 corpus
checks reentrant removal and a complete color matrix frame. Public wildcard
static fields support live references. The IDE adds shelf and minimap controls
for source and debug windows and defers raster updates during table scroll.

Build и Debug выпускают типизированные обработчики и `catch` для `*`.
Корпус SWF 9 проверяет повторный вызов удаления и полный кадр цветовой матрицы.
Публичные статические поля типа `*` поддерживают живые ссылки.
В IDE окна кода и отладки видны на полке и мини-карте. При прокрутке стола
отрисовка изменений ждёт окончания движения.
[SWF 9 status](SWF9_COMPLETION.md#v02218) · [Статус SWF 9](SWF9_COMPLETION.ru.md#v02218)

### v0.2216 · Stage children, live fields and throw / Потомки Stage, живые поля и throw

The host presents the ordered Stage tree, including script-added children.
Public wildcard instance fields can back a live `Ref`. Build and Debug
compile source `throw` and preserve its payload in AVM2.
Хост показывает упорядоченное дерево Stage, включая потомков из скрипта.
Публичные поля экземпляра типа `*` могут хранить живую ячейку `Ref`.
Build и Debug компилируют `throw` с сохранением значения исключения в AVM2.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02216) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02216)

### v0.2215 · Switch, Stage focus and bitmap references / Switch, фокус Stage и эталоны растра

Native AS3 builds compile `switch` in source order. Stage keeps an
offstage selection and retires it after removal. `BitmapData.draw` applies
Player 9 alpha and erase rules. An authored dynamic property can export
its cell through `Ref`.
Нативные сборки AS3 компилируют `switch` в порядке исходника. Stage хранит
фокус вне сцены и сбрасывает его после удаления. `BitmapData.draw`
применяет правила alpha и erase Player 9. Динамическое поле авторского
класса может передать свою ячейку через `Ref`.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02215) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02215)

### v0.2214 · AS3 enumeration and TextField paragraphs / Обходы AS3 и абзацы TextField

Build and Debug compile AS3 enumeration loops. TextField reports paragraph
boundaries and applies multiline HTML breaks. The nested task fixture
passes a live cell with the loaded SWF graph.
Build и Debug компилируют обходы AS3. TextField возвращает границы абзацев
и учитывает многострочность при разборе HTML. Вложенная задача передаёт
живую ячейку вместе с графом загруженного SWF.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02214) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02214)

### v0.2213 · Nested task results and line metrics / Результаты вложенных задач и метрики строк

Tasks can relay instances from SWFs loaded by a nested task. TextField
returns line metrics and resolves a line at a point. AS3 Build and Debug
compile single-statement conditional and loop bodies.
Задачи передают экземпляры из SWF, загруженных вложенной задачей. TextField
возвращает метрики и ищет строку по точке. Build и Debug принимают
тела условий и циклов из одного оператора.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02213) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02213)

### v0.2212 · Worker-loaded SWFs and collection literals / Загрузка SWF в задачах и литералы коллекций

`Async.run` restores classes, instances and bound methods from SWFs loaded
inside a task. Build and Debug compile Array and Object literals.
`TextField` can report visual lines using UTF-16 indices.
`Async.run` восстанавливает классы, экземпляры и связанные методы из SWF,
загруженных внутри задачи. Build и Debug компилируют литералы Array и Object.
`TextField` возвращает сведения о визуальных строках с индексами UTF-16.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02212) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02212)

### v0.2211 · Runtime names and worker domains / Динамические имена и домены задач

Computed protected names retain the declaring class identity. `Async.run`
copies independent application domains reached by its explicit arguments.
Build and Debug accept computed constructors. Player 9 Matrix values gain
point transformations, inversion and string formatting.
Вычисляемые защищённые имена сохраняют идентичность класса объявления.
`Async.run` копирует независимые домены, на которые ссылаются явные аргументы.
Build и Debug принимают вычисляемые конструкторы. Matrix поддерживает
преобразование точек, обращение и строковое представление.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02211) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02211)

### v0.2210 · Cross-movie dispatch and Player 9 playback / Вызовы между SWF и воспроизведение Player 9

AVM2 links protected overrides, interface declarations and signature types
across SWFs. Workers restore graphs across visible application plans.
Native AS3 accepts computed class operands for `is` and `as`, and Player 9
gains display and geometry operations.
AVM2 связывает защищённые переопределения, интерфейсы и типы сигнатур
между SWF. Задачи восстанавливают графы из видимых планов приложения.
Нативный AS3 принимает вычисляемый класс справа от `is` и `as`.
Добавлены операции сцены и геометрии Player 9.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02210) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02210)

### v0.2209 · Inheritance between SWFs / Наследование между SWF

Loader verifies a public base in the selected application domain before
publishing the SWF. Constructors and public overrides preserve the original
instance across plans. Native AS3 Build and Debug emit `instanceof`.
Loader проверяет открытый базовый класс в выбранном домене до публикации SWF.
Конструкторы и открытые переопределения сохраняют исходный экземпляр между
планами. Нативные AS3 Build и Debug выпускают `instanceof`.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02209) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02209)

### v0.2208 · Imported symbols and shared domains / Импортированные символы и общие домены

`SymbolClass` links imported sprites, buttons and embedded fonts to the importing
SWF. Dynamic public properties can be enumerated and deleted from another SWF.
Native AS3 Build and Debug compile the `in` operator.
`SymbolClass` связывает импортированные спрайты, кнопки и встроенные шрифты
с классами принимающего SWF. Другой SWF может перечислять и удалять динамические
публичные свойства. Нативные Build и Debug компилируют оператор `in`.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02208) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02208)

### v0.2207 · SWF 9 playback and source compatibility / Воспроизведение SWF 9 и совместимость исходников

This series advances focus events, visual asset import, public members across
SWFs, worker methods, bounded Styx admission, CSS parsing and native compilation of `typeof`.
Серия расширяет события фокуса, импорт визуальных ресурсов, доступ к открытым
членам другого SWF, передачу методов в задачах, ожидание тега Styx в пределах
срока запроса, разбор CSS и компиляцию `typeof`.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02207) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02207)

### v0.2206 · Sequential Styx and streamed GIF/JPEG / Последовательный Styx и потоковые GIF/JPEG

Loader polls reads from sequential Styx and decodes GIF and JPEG as chunks arrive.
Typed catch clauses and slot writes can match a class exported by another SWF in the shared domain.
Loader опрашивает чтение последовательного Styx и декодирует GIF и JPEG по мере
чтения. Обработчики `catch` и запись в типизированные слоты учитывают класс
из другого SWF в общем домене.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02206) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02206)

### v0.2205 · Pollable mounted Loader and progressive PNG / Опрос Loader через VFS и потоковый PNG

Loader polls native multiplexed Styx requests and decodes PNG as chunks arrive.
Loader опрашивает запросы нативного мультиплексируемого Styx и декодирует PNG по мере чтения.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02205) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02205)

### v0.2204 · SWF 9 playback and source corpus / Воспроизведение SWF 9 и корпус фильмов

CTest registers source-built movies alongside changes to Stage, ABC and worker instances.
CTest регистрирует фильмы из исходников и проверяет изменения Stage, ABC и экземпляров в задачах.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02204) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02204)

### v0.2203 · Legacy buttons and shared-domain slots / Старые кнопки и слоты общего домена

AVM2 plays actionless DefineButton with its RGB transforms and can assign to mutable slots exported by another SWF.
AVM2 воспроизводит DefineButton без действий с преобразованиями RGB и записывает в изменяемые слоты другого SWF.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02203) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02203)

### v0.2202 · Hosted Styx message-size negotiation / Согласование размера сообщений Styx

The peers negotiate ordinary hosted Styx sizes within their local and host I/O limits.
Стороны согласуют размер обычного сообщения Styx в пределах своих настроек и возможностей ввода-вывода хоста.
[SWF 9 status](SWF9_COMPLETION.md#current-series--v02202) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02202)

### v0.2201 · Styx VFS Loader regression / Штатная проверка Loader через VFS Styx

The mounted Loader test checks request sizes, progress and EOF at 256 bytes and 8 MiB.
Штатный тест Loader проверяет размеры запросов, прогресс и EOF при 256 байтах и 8 МиБ.
[SWF 9 status](SWF9_COMPLETION.md#v02201) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#v02201)

### v0.2200 · Negotiated Loader reads / Согласованный размер чтения Loader

Each Styx read by `Loader.load` uses the negotiated I/O limit of the opened fid.
Каждое чтение `Loader.load` по Styx учитывает согласованный лимит открытого fid.
[SWF 9 status](SWF9_COMPLETION.md#v02200) ·
[Статус SWF 9](SWF9_COMPLETION.ru.md#v02200)

### v0.2199 · Streamed Loader sources and package imports / Потоки Loader и импорт из пакетов

- `Loader.load` reads mounted VFS data in chunks and publishes partial byte
  counts. `close()` from `PROGRESS` cancels the active source.
  `Loader.load` читает VFS порциями и выдаёт промежуточные счётчики.
  `close()` из `PROGRESS` отменяет текущий запрос.
- An exact package import resolves public functions and data slots across
  loaded plans in a shared application domain or its parent.
  Точный импорт из пакета разрешает открытые функции и слоты между
  загруженными планами общего или родительского домена.
- An async activation keeps transferable captures and isolates owner-only
  slots. Coco/R records 35 Flash Player 9 event strings in optional defaults.
  Активация потока сохраняет передаваемые захваты и изолирует слоты
  владельца. Coco/R записывает 35 строк событий в умолчаниях параметров.
- [Acceptance and remaining work](SWF9_COMPLETION.md#v02199) ·
  [Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#v02199)

### v0.2198 · Shared Loader domains and event targets / Общие домены Loader и цели событий

Several loaded SWFs can publish definitions in one application domain.
LoaderInfo reports intrinsic dimensions and SWF header fields. A delegated
EventDispatcher uses the target's display path while retaining its own
listener table. Workers share graph restoration for captured classes and
arguments. Coco/R folds the eight Math constants in optional defaults.
[Acceptance and remaining work](SWF9_COMPLETION.md#current-series--v02198)

Несколько SWF могут публиковать определения в одном домене. LoaderInfo
возвращает исходные размеры и поля заголовка SWF. EventDispatcher с переданной
целью использует её путь на сцене и сохраняет собственных слушателей.
Потоки одинаково восстанавливают классы в захватах и аргументах. Coco/R
вычисляет восемь констант Math в умолчаниях параметров.
[Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#текущая-серия--v02198)

### v0.2197 · Loader domains and prototype chains / Домены Loader и цепочки прототипов

Loader binds a selected application domain before the first frame.
An outer SWF 9 seek finishes after a removal listener's nested seek.
AVM2 follows authored prototypes and preserves Class tokens in worker
graphs. Coco/R folds numeric defaults.
[Acceptance and remaining work](SWF9_COMPLETION.md#current-series--v02197)

Loader привязывает выбранный домен приложения до первого кадра.
Внешний переход SWF 9 завершается после вложенного перехода из обработчика
удаления. AVM2 учитывает авторские прототипы и сохраняет токены Class в
графах потоков. Coco/R вычисляет числовые умолчания.
[Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#текущая-серия--v02197)

### v0.2196 · Named placements and class results / Именованные размещения и возврат класса

SWF 9 publishes the named child after `added` and clears its field after
`removed`. AVM2 verifies slots reached through a linked class token.
Workers can return class tokens. Coco/R emits built-in numeric constants
as optional defaults. [Acceptance and remaining work](SWF9_COMPLETION.md#current-series--v02196)

SWF 9 записывает именованного потомка после `added` и очищает поле после
`removed`. AVM2 проверяет слоты объекта связанного класса. Потоки возвращают
токены классов. Coco/R записывает встроенные числовые константы в значения
параметров по умолчанию. [Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#текущая-серия--v02196)

### v0.2195 · Seeks and computed members / Переходы и вычисляемые имена

SWF 9 updates native placements during an explicit `enterFrame` seek
and constructs the surviving placement after the broadcast. The verifier
tracks qualified results on known class layouts. Computed keys expose
Object reflection methods. Coco/R links static `internal` from package
functions. [Acceptance and remaining work](SWF9_COMPLETION.md#current-series--v02195)

SWF 9 меняет нативные размещения при явном переходе из `enterFrame`
и строит оставшегося потомка после рассылки. Верификатор учитывает
квалифицированные результаты известных классов. Вычисляемые ключи
открывают методы рефлексии Object. Coco/R связывает статические
`internal` из функций пакета. [Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#текущая-серия--v02195)

### v0.2194 · Native placements and package visibility / Нативные размещения и видимость в пакете

SWF 9 projects selected native placements before `enterFrame`, then
constructs their ActionScript objects. AVM2 checks slots on more statically
known receivers and applies public enumeration flags. A worker can return
an Array subclass whose class is still lazy in the launch domain. Coco/R
emits class-qualified `internal` access within the declaring package.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02194)

SWF 9 проецирует выбранные нативные размещения до `enterFrame`, затем
создаёт их объекты ActionScript. AVM2 проверяет слоты дополнительных
типизированных получателей и учитывает признаки перечисления. Поток
может вернуть подкласс Array, чей класс ещё ленивый в домене запуска.
Coco/R выпускает обращения к статическим `internal` из того же пакета.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02194)

### v0.2193 · SWF 9 frame broadcasts and typed results / Кадровая рассылка и типизированные результаты

Each frame event follows its own registration order. A clip removed during
a natural wrap can run its last selected script. The ABC verifier tracks
named instance layouts in typed values. Array subclasses survive an
`Async.run` round trip. Coco/R emits package-internal instance members and
the results of inherited Array calls.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02193)

Каждое кадровое событие следует своему порядку регистрации. Клип,
который уходит со сцены при переходе по кругу, может выполнить последний
выбранный скрипт. Верификатор ABC учитывает схемы типизированных
экземпляров. Подклассы Array сохраняются при возврате из `Async.run`.
Coco/R выпускает члены экземпляра с доступом внутри пакета и результаты
унаследованных вызовов Array.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02193)

### v0.2192 · SWF 9 playhead and Array subclasses / Кадровая шкала и подклассы Array

`enterFrame` can read the planned frame and its labels before construction.
Sealed Array element scans follow public lookup. AVM2 checks named class
receivers at link time and restores authored Array fields inside worker
snapshots. Coco/R emits inherited Array calls and length access.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02192)

Обработчик `enterFrame` видит выбранный кадр и его метки до построения.
Обход элементов запечатанных Array использует открытый поиск. AVM2
проверяет получателей именованных методов и восстанавливает поля
авторских Array в снимках потоков. Coco/R выпускает вызовы унаследованных
методов Array и обращения к length.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02192)

### v0.2191 · SWF 9 frame reentry and Array inheritance / Повторный вход в кадр и наследование от Array

SWF 9 retains a nested playhead after navigation from `frameConstructed`
and replays eligible first-frame scripts. AS3 dynamic Array subclasses use
native elements and traced authored fields. Coco/R emits the subclass and
its Array superclass constructor in Build and Debug.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02191)

SWF 9 удерживает вложенную шкалу после перехода из `frameConstructed`
и повторно выполняет скрипты первого кадра поздно размещённых клипов.
Динамические подклассы Array используют нативные элементы и отслеживаемые
поля. Coco/R выпускает подкласс и вызов конструктора Array в Build и Debug.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02191)

### v0.2190 · SWF 9 construction order, palette mapping and rest parameters / Порядок построения кадров, палитры и параметры rest

Ordinary SWF 9 placements finish in display order before navigation
requested by their callbacks. AS3 `BitmapData.paletteMap` uses typed palette
lookups and flash-compatible alpha rounding. Build and Debug emit rest
parameters in package functions, constructors, methods and interfaces.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02190)

Обычные размещения SWF 9 завершаются в порядке дерева сцены до переходов,
запрошенных их обработчиками. AS3 `BitmapData.paletteMap` использует
типизированные таблицы и округление альфы по правилам Flash. Build и Debug
выпускают параметры rest в функциях пакета, конструкторах, методах и
интерфейсах. [Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02190)

### v0.2189 — Workspace AS3 sources and mixed inheritance / Исходники AS3 и смешанное наследование

Build and Debug discover unopened package sources, preserve their debug
locations and link source classes through intermediate SWC classes. The
desktop waits for confirmation before closing a dirty MovieClip source.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02189)

Build и Debug находят неоткрытые файлы пакетов, сохраняют их отладочные
координаты и связывают исходные классы через промежуточный класс SWC.
Рабочий стол ждёт подтверждения перед закрытием изменённого исходника
MovieClip.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02189)

### v0.2188 — Protected SWC traits and late seeks / Члены protected из SWC и поздние переходы

Build and Debug link protected fields and methods from SWC archives.
AVM2 follows navigation requested during a late placement callback and
draws persistent TextField selection after focus moves.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02188)

Build и Debug связывают поля и методы protected из SWC. AVM2 применяет
переходы из обработчиков позднего размещения объекта и показывает
выделение TextField после смены фокуса.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02188)

### v0.2187 — Binary interfaces and frame callbacks / Двоичные интерфейсы и обработчики кадров

Build and Debug check binary interface chains from SWC archives. AVM2
orders deferred frame projections, edits TextField selections and restores
worker class scopes.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02187)

Build и Debug проверяют двоичные интерфейсы из нескольких SWC. AVM2
упорядочивает отложенные переходы кадров, редактирует выделение TextField
и восстанавливает классы в областях рабочих потоков.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02187)

### v0.2186 — Binary inheritance and SWF 9 execution / Двоичное наследование и исполнение SWF 9

Build and Debug link source subclasses of binary SWC classes. AVM2 supports
class coercion, restores class aliases inside workers and matches two more
external timeline traces.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02186)

Build и Debug связывают авторские подклассы с двоичными классами из SWC.
AVM2 приводит значения к авторским классам, восстанавливает ссылки на классы
в рабочих потоках и совпадает с эталоном ещё в двух внешних трассах таймлайна.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02186)

### v0.2185 — Instance initialization, SWC dependencies and E4X / Инициализация экземпляров, зависимости SWC и E4X

Build and Debug run computed instance fields before the base constructor
arguments, accept implicit wildcard signatures and select reachable SWC
blocks. AVM2 honors XML and XMLList prototype edits and supports Sprite
dragging. Workers restore built-in class aliases in package and static slots.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02185)

Build и Debug вычисляют поля экземпляра до аргументов конструктора базы,
поддерживают неявный тип `*` и отбирают используемые блоки SWC. Публичные
вызовы XML и XMLList учитывают изменения прототипов. AVM2 поддерживает
перетаскивание Sprite, а рабочие потоки восстанавливают ссылки на встроенные
классы из полей класса и пакета.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02185)

### v0.2184 — Class initialization and linked SWC playback / Инициализация класса и воспроизведение связанных SWC

Build and Debug emit static initialization expressions in declaration
order. AVM2 allows an initializer to refer to its own class while it runs.
The linked inheritance films verify relocated graphics and source stepping.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02184)

Build и Debug выпускают выражения инициализации полей класса в порядке
объявления. AVM2 разрешает обратиться к этому классу из его инициализатора.
Связанные фильмы с наследованием проверяют графику и шаги по исходнику.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02184)

### v0.2183 — Static AS3 members / Статические члены AS3

Native Build and Debug emit class traits for static fields, constants,
accessors and methods. They resolve a class-qualified call from source
or SWC and retain source stops through the call.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02183)

Штатные Build и Debug выпускают поля, константы, аксессоры и методы
в таблице статических членов класса. По имени класса можно вызвать
метод из исходника или SWC и шагнуть в него из отладчика.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02183)

### v0.2182 — E4X prototypes and CDATA / Прототипы E4X и CDATA

AVM2 exposes callable XML and XMLList prototype methods and supports
membership queries for their public members. E4X preserves CDATA markup.
The 16 external XML cases matched in both engines on all six Linux targets
with the [document class setup](SWF9_COMPLETION.md#build-the-external-xml-corpus)
used for the Flex builds.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02182)

AVM2 предоставляет вызываемые методы прототипов XML и XMLList.
Оператор `in` видит их публичные члены. E4X сохраняет разметку CDATA.
Трассы всех 16 внешних тестов XML совпали в обоих режимах на шести
целевых архитектурах Linux с [настройкой класса документа](SWF9_COMPLETION.ru.md#build-the-external-xml-corpus)
для сборки Flex.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02182)

### v0.2181 — AS3 class types / Классовые типы AS3

Build and Debug preserve qualified class and interface types in ABC.
The compiler binds named source and SWC types and emits `as` and `is`.
The matching Flex project ran in both engines on all six Linux targets.
[Acceptance and open SWF 9 work](SWF9_COMPLETION.md#current-series--v02181)

Build и Debug сохраняют в ABC полные имена классов и интерфейсов.
Компилятор связывает ссылочные типы из исходников и SWC и выпускает
`as` и `is`. Эталонный проект Flex прошёл в обоих режимах на всех шести
целевых архитектурах Linux.
[Приёмка и открытые задачи SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02181)

### v0.2180 — Integer AS3 signatures and open namespaces / Целочисленные сигнатуры AS3 и поиск в открытых пространствах

Build and Debug preserve `int` and `uint` signatures, typed assignment
and void package calls. Unqualified instance lookups resolve accessible
traits from `use namespace` and report ambiguities at the source use.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02180)

Build и Debug сохраняют сигнатуры `int` и `uint`, типизированную
запись и вызовы функций пакета void. Поиск членов экземпляра через
`use namespace` учитывает область видимости и выдаёт диагностику в
позиции неоднозначного обращения.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02180)

### v0.2179 — Typed AS3 fields, results and namespace traits / Типы полей и результатов AS3 и пространства имён

Build and Debug preserve field, accessor and return types in ABC. Instance
members can have custom namespace URIs, including inherited overrides and
bound frame callbacks. Both FlashVM engines played the exports on six ports.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02179)

Build и Debug сохраняют в ABC типы полей, аксессоров и результатов.
Пользовательские пространства имён работают для членов экземпляров,
переопределений и связанных обработчиков кадра. Сборки прошли в обоих
режимах FlashVM на шести портах.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02179)

### v0.2178 — Typed AS3 parameters and XML edits / Типы параметров AS3 и правка XML

Native Build and Debug emit typed `Boolean`, `String` and `*` parameters
with optional literals. E4X resolves wildcard namespaces and compiles
writes and `delete` through the selected name. Reflective class lookup
initializes the declaring script before obtaining its class object.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02178)

Штатные Build и Debug выпускают типы параметров `Boolean`, `String` и `*`
с литеральными умолчаниями. E4X разрешает выборки `*::` и компилирует запись
и `delete` по выбранному имени. Поиск класса через рефлексию запускает
объявляющий скрипт перед чтением объекта класса.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02178)

### v0.2177 — Computed E4X names and fixed slots / Вычисляемые имена E4X и фиксированные слоты

Native Build and Debug evaluate tag and attribute names in E4X literals,
including names held in `const` String bindings. Package and class declarations
supply the lexical namespace sets for XML selection. The verifier tracks
scalar reads from known fixed slots.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02177)

Штатные Build и Debug вычисляют имена тегов и атрибутов в литералах E4X,
в том числе из строковых констант. Объявления в пакете и классе задают
наборы пространств для выборок XML. Верификатор учитывает скалярный результат
чтения известного фиксированного слота.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02177)

### v0.2176 — XML literals and namespace sets / Литералы XML и наборы пространств

Native Build and Debug use the shared Coco/R markup reader for XML and
XMLList literals. Substitutions retain their XML position. ABC carries
lexical namespace sets and the method's default XML namespace. The verifier
recognizes the fixed slot of a named catch scope.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02176)

Нативные Build и Debug используют общий разбор Coco/R для литералов XML и
XMLList. Подстановки учитывают своё положение в разметке. ABC содержит
наборы лексических пространств и пространство XML по умолчанию для метода.
Верификатор учитывает фиксированный слот именованного перехвата.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02176)

### v0.2175 — Native E4X expressions / Нативные выражения E4X

Dis IDE Build and Debug compile XML and XMLList construction and computed
E4X reads, writes and calls. Namespace queries and serialization preserve
expanded names across prefix changes. The verifier checks fixed slots on
known initializer and activation layouts.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02175)

Build и Debug в Dis IDE собирают конструкторы XML и XMLList, чтение,
запись и вызовы через выражения E4X. Запросы пространств и сериализация
учитывают сохранённые полные имена после смены префикса. Верификатор
проверяет фиксированные слоты по схемам инициализатора и активации.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02175)

### v0.2174 — Qualified globals and E4X / Квалифицированные глобалы и E4X

Runtime-qualified reads, writes and calls resolve published script traits
across ABC blocks. E4X uses namespace sets for selection and edits. The ABC
verifier combines possible receiver types before checking fixed slots. The
FIR backend emits computed public property access.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02174)

Чтение, запись и вызов по вычисляемому имени ищут видимые объявления между
блоками ABC. Выборки E4X учитывают набор пространств при чтении и правке.
Верификатор ABC объединяет возможные типы на стыках ветвей перед проверкой
слотов. Генератор FIR выпускает доступ к публичному свойству по ключу.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02174)

### v0.2173 — ABC namespace sets / Наборы пространств имён ABC

AVM2 keeps the namespace candidates for computed names. Instance and class
traits resolve before public dynamic properties. For literal and computed
names, the closest declaration in the inheritance chain takes precedence.
Two distinct declarations at the same level raise TypeError 1008.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02173)

AVM2 сохраняет набор пространств для вычисляемого имени и сначала ищет
объявленный член экземпляра или класса. При обращении по буквальному или
вычисляемому имени выигрывает ближайшее объявление в цепочке наследования.
Два совпадения на одном уровне вызывают TypeError 1008.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02173)

### v0.2172 — Closed SWF contours and computed super names / Замкнутые контуры SWF и вычисляемые имена super

The shared scene linker rounds absolute coordinates before encoding SWF edges.
A thin curved contour with fractional points keeps its fill through export.
AVM2 resolves runtime namespace and property operands from the lexical base in
`getsuper`, `setsuper`, `callsuper` and `callsupervoid`.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02172)

Общий линкер сцен округляет абсолютные координаты перед записью рёбер SWF.
Тонкий криволинейный контур с дробными координатами сохраняет заливку.
AVM2 ищет свойства и методы по динамическому пространству и имени с базы
класса, объявившего выполняемый метод.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02172)

### v0.2171 — Debugger windows and E4X bindings / Окна отладчика и пространства E4X

Debug Start uses the open MovieClip AS2 drafts and opens Source, Watch and
Output. The left shelf and minimap reveal each floating debugger window.
The authored XML and ABC fixture exercises rebinds, attribute QName keys,
filtered writes, String calls and lexical lookup across the six port builds.
[SWF 9 acceptance](SWF9_COMPLETION.md#current-series--v02171)

Debug → Start использует открытые черновики AS2 MovieClip и открывает
Source, Watch и Output. Левая полка и миникарта показывают окна отладки.
Проверка XML и ABC на шести архитектурах охватывает переназначение префиксов,
QName атрибутов, правку выборок, вызовы String и поиск имён в области класса.
[Приёмка SWF 9](SWF9_COMPLETION.ru.md#текущая-серия--v02171)

### v0.2170 — MovieClip drafts in Test and persistent scene debugging / Черновики в Test и отладка сцены

Test captures open MovieClip drafts from their owner workers and compiles
them into the temporary scene. The regression checks successive angles and
the displayed bitmap for a one-frame clip, then restarts with a new draft
and verifies that a compiler diagnostic reaches Test Movie.
[Authoring guide](../../ide/MOVIECLIP-AUTHORING.md#apply-a-script) ·
[Paired playback check](../../ide/tests/check_movie_test_rotation.py)

Scene tabs change only the palette. The paired debugger check starts from
the right shelf and verifies that switching to Movie and moving the desktop
viewport preserve the paused guest, Debug Movie, Watch and source tabs. It
clicks the source gutter to reject a blank line and to set and remove a valid
breakpoint, then checks Continue and Step in the toolbar.
[Debugger check](../../ide/tests/check_movie_debug_session.py)

Test читает открытые черновики MovieClip из их потоков и компилирует их во
временную сцену. Проверка измеряет последовательные углы и показанный растр
однокадрового клипа, затем перезапускает просмотр с новым черновиком и
проверяет показ ошибки компиляции в Test Movie.
[Руководство](../../ide/MOVIECLIP-AUTHORING.ru.md#применить-скрипт)

Вкладки Scene меняют вид палитры. Проверка запускает отладку с правой полки и
проверяет сохранение остановки, Debug Movie, Watch и вкладок исходника при
переходе в Movie и прокрутке рабочего стола. Нажатиями на поле строк она
проверяет отказ для пустой строки, постановку и снятие рабочей точки,
затем выполняет Continue и Step с панели отладчика.
[Проверка отладчика](../../ide/tests/check_movie_debug_session.py)

### v0.2169 — E4X selection origins and attribute names / Источники выборок и имена атрибутов E4X

Attribute renaming retains the XML wrapper. An indexed write can create a
missing named attribute, and a named or indexed write can resolve a chain of
direct child selections before publishing the edit.
[Acceptance](SWF9_COMPLETION.md#current-series--v02169)

Переименование атрибута сохраняет обёртку XML. Запись по индексу создаёт
недостающий именованный атрибут, а присваивание по имени или индексу
разрешает цепочку прямых выборок детей перед публикацией правки.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02169)

### v0.2168 — Live E4X selections / Живые выборки E4X

Attribute selections retain identity through value changes. XMLList supports
named deletion across elements, indexed extension of direct named selections
and normalization of top-level text entries. The paired Build diagnostic test
confirms discard after its typing check. [Acceptance](SWF9_COMPLETION.md#current-series--v02168)

Выбранный атрибут сохраняет идентичность при записи нового значения. XMLList
поддерживает удаление по имени из нескольких элементов, дописывание в прямую
именованную выборку и нормализацию текстовых записей. Парная проверка Build
подтверждает выход без сохранения после проверки ввода.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02168)

### v0.2167 — MovieClip source close and E4X tree edits / Закрытие исходника MovieClip и правка дерева E4X

Source replies retain their syntax language through close confirmation.
E4X supports ordered child edits, renaming, XMLList indices and text
normalization. [Acceptance](SWF9_COMPLETION.md#current-series--v02167)

Ответы потока сохраняют язык подсветки при подтверждении закрытия.
E4X поддерживает порядок детей при вставке и замене, переименование,
индексы XMLList и нормализацию текста.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02167)

### v0.2166 — E4X settings and retained nodes / Настройки E4X и сохраняемые узлы

AVM2 supports the static XML settings, retained comments and processing
instructions, compact and indented output, and namespace declaration
inspection and edits. [Acceptance](SWF9_COMPLETION.md#current-series--v02166)

AVM2 поддерживает статические настройки XML, хранение комментариев и
инструкций обработки, компактную и форматированную запись и изменение
объявлений пространств имён. [Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02166)

### v0.2165 — AVM2 qualified names and E4X edits / Квалифицированные имена AVM2 и изменения E4X

Runtime Namespace and QName operands select traits and XML nodes. E4X
supports frame defaults, qualified predicates, attribute updates and named
child replacement and deletion. [Acceptance](SWF9_COMPLETION.md#current-series--v02165)

Операнды Namespace и QName со стека выбирают трейты и XML-узлы. E4X
поддерживает пространство кадра, квалифицированные фильтры, запись атрибутов
и замену и удаление детей по имени. [Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02165)

### v0.2164 — Complete Player 9 definition lookup / Поиск всех определений Player 9

All 263 catalogue definitions resolve. Optional host services exercise
printing, heap diagnostics and authoring. Binary streams handle 61
character sets. [Acceptance](SWF9_COMPLETION.md#current-series--v02164)

Разрешаются все 263 определения каталога. Необязательные службы хоста
подключают печать, диагностику кучи и авторские операции. Двоичные потоки
поддерживают 61 кодировку. [Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02164)

### v0.2163 — Player 9 Proxy, binary sockets and weak listeners / Proxy, двоичные сокеты и слабые подписки Player 9

Five definitions connect dynamic Proxy dispatch, binary Socket transport,
weak event closures and the redraw diagnostic to the existing VM.
[Acceptance](SWF9_COMPLETION.md#current-series--v02163)

Пять определений подключают динамические операции Proxy, двоичный Socket,
слабые замыкания событий и контур обновления к существующим механизмам VM.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02163)

### v0.2162 — Player 9 video, static text and AMF3 / Видео, статический текст и AMF3 Player 9

Nine definitions cover Video, authored text and guest AMF3 serialization.
[Acceptance](SWF9_COMPLETION.md#current-series--v02162)

Девять определений покрывают Video, авторский текст и пользовательскую сериализацию AMF3.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02162)

### v0.2161 — Player 9 data, media and diagnostics / Данные, медиа и диагностика Player 9

Thirty-four definitions connect XML, storage, VFS data, media,
reflection and diagnostic controls to the VM services.
[Acceptance](SWF9_COMPLETION.md#current-series--v02161)

Тридцать четыре определения подключают XML, хранилище, загрузку
из VFS, медиа, рефлексию и диагностику к службам VM.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02161)

### v0.2160 — Player 9 host and sampler APIs / API хоста и профилировщика Player 9

Thirty-three native definitions add namespaces and domain lookup,
context menus, host input and system bindings, and VM sampling.
[Acceptance](SWF9_COMPLETION.md#current-series--v02160)

Тридцать три нативных определения добавляют пространства имён, поиск
в доменах, контекстное меню, системные привязки и профилировщик VM.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02160)

### v0.2159 — Player 9 records, events and functions / Записи, события и функции Player 9

Thirty-two new native definitions cover configuration records, events,
IEventDispatcher, URLVariables and string utilities. Sixteen existing
functions and constants become accessible through reflective lookup.
[Acceptance](SWF9_COMPLETION.md#current-series--v02159)

Тридцать два новых нативных определения покрывают записи настроек,
события, IEventDispatcher, URLVariables и строковые функции.
Шестнадцать уже реализованных функций и констант доступны через рефлексию.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02159)

### v0.2158 — Player 9 definitions / Определения Player 9

Twenty-seven more Player 9 definitions resolve from AS3. Thirteen option
classes expose 54 constants. Six Error subclasses and eight event subclasses
support constructors and type checks. Loader I/O errors participate in the
TextEvent and ErrorEvent hierarchy.
[Acceptance](SWF9_COMPLETION.md#current-series--v02158)

Из AS3 доступны ещё 27 определений Player 9. Тринадцать классов содержат
54 константы. Шесть подклассов Error и восемь подклассов событий
поддерживают конструкторы и проверки типов. Ошибки ввода-вывода Loader
участвуют в иерархии TextEvent и ErrorEvent.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02158)

### v0.2157 — Player 9 display options / Параметры сцены Player 9

Ten classes provide 48 constants through static imports and reflection.
AS3 and native IDE builds use `DisplayObject.blendMode` with the SWF renderer.
[Acceptance](SWF9_COMPLETION.md#current-series--v02157)

Десять классов предоставляют 48 констант через статический импорт и рефлексию.
AS3 и нативные сборки IDE используют `DisplayObject.blendMode` через отрисовщик SWF.
[Приёмка](SWF9_COMPLETION.ru.md#текущая-серия--v02157)

### v0.2156 — Embedded Font and constructor navigation / Встроенные шрифты и переходы из конструктора

AS3 can inspect linked DefineFont2/3 outlines and register them for text in
other movies of the same context. The nine external timeline checks include
constructor navigation and a named child at depth zero. Coco/R emits reads
of `MovieClip.currentLabel` and `currentFrameLabel`.
[Acceptance and open work](SWF9_COMPLETION.md#current-series--v02156)

AS3 читает свойства шрифтов DefineFont2/3 и регистрирует их для текста в
других фильмах того же контекста. Девять внешних проверок таймлайна включают
переход из конструктора и именованный клип на глубине 0. Coco/R генерирует
чтение `MovieClip.currentLabel` и `currentFrameLabel`.
[Приёмка и открытые задачи](SWF9_COMPLETION.ru.md#текущая-серия--v02156)

### v0.2147 — Authored SimpleButton states / Состояния авторской кнопки

The SWF 9 fixtures exercise authored state identity, replacement, hit testing
and transition audio. From the repository root, build the AGG profile and
measure process CPU time per MOVE across 10,000 alternating points inside
and outside the hit area. The fixture runs both interpreter and JIT modes.

Проверки SWF 9 охватывают идентичность и замену авторских состояний, попадание
и звуковые переходы. Из корня репозитория соберите профиль AGG и измерьте
процессорное время на MOVE для 10 000 перемещений между точками внутри и вне
области попадания. Проверка запускает интерпретатор и JIT.

```sh
cmake -S flashVM -B build/button -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs"
cmake --build build/button --target flashvm_tests_avm2_button \
  flashvm_tests_avm2_simple_button flashvm_tests_swf_button_sound
ctest --test-dir build/button --output-on-failure \
  -R '^flashvm_tests_(avm2_(simple_)?button|swf_button_sound)$'
build/button/flashvm_tests_avm2_button --pointer-benchmark
```

The three button fixtures passed on native x86-64 and on x86, ARMv7, ARM64,
RV32 and RV64 with Zig 0.15.2 and QEMU 10.0.13. The Dis IDE worker exported
Build and Debug ABC in interpreter and JIT modes. The AVM2 cell and interface
fixtures and the mixed RPC fixture passed 12 paired runs over a socket pair
and TCP. On this x86-64 host, median CPU time across three runs was 33.4 µs
per MOVE in the interpreter and 24.1 µs in JIT mode.

Три теста кнопок прошли на нативном x86-64 и на x86, ARMv7, ARM64, RV32 и
RV64 с Zig 0.15.2 и QEMU 10.0.13. Штатный обработчик сборки Dis IDE выпустил
ABC для Build и Debug в интерпретаторе и JIT. Проверки ячеек и интерфейсов
AVM2 и смешанного RPC прошли 12 парных прогонов через пару сокетов и TCP.
На этом хосте x86-64 медиана трёх замеров составила 33,4 мкс CPU на MOVE
в интерпретаторе и 24,1 мкс в режиме JIT.

[SimpleButton](avm2-display/SimpleButton.md) · [SimpleButton на русском](avm2-display/SimpleButton.ru.md) ·
[Linux ABI matrix](CROSS_LINUX_ZIG.md#run-avm2-and-background-gc-under-qemu)


## v0.2653 — Background text viewport preparation / Фоновая подготовка соседних экранов текста

One detached worker per FlashVM context can prepare up to three neighboring
viewports along each direction for axis-aligned AGG multiline fields with
pixel-aligned clips. The work queue keeps the most recent pending request.
The worker owns immutable layout and ink ranges. Foreground paint searches
the separate lookahead cache on a miss and promotes matching coverage.
The native regression checks transitions along both axes against direct pixels.

Один независимый поток контекста FlashVM может готовить до трёх экранов
в каждом направлении для многострочных полей AGG с выровненной по осям и
пикселям рамкой. Очередь хранит последний ожидающий запрос. Поток удерживает
неизменяемую раскладку и диапазоны цвета. При промахе основной кэш проверяет
отдельный кэш подготовки и принимает совпавший растр. Нативный тест сверяет
пиксели с прямой отрисовкой при переходах по обеим осям.

[Lookahead renderer / Фоновый растер](../src/render/movie_raster_text_halo.inc) ·
[Pixel fixture / Проверка пикселей](../tests/raster_text_rows_probe.inc)

## v0.2652 — Retained text row coverage / Кэш покрытия строк текста

Visible text capture searches the line baselines with allowance for glyph
overhang and decorations. A layout shares immutable outlines for repeated
glyphs of the same font. Detached AGG paint reuses coverage of disjoint rows
between captures and can rasterize missing rows on native workers. Desktop
pane batches keep painter order when the workers finish. Offscreen prefetch,
individual glyph bitmaps and native selection dragging remain open.

При записи видимого текста поиск по базовым линиям учитывает выступающие
глифы и оформление. Повторы глифа одного шрифта используют общий
неизменяемый контур. При выводе в AGG непересекающиеся строки используют
готовое покрытие между кадрами, а при промахах работа может идти в нативных
потоках. Панели стола накладываются в порядке рисования. Упреждающая
растеризация за пределами экрана, битмапы отдельных глифов и нативное
перетаскивание выделения остаются открытыми задачами.

[Code editor](../../ide/CODE-EDITOR.md#indexing-and-latency) ·
[Редактор кода](../../ide/CODE-EDITOR.ru.md#индекс-и-отклик) ·
[Pixel fixture / Проверка пикселей](../tests/raster_text_rows_probe.inc)

## v0.2050 — Incremental desktop camera motion

Panning in paired Dis IDE shifts the cached table image during the gesture.
The raster worker draws exposed strips and composites the stationary shelves.
Normal painting resumes when the camera settles.

При прокрутке парной Dis IDE сдвигается сохранённый растр стола. Рабочий поток
дорисовывает открывшиеся полосы и накладывает неподвижные полки. После остановки
камеры выполняется штатная отрисовка.

[Desktop motion](../../ide/DESKTOP-GLASS-MOTION.md) ·
[Движение стола](../../ide/DESKTOP-GLASS-MOTION.ru.md) ·
[Pixel comparison / Сверка пикселей](../tests/raster_mask_cache.cpp)

## v0.2047 — Live MovieClip tree in Debug Movie

Dis IDE can outline a live MovieClip, isolate its last rendered subtree,
open the current frame script and return through its clip history. The
workspace VFS supplies external SWFs and matching SWD sidecars to the
same guest and source tab stack.

В Dis IDE можно выделить живой MovieClip рамкой, отдельно показать его
последнее отрисованное поддерево, открыть скрипт кадра и вернуться по
истории переходов. VFS рабочего пространства передаёт внешние SWF и
подходящие SWD тому же гостю и в ту же стопку исходников.

[Debugger guide / Справка отладчика](../../ide/DEBUGGER.md) ·
[Paired regression / Проверка IDE](../../ide/tests/check_movie_tree.py)

## v0.2046 — Multiple SWD maps in one debugger context

FlashVM keeps maps for different canonical SWFs in one catalog. The regression
uses the same module number and path in both maps, then sets and steps through
points in the main movie and a movie opened by `loadMovie`.

FlashVM хранит карты разных канонических SWF в одном каталоге. Проверка
использует один номер модуля и путь в обеих картах, ставит точки и выполняет
шаги в основном фильме и в фильме, открытом через `loadMovie`.

[SWD guide / Справка по SWD](SWD_DEBUGGING.md) ·
[Paired regression / Проверка подключения](../../ide/tests/check_multiple_swd.py)

## v0.2045 — SWD locations for MovieClip and Button events

Imported ClipActions and authored Button actions keep their canonical SWF
offsets. The regression dispatches different KeyPress selectors to identical
bytecode and checks a source breakpoint and step in the second handler in
both engines.

Импортированные ClipActions и действия авторских кнопок сохраняют смещения
в каноническом SWF. Проверка доставляет разные KeyPress в обработчики с
одинаковым байткодом и проверяет точку и шаг во втором обработчике в
интерпретаторе и JIT.

[SWD guide / Справка по SWD](SWD_DEBUGGING.md) ·
[Input regression / Проверка ввода](../tests/swd_events.inc)

## v0.2044 — Late SWD attachment to imported timelines

Separate SWFs with retained frame actions can match a later SWD attachment.
The regression imports two builds with the same DebugID, checks a breakpoint
and step in the matching root and sprite timelines, and checks reclamation
of images after collecting their action strings.

Действия кадров отдельно импортированного SWF сохраняют привязку для
позднего подключения SWD. Проверка импортирует два файла с одним DebugID,
проверяет точку и шаг на шкалах корня и спрайта подходящего фильма и
проверяет освобождение образов после сборки строк действий.

[SWD guide / Справка по SWD](SWD_DEBUGGING.md) ·
[Timeline regression / Проверка кадров](../tests/swd_timeline.inc)

## v0.2043 — SWD locations for identical frame actions

The SWF importer preserves the exact offsets of frame actions and initializers.
The SWD test sets a breakpoint in the second of two identical frames after
importing the main timeline, then checks the stop and step in both engines.

Загрузчик SWF сохраняет точные смещения действий кадров и инициализаторов.
Проверка ставит точку во втором из двух одинаковых кадров после загрузки
основной шкалы и проверяет остановку и шаг в обоих движках.

[SWD guide / Справка по SWD](SWD_DEBUGGING.md) ·
[Timeline regression / Проверка кадров](../tests/swd_timeline.inc)

## v0.1986 — AVM1 source breakpoints and stepping

The paired debugger sets and clears breakpoints at SWD lines. Step and
Next use mapped lines in the interpreter and JIT. The native integration
test covers a Unicode source path, an unmapped line, a stale stop ID and
an explicit breakpoint inside a call during Next.

Парный отладчик ставит и снимает точки по строкам SWD. Step и Next
используют карту строк в интерпретаторе и JIT. Проверка на штатном плеере
включает путь Unicode, строку без карты, устаревший номер остановки и
явную точку внутри вызова при Next.

[IDE debugger](../../ide/DEBUGGER.md) · [Отладчик IDE](../../ide/DEBUGGER.ru.md) ·
[Styx fixture](../../lib/styxrpc/tests/flashvm/native_debug.b)

## v0.1979 — Native motion for floating MovieClip code windows

The paired renderer has a separate movable band for floating code windows.
It translates the captured tile during pointer motion and commits its local
position at release. The other window band can be raised independently.
Opening a code window publishes its hit geometry with the scene so the first
title press can capture the displayed tile.

В парном растере выделен подвижный слой плавающих окон кода. При движении
указателя он сдвигает захваченную плитку, при отпускании фиксирует локальное
положение. Другие окна поднимаются внутри своего слоя.
При открытии окна кода геометрия ввода публикуется вместе со сценой, и первое
нажатие на заголовок захватывает уже показанную плитку.

[Source editor](../../ide/CODE-EDITOR.md) · [Редактор исходников](../../ide/CODE-EDITOR.ru.md) ·
[SDL drag regression / Проверка переноса через SDL](../../ide/tests/check_movieclip_authoring.py)

## v0.1937 — Complete nested MovieClip editing

MovieClips use independent layers, keys, labels and source. **Back** restores
an enclosing edit cursor. Grouping a button retains its authored target scope.
Closing an edited source window offers Apply, Discard and Keep Editing. Library
removal shows all structural references and deletes them in one undoable edit.

У MovieClip собственные слои, ключи, метки и скрипты. **Back** восстанавливает
курсор родительского таймлайна. При группировке кнопка сохраняет область
перехода. При закрытии черновика можно применить или сбросить код либо
продолжить редактирование. Библиотека показывает ссылки и удаляет их одной
отменяемой правкой.

[Guide](../../ide/MOVIECLIP-AUTHORING.md) · [Руководство](../../ide/MOVIECLIP-AUTHORING.ru.md) ·
[Saved timeline and standalone SWF checks](../../ide/tests/check_movieclip_timeline.py)

## v0.1936 — Author MovieClip definitions and scripts in the paired IDE

The SVG context menu groups selected artwork in the library and can open a
movable AS2 source window for the definition. The library separates artwork
editing, source, display name and linkage ID. Placed copies share one sprite
script and each receives its own MovieClip as `this`. Saving the SVG retains
the source and linking the SWF exports the ID for `attachMovie`.

Контекстное меню SVG собирает выделенные фигуры в библиотеку и открывает
перемещаемое окно исходника AS2. У рисунка, кода, имени и ID отдельные
команды. Размещённые экземпляры выполняют общий скрипт со своим MovieClip
в `this`. SVG сохраняет исходник, а SWF экспортирует ID для `attachMovie`.

[Guide](../../ide/MOVIECLIP-AUTHORING.md) · [Руководство](../../ide/MOVIECLIP-AUTHORING.ru.md) ·
[Paired and standalone checks](../../ide/tests/check_movieclip_authoring.py)

## v0.1931 — Illustrated editor tutorials and responsive input

The right shelf opens **Help → Tutorials** in the existing Help pane. The
English and Russian Markdown lessons have separate entries for drawing,
objects, nodes, layers, timeline, library and movie controls. The portable
IDE draws the bundled SVG illustrations as MovieClip vectors.

The source editor submits only the changed pane for painting, including a
maximized pane. Workspace fields keep typing local and submit the final value
on Enter. A local focus change mirrors the pane identity and receives a
short ticket acknowledgement.

На правой полке **Help → Tutorials** открывает уроки в окне справки.
Английские и русские уроки Markdown описывают отдельно рисование, правку
объектов и узлов, слои, таймлайн, библиотеку и команды ролика. IDE рисует
встроенные схемы SVG как векторы MovieClip.

Редактор исходников передаёт на отрисовку изменённую панель, в том числе
развёрнутую. Ввод в поля рабочего пространства остаётся локальным до
Enter. При смене фокуса передаётся номер окна и приходит краткое
подтверждение с билетом.

[Tutorials](../../ide/tutorials/README.md) · [Уроки](../../ide/tutorials/README.ru.md)

## v0.1930 — Expand vector authoring and shape animation

The SVG editor can select and transform sets of objects or anchors, construct
cubic paths, join open ends and combine filled contours. Independent paint,
opacity and a two-color gradient survive SVG and SWF. Ordinary SVG groups,
transforms, arcs and real coordinates normalize into editable paths. Library
definitions open in the drawing pane, layers can be locked and Shape keys
sample editable geometry for playback and export.

Редактор SVG выделяет и преобразует группы фигур или опор, строит кубические
пути, соединяет концы и выполняет булевы операции. Независимые цвета,
непрозрачность и двухцветный градиент сохраняются в SVG и SWF. Группы,
преобразования, дуги и дробные координаты обычного SVG переводятся в
редактируемые пути. Символы открываются на листе, слои можно блокировать,
а ключи Shape строят промежуточную геометрию для просмотра и экспорта.

[Vector editor](../../ide/VECTOR-EDITOR.md) · [Векторный редактор](../../ide/VECTOR-EDITOR.ru.md)

## v0.1929 — Preserve SVG node constraints and cuts

Smooth and Sym adjust both cubic handles during a drag. Cut preserves the
original segments and the object ID. Open subpaths and their remaining join
modes survive save, reopen and clipboard validation.

Smooth и Sym перемещают обе ручки Безье во время перетаскивания. Cut
сохраняет исходные сегменты и ID объекта. Открытые подконтуры и оставшиеся
режимы узлов сохраняются при записи, открытии и проверке буфера обмена.

[Edit nodes](../../ide/NODE-TOOLS.md#nodes-in-the-svg-editor) ·
[Правка узлов](../../ide/NODE-TOOLS.ru.md#узлы-в-редакторе-сцен)

## v0.1928 — Set SVG movie timing

The Movie tab edits integer FPS and a minimum running length. Held exposures
can extend to that minimum, and the full authored timeline can extend beyond
it. The SVG retains both values for Undo, reload, preview and SWF export.
Legacy scenes use 12 FPS and their authored length.

Вкладка Movie задаёт целую частоту кадров и минимальную длину ролика.
Экспозиции удерживаются до заданного минимума, а авторские кадры могут
продлить ролик дальше. SVG сохраняет значения для истории правок, открытия,
проигрывания и экспорта SWF. Старые сцены используют 12 кадров/с и авторскую длину.

[Set the movie timing](../../ide/SCENE-AUTHORING.md#set-the-movie-timing) ·
[Настройка темпа ролика](../../ide/SCENE-AUTHORING.ru.md#настройка-темпа-ролика)

## v0.1927 — Preview adjacent SVG frames with onion skin

Each SVG timeline can tint the previous and next frame red and blue. The
document worker samples visible layers and tween poses for the current editing
revision. The owner draws the guide above static artwork and clips it with the
camera. Playback suspends the guide, and SVG and SWF use the authored content.

Таймлайн SVG показывает соседние кадры красным и синим. Поток документа
вычисляет видимые слои и позы интерполяции для текущей ревизии. Интерфейс
показывает подсветку поверх рисунка и обрезает её по области камеры. При
проигрывании подсветка скрыта, а SVG и SWF используют авторское содержимое.

[See the adjacent frames](../../ide/SCENE-AUTHORING.md#see-the-adjacent-frames) ·
[Подсветка соседних кадров](../../ide/SCENE-AUTHORING.ru.md#подсветка-соседних-кадров)

## v0.1926 — Move and duplicate timeline keys

Key drags move single-layer exposures. Ctrl-drag copies them, and holding
beside the row pages the ruler. The document validates the starting revision,
protects the first and occupied keys, and records each accepted drop in Undo.
Stop and motion flags follow the key. Labels and ActionScript stay at their
frame numbers.

Перетаскивание переносит ключ в пределах слоя, а Ctrl создаёт копию.
Удержание у края дорожки перелистывает шкалу. Документ проверяет исходную
ревизию, сохраняет первый и занятые ключи и записывает принятую операцию
в Undo. Остановки и флаги интерполяции следуют за ключом, а метки и
ActionScript остаются на своих номерах кадров.

[Move or duplicate a key](../../ide/SCENE-AUTHORING.md#move-or-duplicate-a-key) ·
[Перенос и дублирование ключа](../../ide/SCENE-AUTHORING.ru.md#перенос-и-дублирование-ключа)

## v0.1925 — Edit SVG scenes on a multilayer timeline

Timeline shows the visible page of frames for all scene layers. A cell
selects its layer and frame in one document command. Dragging the ruler
scrubs the active layer's playhead, with adjacent pending seeks coalesced
in document order. The grid marks keys, blank keys, motion, stops, frame
labels and ActionScript. The palette fits its row count to the viewport.

Timeline показывает страницу кадров всех слоёв сцены. Ячейка выбирает свой
слой и кадр одной командой документа. Перетаскивание по шкале перемещает
курсор активного слоя, а соседние ожидающие переходы объединяются с
сохранением очереди документа. Сетка отмечает ключи, пустые ключи,
интерполяцию, остановки, метки и ActionScript. Высота палитры зависит от окна.

[Layered timeline](../../ide/SCENE-AUTHORING.md#animate-with-layers-and-keys) ·
[Слои и кадры](../../ide/SCENE-AUTHORING.ru.md#слои-и-ключевые-кадры)

## v0.1924 — Float the SVG scene controls above their editor

Each SVG editor opens with a movable Scene palette above its drawing window.
Its title drag changes only the palette position. Closing the editor retires
that companion. Layers, Timeline, Library and Movie share the IDE's button
style and use screen-space hit testing independent of the drawing camera.

У каждого SVG-редактора открывается подвижная палитра Scene поверх его
окна. Перенос за заголовок меняет положение палитры. Закрытие редактора
убирает его палитру. Кнопки Layers, Timeline, Library и Movie используют
стиль IDE, а их попадания вычисляются в экранных координатах.

[Scene authoring](../../ide/SCENE-AUTHORING.md) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md)

## v0.1923 — Name timeline frames in SVG scenes

Timeline labels identify frames for ActionScript and for the Movie tab's
Button command. Label edits support Undo, survive SVG reopening and are
written as FrameLabel tags in test and exported SWFs. A label can extend
the movie through a held exposure with no key or action.

Метки таймлайна задают кадры для ActionScript и команды Button на вкладке
Movie. Правки меток входят в историю Undo, сохраняются при открытии SVG
и записываются тегами FrameLabel в тестовый и экспортированный SWF.
Метка может продлить ролик до кадра без ключа и скрипта.

[Frame labels](../../ide/SCENE-AUTHORING.md#name-a-frame) ·
[Метки кадров](../../ide/SCENE-AUTHORING.ru.md#метки-кадров)

## v0.1922 — Edit frame ActionScript in the scene editor

F9 and Edit AS2 open the selected frame's source in a multiline editor with
syntax highlighting and local history. Apply compiles the ordered draft
and commits it as one scene edit. Apply & Test runs the accepted revision.
Compiler refusal retains the draft and reports the source line when known.
The SVG stores the accepted UTF-8 bytes.

F9 и Edit AS2 открывают исходник выбранного кадра в многострочной панели
с подсветкой и локальной историей. Apply проверяет черновик и применяет
его одной правкой сцены. Apply & Test запускает принятую ревизию.
При отказе компиляции черновик остаётся открыт с сообщением и номером
строки, если он известен. SVG хранит точные принятые байты UTF-8.

[Scene authoring](../../ide/SCENE-AUTHORING.md#run-a-script-on-a-frame) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md#скрипт-на-кадре)

## v0.1921 — Test scripted movies inside the scene editor

Movie Test and Ctrl+Enter compile the same ordered SVG snapshot as
export. A private FlashVM context runs the SWF with its own timeline and
globals. The pane presents copied frames and maps primary pointer events
to the movie. Exit or Escape restores the edit view, and a guest execution
failure returns to the same usable editor.

Movie Test и Ctrl+Enter собирают тот же снимок SVG, что и экспорт.
Ролик исполняется в отдельном контексте FlashVM со своими таймлайном и
глобальными переменными. Панель показывает копии кадров и передаёт
события указателя. Выход или Esc возвращает к правкам, а отказ скрипта
оставляет редактор доступным.

[Scene authoring](../../ide/SCENE-AUTHORING.md#run-a-script-on-a-frame) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md#скрипт-на-кадре)

## v0.1920 — Author ActionScript for scene frames

The SVG editor accepts a checked AS2 source file for each movie frame,
marks the script on the timeline and persists its original bytes in the
SVG. Frame source can be copied out for editing, cleared or restored through
Undo. Export compiles portable AVM1 on a detached task and runs it in SWF
after placing that frame's named instances. The paired acceptance test
reopens the SVG, compares byte-identical exports and verifies a named clip's
movement and mouse handler in the standalone movie.

Редактор SVG принимает проверенный исходник AS2 для кадра, отмечает
его на таймлайне и хранит исходные байты в SVG. Код можно извлечь
для правок, удалить или восстановить через Undo. Экспорт компилирует
переносимый AVM1 в отдельной задаче. В SWF он исполняется после
размещения именованных экземпляров кадра. Проверка повторно открывает
SVG, сравнивает байты роликов и проверяет движение и обработчик мыши
именованного клипа в самостоятельном SWF.

[Scene authoring](../../ide/SCENE-AUTHORING.md#run-a-script-on-a-frame) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md#скрипт-на-кадре)

## v0.1919 — Export interactive SVG scenes as SWF

The editor assembles reusable nested groups from vector and bitmap artwork,
samples motion between named placements, and authors frame stops and buttons
that jump on release. The movie tab tests the animation and exports a
standalone SWF 8 from a frozen SVG revision. The test reopens the SVG and
checks the exported movie's frames, names, pixels and input in FlashVM.

Редактор собирает вложенные группы из векторных и растровых объектов,
интерполирует именованные экземпляры и добавляет остановки и кнопки
перехода. Вкладка Movie проверяет анимацию и экспортирует автономный SWF 8
из снимка SVG. Сценарий повторно открывает SVG и проверяет кадры, имена,
пиксели и ввод экспортированного ролика во FlashVM.

[Scene authoring](../../ide/SCENE-AUTHORING.md) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md)

## v0.1918 — Author layered SVG scenes with linked symbols and keyframes

The scene panel imports embedded PNG, JPEG and GIF89a artwork and keeps
shared definitions behind independent named placements. Each layer owns
held keyframes. A separate preview timer advances authored frames while
the editor continues to handle input on events. Save writes editable
scene metadata and an ordinary first-frame SVG preview.

Панель сцены импортирует PNG, JPEG и GIF89a. Экземпляры с собственными ID
ссылаются на общие определения. У каждого слоя есть ключевые кадры с
экспозициями. Таймер проигрывания показывает авторские кадры, а редактор
обрабатывает ввод по событиям. SVG сохраняет редактируемую сцену и обычный
предпросмотр первого кадра.

[Scene authoring](../../ide/SCENE-AUTHORING.md) ·
[Создание сцен](../../ide/SCENE-AUTHORING.ru.md)

## v0.1917 — Name editable SVG objects for scripts

The SVG pane stores editable object IDs in the file. ActionScript resolves
the current MovieClip, and Limbo scripts can find path data in a saved
document. A canceled gesture keeps its remaining release local, so the
next palette press can be processed while DisVM is suspended.

SVG-панель сохраняет ID фигур в файле. ActionScript находит текущий
MovieClip, а скрипт Limbo читает контур из сохранённого документа.
Отпускание после отмены жеста обрабатывается локально. Следующее нажатие
на палитре доступно и при остановленном DisVM.

[Object IDs](../../ide/VECTOR-EDITOR.md#object-ids) ·
[ID объектов](../../ide/VECTOR-EDITOR.ru.md#id-объектов)

## v0.1916 — Reduce save latency after a long brush stroke

The SVG worker acknowledges the copied stroke so its sender can clear the
shared command before the worker decodes the path. The file snapshot is
cached by document revision and reused when Quit follows Save.
In the paired SDL dummy JIT run, the same 172-segment gesture took
11.3 seconds from release to acknowledged shutdown, compared with 14.3
seconds in v0.1915.

Поток SVG подтверждает приём мазка. Отправитель освобождает общую команду
перед разбором контура. Снимок привязан к ревизии документа и используется
повторно при выходе сразу после сохранения. В тесте парной IDE с SDL dummy
и JIT тот же жест из 172 отрезков занял 11,3 секунды от отпускания до
подтверждённого выхода. В v0.1915 результат составил 14,3 секунды.

[Paired brush](../../ide/DESKTOP-PAIRED.md#local-brush-and-pen-preview) · [Кисть в парной IDE](../../ide/DESKTOP-PAIRED.ru.md#локальный-предпросмотр-кисти-и-пера)

## v0.1915 — Preserve long brush fills through save and quit

The SVG geometry thread indexes contacts, coverage and endpoints by page
cell after simplifying the centerline. It takes the copied samples out of
the capture state during fitting. Save and Quit drain the ordered snapshots.
FIR stores function temporaries in private AVM1 registers.
FlashVM reuses context-owned string operands across repeated pushes.

Поток геометрии SVG упрощает осевую линию и ищет контакты, участки заливки
и стыки в ячейках листа. Во время расчёта копия точек хранится локально в
потоке геометрии. Сохранение и выход дожидаются снимков в порядке очереди.
FIR хранит временные значения функций в регистрах AVM1.
Повторные команды Push используют строковые операнды из кучи контекста.

[Paired brush](../../ide/DESKTOP-PAIRED.md#local-brush-and-pen-preview) · [Кисть в парной IDE](../../ide/DESKTOP-PAIRED.ru.md#локальный-предпросмотр-кисти-и-пера) · [FIR value emission](../../fir/v1/compiler/object_values.inc) · [String operand cache](../src/core/literal_strings.hpp)

## v0.1914 — Fit editable curved brush fills

The paired IDE fits circular spans on its AS geometry thread and writes the
round nib's visible boundary as cubic Béziers. It resolves intersections
within a stroke, retains holes and clips the fill to the page. The SDL curve
scenario checks saved paths and pixels in interpreter and JIT modes.

Парная IDE подгоняет круговые дуги в потоке геометрии AS. Граница следа
круглой кисти записывается кубическими кривыми Безье. Редактор объединяет
пересечения внутри мазка, сохраняет просветы и отсекает заливку по краям
листа. Сценарий SDL проверяет SVG и пиксели в интерпретаторе и JIT.

[Paired brush](../../ide/DESKTOP-PAIRED.md#local-brush-and-pen-preview) · [Кисть в парной IDE](../../ide/DESKTOP-PAIRED.ru.md#локальный-предпросмотр-кисти-и-пера)

## v0.1913 — Keep SVG tools responsive during brush fitting

Paired SVG panes fit brush curves on independent AS system threads. The
document worker preserves stroke and history order while the toolbar can
change style during fitting. Dense node drags move only the active handle
until release. The native renderer can reuse the pixels of the other panes,
and automatic collection amortizes owner-side heap traversal.

Парная IDE считает кривые кисти в отдельных системных потоках AS.
Поток документа сохраняет порядок мазков и истории, а палитра может
сменить инструмент во время расчёта. При редактировании сложного контура
до отпускания движется только активная ручка. Нативный растеризатор
переиспользует пиксели других окон, а порог фоновой сборки учитывает размер кучи.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md) · [Background GC](GC_BACKGROUND.md)

## v0.1912 — Authored buttons, Scale9 and editable text

DefineButton and DefineButton2 deliver state transitions and parent-timeline
actions through scene input. Scale9 sprites and buttons render from cropped
native raster groups. Device-font fields can bind to AVM1 variables and accept
Unicode input. Text editing preserves HTML color ranges.

DefineButton и DefineButton2 получают события сцены, меняют состояния и
выполняют действия в родительской шкале. Спрайты и кнопки со Scale9 используют
растровые группы с отсечением. Поля с системным шрифтом принимают ввод Unicode
и связываются с переменными AVM1. При правке сохраняются цвета из HTML.

[Buttons and Scale9](SWF_BUTTON_GRID.md) · [Кнопки и Scale9](SWF_BUTTON_GRID.ru.md) · [Authored text](SWF_AUTHORED_TEXT.md) · [Текст из SWF](SWF_AUTHORED_TEXT.ru.md)

## v0.1911 — Authored effects, morph shapes and embedded video

PlaceObject3 runs the eight authored filter types and Flash 8 blend modes in
the native renderer. DefineMorphShape and DefineMorphShape2 interpolate paired
edges and styles using the placement ratio. The MEDIA player decodes embedded
Sorenson Spark, ScreenVideo and VP6 with optional alpha on the authored timeline.
Decoder history is rebuilt after rewind and graph transfer.

PlaceObject3 выполняет восемь типов фильтров и смешивание Flash 8 в нативном
растеризаторе. DefineMorphShape и DefineMorphShape2 интерполируют парные рёбра
и стили по полю Ratio. Плеер с MEDIA декодирует встроенные Sorenson Spark,
ScreenVideo и VP6 с альфа-каналом по шкале фильма. Состояние декодера
восстанавливается после перемотки и переноса графа.

[Scene controls / Сцена](SWF_SCENE_CONTROLS.md) · [Video / Видео](../../examples/firststeps/video/README.md) · [SWF 1–8 status / Совместимость](SWF8_ROADMAP.ru.md)

## v0.1910 — Authored SWF text and depth masks

SWF glyph runs use embedded DefineFont, DefineFont2 and DefineFont3 outlines.
Plain read-only device-font fields become named TextField instances. ClipDepth
contributes a mask in synchronous drawing and detached raster replay. The
importer retains Protect, ScriptLimits and UseNetwork metadata.

Позиции глифов SWF используют контуры DefineFont, DefineFont2 и DefineFont3.
Простые поля без пользовательского ввода становятся именованными TextField.
ClipDepth задаёт маску в обычной отрисовке и при воспроизведении записи кадра.
Импортёр сохраняет служебные данные Protect, ScriptLimits и UseNetwork.

[Authored text](SWF_AUTHORED_TEXT.md) · [Текст из SWF](SWF_AUTHORED_TEXT.ru.md) · [Scene controls](SWF_SCENE_CONTROLS.md)

## v0.1904 — IDE build controls and Inferno terminal

The paired desktop opens the compiler, diagnostics, debugger and Inferno
terminal from its toolbar. String GC unlinks each collected allocation from the
ownership index in bucket lookup time. Enumeration keeps its insertion order.

В парной IDE компиляция, диагностика, отладчик и терминал Inferno доступны
с тулбара. Сборщик строк удаляет запись из индекса за время поиска в корзине
хеш-таблицы. Порядок обхода оставшихся записей сохраняется.

[Desktop controls](../../ide/DESKTOP-PAIRED.md#build-debug-and-terminal) · [Тулбар IDE](../../ide/DESKTOP-PAIRED.ru.md#сборка-отладка-и-терминал)

## v0.1894 — Context playback and waiting named channels

[`fvm_advance`](../include/flashvm/flashvm.h#L97) drives the context-owned SWF root at the authored frame rate.
Hosts can borrow that root for rendering or input. The desktop player uses
the same importer. Named-channel send and recv park one read until a peer can
finish it. An original Styx flush withdraws a still-unpaired operation.

[`fvm_advance`](../include/flashvm/flashvm.h#L97) продвигает корень контекста с частотой фильма. Хост может
заимствовать этот корень для ввода или отрисовки. Настольный плеер использует
тот же импортёр. Именованные send и recv ожидают одно чтение до появления
пары или свободного места. Styx снимает операцию без пары при `Tflush`.

[Context clock](FVM_ADVANCE.md) · [Часы контекста](FVM_ADVANCE.ru.md) · [Именованные каналы](../../lib/styxrpc/reference/named_channel.ru.md)

## v0.1893 — SWF 8 placement, task language rules and StyxRPC reference reads

SWF 8 PlaceObject3 with normal blending shares the existing timeline controls.
Script tasks inherit their launching movie's language rules. The C SDK accepts
a complete short string on an exact module reference. A confirmed Styx read
refusal leaves that fid available. The integration suite runs the named and
typed exchanges, live references and their cancellation scenarios through real
FlashVM and DisVM processes.

Обычный PlaceObject3 из SWF 8 использует существующие команды шкалы. Задачи
наследуют правила языка запускающего фильма. C SDK читает короткую строку
целиком через точную ссылку модуля. После подтверждённого отказа чтения Styx
тот же fid остаётся доступен. Интеграционные тесты запускают обмены, живые
ссылки и отмену операций в настоящих процессах FlashVM и DisVM.

[Current SWF scope](SWF8_ROADMAP.md) · [Что осталось для SWF 1–8](SWF8_ROADMAP.ru.md)

## v0.1892 — Keep mixed pointer input responsive

FlashVM reduces queued ordinary mouse motion to the last point before a
direction change or button transition. Ink still receives timestamped
samples. DisVM reuses the visible layout when an input leaves its geometry and
the document unchanged, then acknowledges the same ticket. On channel credit,
FlashVM encodes any placement or resize whose background result is still pending.
The SDL acceptance test follows editor motion with a title drag and a Files press.
DisVM Fast retires adjacent duplicate references in its mandatory release FIFO
while preserving the last rooted candidate for Cycles.

FlashVM объединяет соседние точки обычного движения до смены направления
или перехода кнопки. Мазки продолжают получать точки с отметками времени.
DisVM переиспользует показанную компоновку и подтверждает прежний билет,
когда указатель не меняет геометрию и документ. При готовности канала FlashVM
сама кодирует положение или размер, если фоновый ответ ещё не поступил.
Тест SDL проводит мышью в редакторе, затем переносит окно за заголовок и нажимает Files.
Fast в DisVM снимает соседние повторные ссылки в очереди освобождения,
сохраняя последний корень для Cycles.

[Window input](STYX_RPC_HOST_INPUT.md) · [Оконный ввод](STYX_RPC_HOST_INPUT.ru.md)

## v0.1891 — Local window placements and bounded native input

FlashVM keeps the latest absolute placement per window and presents moves,
raises, docking and title scaling locally. DisVM mirrors batched positions
without sending a scene after a receipt. The native canvas resizes before
the replacement document layout arrives. A full input FIFO can still wait
for native events, and the window owner checks for an actual timer or task
publication before running AS timer dispatch.

FlashVM хранит последнее абсолютное положение каждого окна и локально
показывает перенос, смену глубины, сворачивание и масштабирование заголовка.
DisVM отражает пакет положений без пересылки сцены после подтверждения.
Холст меняет размер до прихода новой компоновки документов. Даже при
заполненной очереди поток SDL ждёт нативное событие. Обработчик таймеров AS
запускается при наступившем сроке или готовой публикации задачи.

[Window input and rendering](../../ide/DESKTOP-PAIRED.md#dragging-windows) ·
[Перетаскивание окон](../../ide/DESKTOP-PAIRED.ru.md#перетаскивание-окон)

## v0.1890 — Shared AS1 and AS2 thread syntax

`as1_viewc` and `as2_viewc` use the same AVM1 emitter for `asinc`.
Each uses its own syntax frontend and records the source dialect in FIR.
Both launch `asinc foo(...)` and `asinc { ... }` on FlashVM OS threads.

`as1_viewc` и `as2_viewc` используют общий генератор AVM1 для `asinc`.
Каждый проверяет свой синтаксис и записывает диалект в FIR. Обе команды
компилируют `asinc foo(...)` и `asinc { ... }` для потоков ОС во FlashVM.

[AS1 View](../../compiler/as1/view/README.md) · [Задачи AS1 и AS2](ASINC_TASK.ru.md)

## v0.1889 — Event-driven windows and terminal I/O

The paired FlashVM waits for SDL input, transport readiness, worker
notifications or a timer deadline. DisVM waits on a deferred UniBus read
in a dedicated thread and sends through a second thread. Each movable pane
has a resident AS2 worker for its placement messages. In AS2 View,
`asinc foo(...)` evaluates the arguments on the caller and runs the same
function on a new OS thread.

Парная FlashVM ждёт события SDL, готовности транспорта, сигнала рабочего
потока или срока таймера. DisVM ждёт отложенное чтение UniBus в отдельном
потоке и отправляет через второй поток. Каждая подвижная панель кодирует
переносы в своём постоянном потоке AS2. В AS2 View вызов `asinc foo(...)`
вычисляет аргументы у вызывающего и запускает ту же функцию в новом потоке ОС.

[Dragging windows](../../ide/DESKTOP-PAIRED.md#dragging-windows) ·
[Задачи AS2](ASINC_TASK.ru.md)

## v0.1888 — Reused drag layers and SVG tools

FlashVM keeps the final drag raster and advances the displayed hit geometry
using the same cached panes and fixed layers. A new capture can use those
layers while DisVM confirms the preceding drop. The SVG pane presents drawing
tools, swatches and node controls beside the fitted page.

FlashVM сохраняет показанный растр переноса и обновляет границы попадания
по тем же растрам панелей и неподвижных слоёв. Следующий захват использует
их, пока DisVM подтверждает предыдущий перенос. В SVG-панели рядом с листом
появляются инструменты, цвета и команды работы с узлами.

[Dragging windows](../../ide/DESKTOP-PAIRED.md#dragging-windows) ·
[Документы SVG](../../ide/DESKTOP-PAIRED.ru.md#документы-svg-в-паре-vm)

## v0.1887 — Live profiling in the paired IDE

The existing debuggers expose copied process measurements and completed
function timings while FlashVM and DisVM run or hold a debugger stop.
Debug → Profile requests a snapshot on the debugger's own thread and
displays it in one read-only IDE pane. The panel samples on demand.

Штатные отладчики отдают скопированные показатели процесса и замеры
завершённых вызовов во время работы или остановки FlashVM и DisVM.
Пункт Debug → Profile запрашивает снимок в потоке отладчика и показывает
его в одной панели IDE. Замеры запрашиваются по команде.

[IDE debugger](../../ide/DEBUGGER.md#live-profile) ·
[Отладчик IDE](../../ide/DEBUGGER.ru.md#живой-профиль)

## v0.1886 — Ordered dragging and idle notifications in the paired IDE

FlashVM dispatches ActionScript on input, transport credit, a new visible
raster, timer delivery or an explicit application deadline. Window scripts
using notifications collect temporary strings. Completed drags travel in
order in one request. DisVM confirms placements that match the preview
and sends one full scene after motion settles or when it corrects a drop.
Raising a window preserves the relative depth of the other windows.

FlashVM вызывает ActionScript при вводе, сообщении или кредите транспорта,
показе нового растра, доставке таймера или по сроку приложения. Временные
строки оконных скриптов с уведомлениями подлежат сборке. Готовые переносы
идут по порядку одним запросом. DisVM подтверждает совпавшие с
предпросмотром положения и передаёт полный снимок после серии переноса
или при исправлении положения. Подъём окна сохраняет глубину остальных.

[Dragging windows](../../ide/DESKTOP-PAIRED.md#dragging-windows) ·
[Перетаскивание окон](../../ide/DESKTOP-PAIRED.ru.md#перетаскивание-окон)

## v0.1885 — Retained tool palettes in the paired desktop

The paired desktop applies a ticketed palette update to the displayed
MovieClip scene. DisVM sends the changed toolbar buttons and palette items
in bounded batches. FlashVM publishes the update together with its hit
geometry and reuses the visible panes, thumbnails and vector content.

Парная IDE применяет обновление палитры к показанной сцене MovieClip по её
билету. DisVM передаёт изменившиеся кнопки и элементы палитры порциями.
FlashVM показывает палитру вместе с её геометрией попаданий и использует
уже построенные панели, миниатюры и векторное содержимое.

[Paired desktop](../../ide/DESKTOP-PAIRED.md#tool-palettes) ·
[Парная IDE](../../ide/DESKTOP-PAIRED.ru.md#палитры-инструментов)

## v0.1884 — GC capture budgets and TextField transfer

Each background GC capture turn examines up to 128 object rows and copies
up to 2048 variable entries. The trace worker returns candidate slots in heap
order. The owner checks current references and exposes capture and commit
times in the paired player. Restored TextFields retain their Unicode scalar
count and selection preview methods.

За один проход фоновой сборки владелец рассматривает до 128 объектов и
копирует до 2048 переменных записей. Поток обхода возвращает номера
кандидатов в порядке кучи. Владелец проверяет текущие ссылки, а парный плеер
показывает время подготовки и принятия результата. После передачи
TextField доступны методы подсчёта символов Unicode и показа выделения.

[Background collection](GC_BACKGROUND.md) · [Фоновая сборка](GC_BACKGROUND.ru.md) ·
[Graph transfer](FILE_CHANNELS.md#persistent-graph-format)

## v0.1883 — Native background collection

FlashVM copies heap references at safe points and traces them on a native
worker. The owner checks current references and runs finalizers. A separate
retirement thread frees detached objects and traced string buffers.

FlashVM копирует ссылки кучи в безопасных точках и обходит копию в нативном
потоке. Владелец проверяет текущие ссылки и запускает финализаторы.
Другой поток освобождает память отсоединённых объектов и трассируемых строк.

[Background collection](GC_BACKGROUND.md) · [Фоновая сборка](GC_BACKGROUND.ru.md)

## v0.1882 — Local drops and native IDE execution

FlashVM applies a released drag to the MovieClip tree and admits the next
capture while DisVM is busy. Each title press launches its own `asinc`
encoder. DisVM acknowledges queued drops in order. The automatic JIT cache
admits up to 256 bodies with separate bounds for source keys and native code.

FlashVM применяет перенос к дереву MovieClip при отпускании и начинает
следующий захват, пока DisVM занята. Каждое нажатие на заголовок запускает
свой кодировщик `asinc`. DisVM подтверждает переносы по порядку. Кеш JIT
вмещает до 256 тел с отдельными пределами для ключей и машинного кода.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md) · [Execution modes](EXECUTION_MODES.md)

## v0.1881 — Window input and SVG camera controls

ActionScript gives the SVG magnifier and reset controls priority over a title
drag, and assigns the close button its own MovieClip depth. A resize at the head
of the input queue starts an `asinc` task during scene preparation. The owner
uses the current scene ticket when sending the resulting extent. Vector and
gesture completion callbacks retain their own invocation's task state.
Attaching the paired terminal wakes the DisVM controller.

ActionScript обрабатывает лупу и сброс камеры SVG перед захватом заголовка.
Кнопка закрытия занимает отдельную глубину MovieClip. Изменение размера
в голове очереди запускает `asinc` во время подготовки сцены. Владелец
добавляет текущий билет при отправке размера. Колбэки геометрии и жестов
удерживают состояние своего вызова. Подключение парного терминала будит
контроллер DisVM.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1880 — Asynchronous task retirement and paired scene preparation

The FlashVM owner releases native resources when each `asinc` task finishes.
The task handle retains its result and supports late completion subscriptions.
Each SVG pane prepares its curves on an independent AS worker while the
remaining scene arrives. The scene commits after the pane plans and their
mirrors have been applied. Native raster and peer-mount workers signal the
player owner as soon as their results are ready.

Владелец FlashVM освобождает нативные ресурсы по завершении задачи `asinc`.
У обёртки остаются результат и возможность подписаться на завершение. Каждая
SVG-панель готовит кривые в отдельном потоке AS, пока поступает остальная сцена.
Снимок публикуется после применения планов панелей и отрисовки их миниатюр.
Рабочие потоки растера и встречного монтирования будят владельца плеера
по готовности.

[AS2 tasks](ASINC_TASK.md) · [Задачи AS2](ASINC_TASK.ru.md) ·
[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1876 — Independently started FlashVM daemon

The desktop launcher starts FlashVM and waits for its private Unix StyxRPC
socket. DisVM connects through the ordinary mount, uploads the startup SWF
and starts the application. A separately managed FlashVM daemon can accept
another DisVM connection after the first session closes.

Лаунчер сначала запускает FlashVM и ждёт её закрытый сокет Unix StyxRPC.
DisVM монтирует сокет, загружает стартовый SWF и запускает приложение.
Отдельно запущенный демон FlashVM принимает следующую сессию DisVM после
закрытия первой.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1875 — Paired IDE package on the standard runtimes

The workspace IDE package builds the standard DisVM and the SDL2 StyxRPC
FlashVM player. Menu 8 starts the two processes with the packaged Limbo
modules, SWF and font. The embedded editor is an explicit runtime CMake target.

Пакет IDE собирает штатный DisVM и плеер FlashVM с SDL2 и StyxRPC.
Пункт 8 запускает два процесса с модулями Limbo, SWF и шрифтом из пакета.
Встроенный редактор доступен отдельной целью CMake в проекте runtime.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1874 — Local bitmap window dragging

FlashVM retains the painter tree of the displayed desktop. At the first
movement of a captured drag, a worker prepares the background, the window
bitmap and layers above the table. For subsequent movements a C compositor
translates the bitmap. The paired pointer channel sends a single endpoint
pair for DisVM to commit the drop.

FlashVM хранит дерево рисования показанного стола. При первом движении
рабочий поток готовит фон, растр окна и слои над столом. Дальше композитор
на C сдвигает готовый растр окна. По парному каналу указателя передаются
обе конечные координаты жеста одним запросом фиксации в DisVM.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1873 — Touch gestures and vector editing overlays in the paired IDE

The SDL owner tracks contact groups, then ActionScript routes cancellation,
drag and pinch through the paired pointer channel. FlashVM draws object
selection, node handles and control guides from temporary vector paths.
The SVG editor stores its document geometry independently of those paths.

Владелец SDL отслеживает группы касаний, а ActionScript передаёт отмену,
перенос и изменение масштаба по парному каналу указателя. FlashVM рисует
выделение объектов, маркеры узлов и направляющие из временных контуров.
Редактор SVG хранит геометрию документа отдельно от этих контуров.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1872 — Asynchronous paired IDE raster

FlashVM records the current display list and rasterizes its paths, text,
thumbnails and zoomed vector documents on a native worker. SDL presents
completed frames on the owner thread. The desktop launcher defaults to JIT
and ActionScript workers inherit their parent's execution mode.

FlashVM записывает текущий список отображения и растеризует контуры, текст,
миниатюры и увеличенные векторные документы в нативном рабочем потоке.
SDL показывает готовые кадры в потоке владельца. Парная IDE запускается с JIT
по умолчанию, а рабочие потоки ActionScript наследуют режим исполнения.

[Paired desktop](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1871 — Limbo compilation of nested array fields

The native-cell compiler gives an indirect array operand its own temporary.
It keeps the previously evaluated owner and the loaded array live until the
element address is consumed. This lets the bootstrap compile `debug.dis`,
the vector editor and the full native module set.

Компилятор нативных ячеек загружает массив из косвенного поля в отдельный
временный слот. Владелец и массив остаются живы до использования адреса
элемента. Bootstrap собирает `debug.dis`, векторный редактор и весь набор
нативных модулей.

[Array regression](../../disVM/examples/relative-sequences/main.b)

## v0.1870 — Event-driven paired IDE and restored desktop chrome

The paired ActionScript desktop runs between network and window dispatches.
It draws bounded batches of vector records, with cubic samples prepared by an
`asinc` worker. A complete scene remains the unit of presentation and hit testing.
The paired SWF uses the original AS chrome recipes and DisVM supplies the
installed movie and font through the read-only asset mount.

Парная IDE на ActionScript работает между обработками сети и окна.
Векторные записи рисуются порциями, а точки кубических кривых готовит
поток `asinc`. Отрисовка и попадания используют один подтверждённый снимок.
Парный SWF использует исходное оформление AS. DisVM выдаёт установленный
фильм и шрифт через каталог ресурсов только для чтения.

[Paired IDE](../../ide/DESKTOP-PAIRED.md) · [Парная IDE](../../ide/DESKTOP-PAIRED.ru.md)

## v0.1869 — Live IDE debugging and AS2 worker captures

The debugger panels read acknowledged stops in FlashVM and DisVM. FlashVM
reports the active JIT frame while stepping. DisVM supports exact instruction
breakpoints, step over and bounded frame data. AS2 view compiles detached
blocks and lexical functions. The paired player copies changed captures
at owner boundaries and dispatches publication callbacks from its timer queue.

Панели IDE читают подтверждённые остановки FlashVM и DisVM. FlashVM показывает
активный JIT-кадр во время шага. DisVM поддерживает точки на инструкциях, шаг
через вызов и просмотр данных кадра. AS2 view компилирует отделённые блоки и
лексические функции. Парный плеер обменивается изменёнными захватами на
границах владельца и доставляет колбэки публикации через очередь таймеров.

[Debugger](../../ide/DEBUGGER.md) · [Отладчик](../../ide/DEBUGGER.ru.md) ·
[AS2 tasks](ASINC_TASK.md) · [Задачи AS2](ASINC_TASK.ru.md)

## v0.1868 — Live UniBus results, array ranges and reference tracing

FlashVM and C providers publish original objects on typed result channels.
FlashVM retires reverse grants after the receiving fids and in-flight sends
finish. Live arrays accept tuple replacement, overlapping Limbo slice
assignment and native byte I/O. Diagnostics associate two wire frames with
a relay and the original field operations.

Провайдеры FlashVM и C выдают исходные объекты по типизированным каналам
результата. FlashVM освобождает встречные выдачи после закрытия fid
получателей и завершения отправок. Живые массивы поддерживают замену
кортежа, присваивание пересекающихся срезов Limbo и байтовый ввод-вывод.
Диагностика связывает кадры передачи, пересылку и операции над исходным полем.

[Typed channels](../../disVM/examples/remote-scalar/STYX-CHANNEL.md) · [Типизированные каналы](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1867 — Live array aliases and native reference owners

An array read from a live ADT keeps its original storage identity in
Limbo. Indexed writes in Limbo and hosted ActionScript reach that identity,
including through an alias held after the field is replaced. Standalone
C and the paired FlashVM player can send objects they own to DisVM on
ordinary typed result channels. The FlashVM player can forward a received
ADT to a different UniBus lease in the mounted pair. DisVM updates the
original scalar and array fields through each of these routes.

Limbo сохраняет идентичность массива при чтении поля живого ADT.
Индексная запись идёт в исходный массив из Limbo и ActionScript, в том
числе через алиас, удерживаемый после замены поля. Программа C и парный
плеер FlashVM отправляют свои объекты в DisVM по обычным типизированным
каналам результата. Плеер пересылает принятый ADT через другую аренду
UniBus в подключённой паре. DisVM меняет исходные скаляры и элементы
массива по каждому из этих маршрутов.

[Typed channels](../../disVM/examples/remote-scalar/STYX-CHANNEL.md#references-in-composite-elements) · [Типизированные каналы](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md#ссылки-в-составных-элементах)

## v0.1866 — Retained field services and indexed live ADTs

Caller-owned ADT references can outlive a call through a retained reverse
fid. Each issuing lease shares one field service across its object keys.
Direct Limbo array indexing reaches the original element and supports
guarded updates through intervening DisVM sessions. The C SDK reads and
writes fields and indexed elements on the same service. A FlashVM typed
receive exposes Dis fields through ordinary properties and retains the
module lease with the object.

Ссылки на ADT клиента удерживают встречный fid и действуют после вызова.
Одна служба полей обслуживает все ключи выдающей аренды. Прямая индексация
массива в Limbo обращается к исходному элементу, а защищённое изменение
проходит через промежуточные DisVM. SDK C читает и меняет поля и элементы
через ту же службу. FlashVM получает поля Dis как обычные свойства и
удерживает аренду модуля вместе с объектом.

[Typed channels](../../disVM/examples/remote-scalar/STYX-CHANNEL.md#references-in-composite-elements) · [Типизированные каналы](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md#ссылки-в-составных-элементах)

## v0.1865 — Live compound ADTs across UniBus sessions

Typed channels transfer live references in either direction using the
ordinary Limbo operations. A provider can send a new object through a
borrowed channel. A reference can hold a function fid after its channel
handles are dropped, and a grant issued by an intermediate DisVM can
relay field operations to the original owner. Compound ADTs keep nested
references live and exchange array and list fields as typed snapshots.
The independent C SDK validates the same channel records.

Типизированные каналы передают живые ссылки в обоих направлениях обычными
операциями Limbo. Провайдер может отправить новый объект через
заимствованный канал. Ссылка может удерживать fid функции после
освобождения каналов, а промежуточная DisVM может передавать обращения к
полям исходному владельцу. Составные ADT сохраняют живые вложенные ссылки
и передают массивы и списки как типизированные снимки. Независимый SDK C
проверяет те же записи каналов.

[Typed channels](../../disVM/examples/remote-scalar/STYX-CHANNEL.md#references-in-composite-elements) · [Типизированные каналы](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md#ссылки-в-составных-элементах)

## v0.1864 — Live fields on typed Dis channels

Ordinary Limbo field access reaches the original ADT on the caller's scoped
bus or on a returned channel's retained module lease. The wire carries an
opaque object key, and an echoed caller-owned key resolves to the original
object. Numeric read-modify-write instructions use a conditional update at
the owner. DisVM also transports bounded string fields using its managed
string codec. Plain value graphs and C-backed queues continue to use the
value codec.

Обычный доступ к полю Limbo обращается к исходному ADT на шине текущего
вызова или под удерживаемой арендой возвращённого канала. По сети передаётся
непрозрачный ключ объекта. На стороне выдавшего клиента такой ключ снова даёт
исходную ссылку. Изменение числового поля с чтением выполняется условной
записью у владельца. Для ограниченных строковых полей используется общий
кодек управляемых строк. Очереди SDK C также принимают графы по значению.

[Typed channels](../../disVM/examples/remote-scalar/STYX-CHANNEL.md#references-in-composite-elements) · [Типизированные каналы](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md#ссылки-в-составных-элементах)

## v0.1863 — ADT references in native channel values and guest timing summaries

Native Limbo channels and the C SDK use the existing graph records to deliver
composite elements with ADT references. Aliases in each element point to the
same receiver-local object. Owner-backed live references use the S-record
channel. The statistics reader summarizes guest function times per capture,
VM, module and code site.

Нативные каналы Limbo и SDK C используют существующие записи графов для
составных элементов со ссылками на ADT. Алиасы внутри элемента указывают
на один локальный объект получателя. Живые ссылки с доступом к владельцу
передаются через байтовый канал S-записей. Утилита статистики сводит время
гостевых функций по журналу, VM, модулю и позиции в коде.

[Каналы Limbo](../../disVM/examples/remote-scalar/STYX-CHANNEL.ru.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1862 — Complete UniBus framing and function profiles

The RPC, launch and incremental readers use the same CRC5 and record CRC
as named and native byte channels. Hosted Limbo lowers the byte channel’s
send and recv to the shared codec. Explicit pack chooses a complete record
or its body for inspection, replay and unpacking. RPC reports identify the
target function. Both native VMs time guest functions.

RPC, запуск и потоковые читатели используют те же CRC5 и CRC записи,
что и именованные и нативные байтовые каналы. Компилятор Limbo связывает
send и recv байтового канала с общим кодеком. Явный pack выбирает полную
запись или тело для просмотра, повторной отправки и распаковки. Отчёты
RPC называют целевую функцию. Обе VM измеряют время гостевых функций.

[Wire format](UNIBUS_SRECORD.md) · [Формат](UNIBUS_SRECORD.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1861 — Typed Limbo ports and caller-side RPC profiling

Limbo named ports use RecordPort.send and RecordPort.recv for typed
values, complete frames and byte bodies. Retired byte adapters are
removed from the Limbo module. Hosted callers report elapsed time per
RPC. FlashVM and DisVM report executed opcode counts by execution path.

Именованные порты Limbo передают типизированные значения, полные записи
и тела через RecordPort.send и RecordPort.recv. Старые байтовые адаптеры
удалены из модуля Limbo. Хостовые клиенты измеряют длительность каждого
RPC. FlashVM и DisVM выводят частоту опкодов по пути выполнения.

[Limbo](../../disVM/runtime/STYX-NAMED-VALUES.md) · [Limbo по-русски](../../disVM/runtime/STYX-NAMED-VALUES.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1860 — Unified named wire, mailbox retirement and live diagnostics

Named ports use one nested S-record format. The default exchange frames
the previous full scalar payload limit in unified records. Retired
duplex byte mailboxes release unread reference tickets. Inspection
views received through named ports hold independent leases. The shared
registry can report pending operations and live leases before disconnect.

Именованные порты используют единый вложенный формат S-записей.
Штатный обмен упаковывает и скаляры предельной длины. Отзыв
двусторонней байтовой очереди освобождает непрочитанные жетоны.
Представления именованного порта держат собственные аренды.
Работающий реестр выдаёт снимок ожиданий и живых ссылок до отключения пары.

[Wire and API](UNIBUS_SRECORD.md) · [Формат и API](UNIBUS_SRECORD.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1859 — Paired transport profiles and retained S-record views

DisVM profiles its native reverse Styx dispatcher with the same timing
fields as FlashVM and hosted libstyxrpc. The statistics tool validates and
summarizes those reports across captures. Inspection views received on a
native byte channel retain leases for live references through inspection
and replay, including when only a derived view remains reachable.

DisVM измеряет работу встречного диспетчера Styx по тем же полям, что
FlashVM и самостоятельный libstyxrpc. Утилита статистики проверяет
несколько журналов и собирает сводку. Представления S-записи сохраняют
аренды живых ссылок при просмотре и повторной отправке в нативном
байтовом канале. Дочерние представления разделяют аренду с исходным.

[Byte channels](STYX_RPC_BYTE_CHANNEL.md) · [Байтовые каналы](STYX_RPC_BYTE_CHANNEL.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1858 — Channel close, record views and paired diagnostics

Closing an owner-local FlashVM byte queue retires unread reference
tickets. A frame already taken out keeps its ticket. ActionScript named
ports use the same nested framing regardless of the chosen receive view.
The FlashVM forward peer reports final named registry traffic and live
reference counts with transport diagnostics enabled.

Закрытие локальной байтовой очереди FlashVM освобождает жетоны
непрочитанных ссылок. У уже извлечённого кадра жетон сохраняется.
Именованные каналы ActionScript используют общий вложенный формат во
всех режимах просмотра. При включённой диагностике прямой пир FlashVM
сообщает итоговые счётчики именованного обмена и живых ссылок.

[Guide](UNIBUS_SRECORD.md) · [Формат и API](UNIBUS_SRECORD.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1857 — Unified channels, live references and transport diagnostics

Named ports and paired native byte channels accept values through their
ordinary send and recv calls. Per-call flags expose the record or body.
Managed byte arrays use one contiguous payload. Independent C and DisVM
peers cross-check both ownership directions and stale publication leases.
Opt-in transport statistics cover dispatcher timings, queue waits and
live references in paired executions with FlashVM or independent C.

Именованные порты и парные байтовые каналы принимают значения через
обычные send и recv. Флаги вызова открывают запись или тело для просмотра.
Массив байтов RPC занимает одно непрерывное поле. Независимый C SDK и
DisVM проверяют обе стороны владения ссылками и отзыв публикации.
Включаемая диагностика измеряет диспетчеризацию, ожидания в очереди
и состояние аренд в паре с FlashVM или независимым клиентом C.

[Guide](UNIBUS_SRECORD.md) · [Формат и API](UNIBUS_SRECORD.ru.md) · [Diagnostics](../../lib/styxrpc/DIAGNOSTICS.md) · [Диагностика](../../lib/styxrpc/DIAGNOSTICS.ru.md)

## v0.1856 — Standard Limbo channel values and typeof

Unified S-record ports carry scalar picks with exact byte, Int32 and Int64
tags. Live references arrive as Table views. The module-level `typeof`
function reports a selected slot's value or export type.

Порты S-записей передают простые варианты с точными тегами byte, int
и big. Живые ссылки приходят как Table. Функция модуля `typeof`
возвращает тип значения или объявленный тип выбранного экспорта.

[Wire and API](UNIBUS_SRECORD.md#standard-limbo-values) · [Формат и API](UNIBUS_SRECORD.ru.md#стандартные-значения-limbo)

## v0.1855 — S-records on typed byte channels and the default exchange

Typed byte channels and copied RPC arguments use unified records. A
one-shot ticket holds named cell leases until the byte-channel receiver
adopts them. The default mailbox uses the same framing after schema
negotiation. Limbo supports direct indexing on S-record inspection views.

Типизированные байтовые каналы и копии аргументов RPC используют единые
записи. Одноразовый жетон удерживает аренды именованных ячеек до их
принятия получателем. Штатный обмен использует тот же формат после
согласования схемы. В Limbo доступны индексы представлений S-записей.

[Wire and API](UNIBUS_SRECORD.md#typed-byte-carrier-and-default-exchange) · [Формат и API](UNIBUS_SRECORD.ru.md#байтовый-носитель-и-штатный-обмен)

## v0.1854 — Nested typed S-record containers

On the negotiated named-port profile, a vector holds complete field
records, and a structured message holds a graph followed by separate
path and reference records. The registry checks every child CRC and
retains live references through the FIFO. Typed recv restores aliases
and live slots. Raw recv exposes the same fields through `nested()`.

В согласуемом профиле именованного порта вектор содержит полные записи
полей, а структурированное сообщение содержит граф и отдельные записи
путей и ссылок. Реестр проверяет CRC каждого поля и удерживает живые
ссылки в FIFO. Типизированный recv восстанавливает алиасы и живые слоты,
а режим просмотра выдаёт те же поля через `nested()`.

[Wire and API](UNIBUS_SRECORD.md#nested-typed-containers) · [Формат и API](UNIBUS_SRECORD.ru.md#вложенные-типизированные-контейнеры)

## v0.1853 — Unified S-record ports

FlashVM, Limbo and the independent C SDK exchange the same CRC-checked
wire records through an explicitly opened named-port profile. A single
send operation handles typed values, byte bodies and ready-made records.
The receiver can inspect whole records and declared sequences of records.

FlashVM, Limbo и самостоятельный SDK C обмениваются одинаковыми записями
с CRC в явно открываемом профиле именованного порта. Одна операция send
принимает типизированные значения, байтовые тела и готовые записи.
На приёме доступны полные кадры и объявленные последовательности записей.

[Wire and API](UNIBUS_SRECORD.md) · [Формат и API](UNIBUS_SRECORD.ru.md)

## v0.1852 — Unified UniBus S-record specification

The specification defines the CRC5 length prefix, 1/2/4-byte record CRC,
nested records, the diagnostic `SRecord` and `SRecordData` views and one
`send`/`recv` pair for byte and typed values. Integration into FlashVM,
DisVM and the C SDK remains open.

Спецификация задаёт префикс длины с CRC5, CRC записи шириной 1/2/4 байта,
вложенные записи, представления `SRecord` и `SRecordData` и общие
`send`/`recv` для байтов и типизированных значений. Подключение к FlashVM,
DisVM и SDK C остаётся открытым.

[Specification](UNIBUS_SRECORD.md) · [Спецификация](UNIBUS_SRECORD.ru.md)

## v0.1851 — Styxnamed val API

Limbo uses `sendval`, `recvval`, `shareval`, `getval`, `setval`, `Table.val`
and `Table.putval`. The copied payload in a `Message.Data` or `Field.Data`
is `val`. The ActionScript byte-array helpers are `vfs.packVal` and
`vfs.unpackVal`. Rebuild Limbo clients with the updated declarations.

В Limbo используются `sendval`, `recvval`, `shareval`, `getval`, `setval`,
`Table.val` и `Table.putval`. Копия в `Message.Data` или `Field.Data`
лежит в поле `val`. В ActionScript явное преобразование байтов выполняют
`vfs.packVal` и `vfs.unpackVal`. Пересоберите клиенты Limbo с новым объявлением.

[Byte frames](../../disVM/runtime/STYX-NAMED-VALUES.md#byte-frames) · [Байтовые кадры](../../disVM/runtime/STYX-NAMED-VALUES.ru.md#байтовые-кадры)

## v0.1850 — Named FIFO lease handoff

FlashVM, Limbo and the C SDK can enroll in the same named port with one
to eight buffer slots. A complete accepted frame owns its named-cell
leases through the FIFO and the reading fid. A reader can adopt the
cells after the writer and their original fids have closed. Structured
messages retain cycles, aliases and live slots. Closing the last port
discards unread messages and releases their pins.

FlashVM, Limbo и SDK C открывают общий именованный порт с буфером от
одного до восьми сообщений. У принятого кадра есть аренды общих ячеек
на время хранения в FIFO и чтения с fid. Читатель может удержать ячейки
после закрытия писателя и исходных fid. Структурные сообщения сохраняют
циклы, алиасы и живые поля. Закрытие последнего порта освобождает
непрочитанные кадры и их удержания.

Direct native RPC signatures for recursive and variant layouts, and
automatic generic-cell lease transfer on typed byte carriers, remain open.

Остаются прямые сигнатуры RPC с рекурсивными и вариантными типами и
автоматическая передача аренды произвольной ячейки на типизированном
байтовом канале.

[Examples](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.md) · [Примеры](../../lib/styxrpc/tests/flashvm/NAMED_BUFFER.ru.md)

## v0.1849 — Live scalar reentry

FlashVM and the standalone C SDK can call the same live Dis `int → int`
or `big → big` export from a reverse file callback. Each invocation owns
its reply and cancellation. FlashVM preserves the entire signed `big`
range using decimal strings for large values. Both widths keep the
existing Styx wire format.

FlashVM и самостоятельный SDK C могут повторно вызвать тот же живой
экспорт Dis `int → int` или `big → big` из встречного файлового колбэка.
У каждого вызова свой ответ и отмена. FlashVM сохраняет весь знаковый
диапазон `big`, используя десятичные строки для больших чисел. Обе
ширины сохраняют действующий формат Styx.

Open are recursive and variant layouts in direct native RPC signatures
and buffered generic reference lease handoff.

Остаются рекурсивные и вариантные типы в прямых сигнатурах RPC и
передача аренды произвольной ссылки через буфер канала.

[Examples](../../lib/styxrpc/tests/flashvm/REENTER.md) · [Примеры](../../lib/styxrpc/tests/flashvm/REENTER.ru.md)

## v0.1848 — Live inline record slots

Hosted Limbo publishes `array of ADT` at the root and in nested fields.
The live Table captures the original buffer and index, with a distinct
row for each inline element. A direct `ref items[index].field` captures
one scalar with the same lifetime. The compiler skips optional shape
metadata for one-member aggregate types outside the shared grammar.

Хостовый Limbo публикует `array of ADT` в корне и во вложенных полях.
Живой Table хранит исходный буфер и индекс отдельно для каждой позиции.
Прямой захват `ref items[index].field` даёт ту же семантику для скаляра.
Компилятор пропускает необязательные метаданные формы для одноэлементных
агрегатов вне общей грамматики.

Open are recursive and variant layouts in direct native RPC signatures,
buffered generic reference lease handoff and reentry into the same
serialized scalar export.

Остаются рекурсивные и вариантные типы в прямых сигнатурах RPC, передача
аренды произвольной ссылки через буфер и повторный вход в тот же
сериализованный скалярный экспорт.

[Reference](../../disVM/runtime/styx-field-api/publishrecords.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/INLINE-RECORD.ru.md)

## v0.1847 — Nested live record arrays and tagged references

Both Styxfield publication calls support `array of ref ADT` fields inside
records, including inside selected native pick cases. A standalone tagged
reference is projected as a live Table with a constant discriminator.
The compiler stages the nested types and the runtime owns their exact
publications in one group, including rollback of nested failures.

Оба вызова Styxfield поддерживают `array of ref ADT` внутри записей,
в том числе в активных вариантах нативного pick. Отдельная вариантная
ссылка представляется как живой Table с постоянным тегом. Компилятор
выводит вложенные типы, а среда владеет всеми публикациями одной группой
и откатывает их при ошибке во вложенной записи.

Open are inline record-array elements, recursive and variant layouts in
direct native RPC signatures, buffered generic reference lease handoff,
and reentry into the same serialized scalar export.

Остаются массивы со встроенными записями, рекурсивные и вариантные типы
в прямых сигнатурах RPC, передача аренды произвольной ссылки через
буфер и повторный вход в тот же сериализованный скалярный экспорт.

[Reference](../../disVM/runtime/styx-field-api/publishrecord.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/NESTED-RECORD.ru.md)

## v0.1846 — Constant keys and readonly Tables

AS2 View builds hybrid Table literals with constant named and indexed
slots or a readonly own shape. Limbo supports `Table.lock`, `Table.seal`
and `Table.delete`. FVMG snapshots retain the policy and share it across
aliases. A live native pick tag is constant and supplies the exact tag
to automatic tuple selection.

AS2 View создаёт гибридные Table с постоянными строковыми и числовыми
слотами либо с формой только для чтения. Limbo поддерживает
`Table.lock`, `Table.seal` и `Table.delete`. Снимки FVMG сохраняют
правила доступа и общие ссылки. Тег живого нативного pick постоянный,
по нему определяется раскладка кортежа.

[Reference](../../compiler/as2/view/TABLE-LITERAL.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/TABLE-ACCESS.ru.md) · [Wire attributes](../../lib/styxrpc/reference/table_access.md)

## v0.1845 — Live pick projections and inferred tuples

`Styxfield.publishrecord` and `publishrecords` project the common and active
fields of a native root `pick` as live members of a Table. The exact tag crosses
by value. Hosted Limbo accepts a base reference or the inferred case type.
AS2 View selects a positional layout in `Choice.toTuple(value)` using the
current tag. The two VMs use the existing Table and typed-reference protocol.

`Styxfield.publishrecord` и `publishrecords` публикуют общие поля и поля
активного варианта корневого `pick` как живые члены Table. Тег передаётся
по значению. Хостовый Limbo принимает ссылку на базу или выведенный тип
варианта. `Choice.toTuple(value)` в AS2 View выбирает раскладку по тегу.
Обе VM используют существующий протокол Table и типизированных ссылок.

Open are recursive and variant layouts directly in native RPC signatures,
record arrays nested within a record projection, automatic lease handoff
through buffered generic reference channels and same-export scalar reentry.

Остаются рекурсивные и вариантные раскладки прямо в сигнатурах RPC, массивы
записей внутри проекции записи, автоматическая передача аренды через буфер
типизированного канала произвольных ссылок и повторный вход в тот же
скалярный экспорт.

[Reference](../../compiler/as2/view/LIMBO-TO-TUPLE.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/PICK-RECORD.ru.md)

## v0.1844 — Table graphs and live record arrays

`publishrecords` publishes one native array of refs. Repeated rows share
one hybrid Table and nil rows stay null. Limbo resolves structured live
attachments by own slot identity, including when an alias or cycle reaches
the slot. Both languages can build independent hybrid Tables. A direct RPC
with byte-array parameters and results can carry a Table with a recursive
`pick` mapping and true graph cycles by value.

Open are recursive and tagged native layouts directly in RPC signatures,
record arrays inside other records, automatic buffered generic-cell lease
handoff and same-export reentry for the serialized scalar profile.

`publishrecords` публикует нативный массив ссылок. Повторяющиеся записи
разделяют один гибридный Table, элементы nil становятся null. Limbo
разрешает живое вложение по собственному слоту узла графа даже через
алиас или цикл. Обе стороны могут строить независимые гибридные Table.
Прямой RPC с байтовым аргументом и результатом передаёт по значению
Table с отображением нативного `pick` и циклическими ссылками.

Остаются нативные рекурсивные и вариантные типы прямо в сигнатурах RPC,
массивы записей внутри других записей, автоматическая передача аренды
произвольной ячейки через типизированный буфер и повторный вход в тот же
сериализованный скалярный экспорт.

[Record array publication](../../disVM/runtime/styx-field-api/publishrecords.md) · [Локальные Table](../../disVM/runtime/styx-named-api/newtable.ru.md) · [Парный тест](../../lib/styxrpc/tests/flashvm/AGGREGATE.ru.md)

## v0.1843 — nested projections and scoped reentry

Hosted Limbo derives live paths for inline and ref ADTs and native scalar
arrays inside records. Both VMs use the existing structured named format.
Limbo can open an unpacked message as a Table and use members and indices
for exact live reads and writes, including signed `big`. A reverse file
callback can re-enter the same scoped export while the original worker
waits on native VFS. Each overlapping call owns an independent reply.

Open work includes recursive and variant types in direct RPC signatures,
arrays of composite records in live projections, buffered generic-cell
lease handoff and same-export reentry for the serialized scalar profile.

Хостовый Limbo выводит живые пути для встроенных и ссылочных ADT и
нативных массивов скаляров внутри записей. Обе VM используют действующий
структурированный именованный формат. Limbo может открыть разобранное
сообщение как Table и обращаться через поля и индексы к исходным
значениям, включая точный знаковый `big`. Встречный файловый колбэк
может снова вызвать тот же контекстный экспорт, пока его основной
исполнитель ждёт нативную операцию VFS. У каждого вызова свой ответ.

Остаются рекурсивные и вариантные типы прямо в сигнатурах RPC, живые
массивы составных записей, передача аренды произвольной ячейки через
типизированный буфер и повторный вход в тот же сериализованный
скалярный экспорт.

[Publication](../../disVM/runtime/STYX-NATIVE-GROUPS.md) · [Проекции Table](../../disVM/runtime/styx-named-api/project.ru.md) · [Вложенные вызовы](../../lib/styxrpc/tests/flashvm/REENTER.ru.md)

## v0.1842 — native projections and reentrant StyxRPC

Hosted Limbo derives all field accessors for a flat native ADT. It can
publish the original indices of `array of int`, `array of big` and
`array of string` in one group. FlashVM sees standard named fields and
array indices. A typed `chan of array of byte` carries a copied graph
with original published module references inside it. The paired example
also projects a native recursive `pick` value explicitly and verifies
its cycle. A reverse file callback can invoke independent exports on
the same loaded module while the outer scalar call remains pending.

Pending are automatic nested native projections, direct typed signatures
for recursive and variant layouts, buffered references to generic named
cells with transfer of their leases, and recursion into the same serialized
export.

Хостовый Limbo выводит все аксессоры плоского нативного ADT и может
опубликовать исходные индексы `array of int`, `array of big` и
`array of string` одной группой. FlashVM видит именованные поля и
индексы массива. Типизированный `chan of array of byte` переносит
снимок графа с исходными ссылками на опубликованные экспорты.
Парный пример явно проецирует нативный рекурсивный `pick` и проверяет
его цикл. Встречный файловый колбэк вызывает независимые экспорты
того же модуля, пока внешний скалярный вызов ждёт ответа.

Остаются автоматическая проекция вложенных нативных структур, прямые
сигнатуры рекурсивных и вариантных типов, передача аренды произвольных
ячеек через типизированный буфер и рекурсивный вход в тот же
сериализованный экспорт.

[Native groups](../../disVM/runtime/STYX-NATIVE-GROUPS.md) · [Нативные группы](../../disVM/runtime/STYX-NATIVE-GROUPS.ru.md) · [Typed relay](../../lib/styxrpc/tests/flashvm/AGGREGATE.md) · [Встречный вызов](../../lib/styxrpc/tests/flashvm/REENTER.ru.md)

## v0.1841 — live scalars, structured refs and typed RPC

Hosted Limbo captures existing `int`, `big` and `string` fields or array
elements. The descriptor preserves the original publication, kind and
permissions. DisVM and the C SDK serve the same value formats. A named
message can mix one cyclic graph snapshot with independently leased live
slots. FlashVM shared Arrays support methods, deletion and length changes
through the cell revision. Typed byte-array channels relay exact export
references. AS2 View builds named pick cases and projects a known case
to a typed tuple. A live image can expose up to 16 callable exports.

Next are automatic binding of whole native ADTs and arrays, arbitrary
live values in typed calls, native recursive and tagged value layouts,
and reentrant native callbacks over the same call session.

Хостовый Limbo захватывает существующие поля и элементы массива типов
`int`, `big` и `string`. Дескриптор сохраняет исходную публикацию,
тип и права. DisVM и C SDK обслуживают одинаковый формат скаляров.
Именованное сообщение передаёт один циклический граф с отдельными
живыми слотами. У общих Array работают методы, удаление и изменение
длины через ревизию ячейки. Типизированные каналы байтовых массивов
переносят точные ссылки на экспорты. AS2 View создаёт именованные
варианты pick и преобразует известный вариант в типизированный
кортеж. Живой образ может экспортировать до 16 вызываемых функций.

Следующие задачи — автоматическая проекция целых нативных ADT и
массивов, произвольные живые значения в типизированных вызовах,
нативные рекурсивные и вариантные форматы значений и повторный вход
в нативную RPC-сессию через колбэк.

[Native fields](../../disVM/runtime/STYX-NATIVE-FIELDS.md) · [Поля Limbo](../../disVM/runtime/STYX-NATIVE-FIELDS.ru.md) · [Shared containers](STYX_RPC_NAMED_MEMBERS.md) · [Канал ссылок](STYX_RPC_BYTE_CHANNEL.ru.md) · [Парный пример](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.ru.md)

## v0.1840 — direct native Limbo field capture

Hosted Limbo lowers `ref object.field` for an Int32 field into a typed
capture of the original receiver and a checked accessor. The capture can
be saved and passed to Styxfield.publishintref. The generated accessor
checks pick tags before touching variant fields. Styxfield sends the
same Int32 reference to FlashVM. Native field types beyond Int32 remain
open.

Хостовый Limbo преобразует `ref object.field` для Int32 в типизированный
захват исходного экземпляра и проверенную функцию доступа. Захват можно
сохранить и передать в Styxfield.publishintref. Для поля варианта функция
проверяет тег pick перед обращением. FlashVM получает ссылку Int32 по
действующему профилю. Остальные типы нативных полей остаются открытыми.

[Limbo field capture](../../disVM/runtime/STYX-NATIVE-FIELDS.md) · [Справочник и примеры](../../disVM/runtime/STYX-NATIVE-FIELDS.ru.md)

## v0.1839 — live native Limbo Int32 ADT fields

Styxfield publishes a typed accessor of an original Limbo ADT instance.
ActionScript reads, writes and forwards the field through the established
Int32 module-reference profile. The owner stays in its dedicated Limbo
process and the reference preserves mode and Qid. Tests cover local
rebinding, read-only fields, refused writes and same-path replacement.
Other native field types and implicit capture syntax remain open.

Styxfield публикует типизированный обработчик поля исходного экземпляра
ADT Limbo. ActionScript читает, меняет и пересылает поле по действующему
профилю ссылок Int32. Владелец работает в выделенном процессе Limbo,
а дескриптор сохраняет режим и Qid. Проверены смена локальной привязки,
режим чтения, отказ записи и замена по тому же пути. Открыты другие типы
нативных полей и синтаксис неявного захвата.

[Native field guide](../../disVM/runtime/STYX-NATIVE-FIELDS.md) · [Руководство](../../disVM/runtime/STYX-NATIVE-FIELDS.ru.md)

## v0.1838 — live hybrid tables in ActionScript

ActionScript reads, writes and captures members of shared hybrid tables.
A Number selects a numeric slot, and a String selects a named field. A
saved view tracks the current root. Both VMs can publish a whole table
and update it on the same StyxRPC session. By-value sends copy the graph
and preserve its cycles. This uses the existing typed path records.
Native Limbo ADT leases remain open.

ActionScript читает, записывает и захватывает по `ref` члены общей
гибридной таблицы. Number выбирает числовой индекс, String — именованное
поле. Сохранённое представление обращается к текущему корню. Обе ВМ могут
опубликовать таблицу целиком и менять её в одной сессии StyxRPC. Передача
по значению копирует граф с его циклами. Для путей используется действующий
формат с типами ключей. Аренды нативных ADT Limbo остаются открыты.

[AS guide](STYX_RPC_NAMED_MEMBERS.md) · [Руководство](STYX_RPC_NAMED_MEMBERS.ru.md) · [Paired example](../../lib/styxrpc/tests/flashvm/NAMED_HYBRID_VIEW.md)

## v0.1837 — typed live paths across Limbo and FlashVM

Hosted Limbo captures a Table path with `ref`. Named transport carries
numeric and text keys separately. FlashVM reads, updates, snapshots and
forwards the exact selected entries. Native DisVM and standalone
libstyxrpc use the same wire validator and hold the same root lease.
Native Limbo ADT leases and direct live access to whole hybrid nodes
from AS remain open.

Хостовый Limbo захватывает путь Table через `ref`. Именованный канал
передаёт числовые и строковые ключи отдельно. FlashVM читает, меняет,
копирует и пересылает выбранные записи. Родной сервис DisVM и отдельный
libstyxrpc проверяют один формат и удерживают корневую аренду по общим
правилам. Открыты аренды нативных ADT Limbo и прямой живой доступ из AS
к гибридному узлу целиком.

[Limbo guide](../../disVM/runtime/STYX-NAMED-TABLE.md) · [Руководство](../../disVM/runtime/STYX-NAMED-TABLE.ru.md) · [Wire format](../../lib/styxrpc/reference/named_cell.md)

## v0.1836 — named cells as indexed Limbo data

The hosted compiler lowers dotted and indexed access to Styxnamed Table
views. An explicit conversion or a typed destination reads the current
value; chained assignments use revision-checked updates. Numeric and
string keys stay distinct on hybrid graphs. The paired tests write
through Limbo and verify the same data in FlashVM. Transmitted typed
key paths and native Limbo ADT leases remain open.

Хостовый компилятор понижает выбор полей и индексов представления
Styxnamed Table. Явное приведение или типизированная цель читает текущее
значение. Цепочки присваивания записывают через проверку ревизии.
Числовые и строковые ключи гибридного графа сохраняются отдельно.
Парный тест пишет из Limbo и проверяет те же данные в FlashVM.
Передача путей с типами ключей и аренды нативных ADT Limbo остаются открыты.

[Limbo guide](../../disVM/runtime/STYX-NAMED-TABLE.md) · [Примеры](../../disVM/runtime/STYX-NAMED-TABLE.ru.md)

## v0.1835 — transfer a reference to a nested member

A named descriptor can carry the root cell token and a counted path.
AS2 View captures chained members with one evaluation of each selector.
DisVM and standalone libstyxrpc validate and pin the same tagged frame,
including live positions in a mixed Array. Limbo can attach, forward and
edit a nested member, or open a new path with Cell.at. A projected edit
uses the existing revision-checked root commit. Native typed Limbo ADT
field leases and Array methods remain open.

Именованный дескриптор передаёт жетон корневой ячейки и путь с длинами.
AS2 View захватывает цепочки членов с однократным вычислением ключей.
DisVM и libstyxrpc проверяют и удерживают один и тот же формат, включая
живые элементы смешанного Array. Limbo может принять, переслать и изменить
член либо открыть новый путь через Cell.at. Правки используют прежнюю
запись корня с проверкой ревизии. Аренды типизированных полей нативных
Limbo ADT и методы Array остаются открытыми.

[AS and Limbo](STYX_RPC_NAMED_PATH_REFS.md) · [Примеры и протокол](STYX_RPC_NAMED_PATH_REFS.ru.md)

## v0.1834 — nested paths in shared cells

AS2 View lowers chained member assignments with one evaluation of each key.
FlashVM retains live paths into ordinary shared Arrays and Objects. It
commits changes under the cell's revision. Assignment within a cell can
preserve graph aliases and cycles. Assignment between cells copies the
selected subtree. A by-value graph captures each source cell once.
The paired Limbo test uses the same existing wire contract to read and
change nested data. Native Limbo ADT projections and Array methods remain open.

AS2 View понижает цепочки присваиваний с однократным вычислением ключей.
FlashVM удерживает живые пути в обычных общих Array и Object. Изменения
подтверждаются по ревизии ячейки. Присваивание внутри ячейки может
сохранить общие рёбра и циклы, а между ячейками копирует поддерево.
При передаче графа по значению каждая ячейка читается один раз.
Парный тест Limbo читает и меняет вложенные данные по существующему
протоколу. Проекции нативных ADT Limbo и методы Array остаются открытыми.

[AS and Limbo](STYX_RPC_NAMED_PATHS.md) · [Примеры](STYX_RPC_NAMED_PATHS.ru.md)

## v0.1833 — direct members of a shared named cell

A shared data Array supports indexed access, length reads and sparse growth.
A shared data Object supports ordinary own fields. The original AS slot and
the received alias see committed changes. Independent member edits use
revision-checked commits in the common native DisVM and libstyxrpc service.
Limbo exposes raw sample and commit operations. The paired checks cover a
stale revision, sparse growth, the reverse Limbo publication and AS root
rebinding over Unix and TCP in interpreter and JIT. Nested live views,
typed Limbo ADT projections and complete Array method coverage remain open.

У общего Array доступны индексы, чтение длины и разреженный рост.
У общего Object доступны обычные собственные поля. Исходный слот AS и
принятая привязка видят подтверждённые изменения. Независимые правки
используют проверку ревизии в общей службе DisVM и libstyxrpc. В Limbo
появились sample и commit. Парные тесты проверяют конфликт ревизий,
разреженный рост, публикацию со стороны Limbo и замену привязки AS по Unix
и TCP в интерпретаторе и JIT. Вложенные живые представления, типизированные
проекции ADT Limbo и полный набор методов Array остаются открытыми.

[AS and Limbo](STYX_RPC_NAMED_MEMBERS.md) · [Примеры и протокол](STYX_RPC_NAMED_MEMBERS.ru.md)

## v0.1832 — copied values and live slots in named channels

One bounded named frame transfers ordinary fields and explicit Array slots
backed by live cells. Limbo reads and writes the same frame as `Message.Mixed`.
The registry retains each cell until its recipient can attach, rolling back
partial retention on rejection.

Именованный канал передаёт копии и явные ссылочные элементы Array одним
кадром. Limbo читает и пишет тот же формат через `Message.Mixed`.
Реестр удерживает каждую ячейку до присоединения получателя и освобождает
уже полученные удержания при отказе.

[AS and Limbo](STYX_RPC_NAMED_VECTOR.md) · [Примеры и протокол](STYX_RPC_NAMED_VECTOR.ru.md)

## v0.1830 — reference binding replacement and literals

AS2 supports reference literals for strings and Arrays. Whole-variable
assignment replaces a received binding locally. A same-context Array
reference supports indexed writes, including Array growth, and a literal
can contain both ordinary and live elements. The paired DisVM test covers
sending a literal cell, rebinding an AS name to a different cell and
observing each original cell independently.

В AS2 появились ссылки на литералы String и Array. Присваивание самому
имени заменяет принятую привязку локально. Через ссылку на Array в одном
контексте можно писать элементы, расширять массив и смешивать обычные
и ссылочные элементы литерала. Парный тест с DisVM проверяет передачу
приватной ячейки, замену привязки и чтение исходных ячеек.

[Reference bindings](AS_VARIABLE_REFS.md) · [Ссылки и привязки](AS_VARIABLE_REFS.ru.md)

## v0.1829 — channel wait flags

AS channel objects use `send(value, flags)` and `recv(flags)`.
The optional `Channel.NOWAIT` flag selects the existing StyxRPC TRY
operation for a leased channel. Owner-side typed queues and the IDE
terminal probe readiness on their owner loop. Named channels use their
blocking rendezvous.

Каналы AS используют `send(value, flags)` и `recv(flags)`. Флаг
`Channel.NOWAIT` выбирает существующую операцию StyxRPC TRY для
арендованного канала. Типизированные очереди владельца и терминал IDE
проверяют готовность в цикле владельца. Именованные каналы используют
блокирующую встречу.

[Channel wait modes](AS_CHANNEL_OPTIONS.md) · [Режимы ожидания канала](AS_CHANNEL_OPTIONS.ru.md)

## v0.1828 — recv names for channel operations

Use `recv()`, `tryRecv()` and `waitingRecvs()` on ActionScript channel
objects where the corresponding operations are available. The paired IDE
terminal reads available frames with `tryRecvFrame()`. AS2 View emits
`recv()` for the channel input operator. In C, use [`fvm_channel_recv`](../include/flashvm/channel.h#L110),
`styxrpc_channel_mailbox_recv` and the `recv` member of `StyxRpcGuard`.
Rebuild native FlashVM clients for ABI 4 and recompile SWFs that used the
former method names. Styx and libstyxrpc retain the same wire protocol.

Для объектов каналов ActionScript используются `recv()`, `tryRecv()` и
`waitingRecvs()` там, где предусмотрена соответствующая операция.
Парный терминал IDE читает готовые кадры через `tryRecvFrame()`. Для
оператора чтения из канала AS2 View генерирует вызов `recv()`. В C
используйте [`fvm_channel_recv`](../include/flashvm/channel.h#L110), `styxrpc_channel_mailbox_recv` и поле
`recv` структуры `StyxRpcGuard`. Пересоберите нативных клиентов FlashVM
для ABI 4 и SWF, вызывающие методы под прежними именами. Протокол Styx
и libstyxrpc сохраняет совместимость.

[Channel guide](CHANNEL_RENDEZVOUS.md) · [Справка о каналах](CHANNEL_RENDEZVOUS.ru.md) ·
[Mailbox C API](../../lib/styxrpc/reference/channel_mailbox_recv.md) ·
[Терминал IDE](../../ide/examples/paired-terminal/README.ru.md)

## v0.1827 — named value ADTs in calls and channels

The hosted Limbo compiler records value ADT field names by exact shape
position. Native Dis and libstyxrpc check the same optional metadata.
FlashVM uses each map for copied arguments, results and leased channel
elements, including named values inside arrays. A native result channel
holds its map and owner after unloading the module proxy.
AS2 View supports dense Array literals and `Packet.channel(slots)`.

Хостовый Limbo записывает имена полей ADT по значению в точных позициях
схемы. DisVM и libstyxrpc проверяют одни и те же метаданные. FlashVM
применяет имена к копируемым аргументам, результатам и элементам
арендованных каналов, в том числе к записям внутри массивов.
Выходной канал удерживает карту и владельца после освобождения прокси.
AS2 View поддерживает плотные литералы Array и `Packet.channel(slots)`.

[Карта полей](../../lib/styxrpc/REF_NAMES.ru.md) ·
[API AS2](../../compiler/as2/view/LIMBO-VALUES.ru.md) ·
[Парная проверка](../../lib/styxrpc/examples/disvm/LIVE_STAGE.ru.md#значения-limbo-в-коде-as2)

## v0.1826 — compressed Dis interfaces and Limbo values in AS2

The first hosted 64-bit Dis metadata layout stores public declarations
and ref field maps in one checked zlib stream. Styx serves the decoded
description from DisVM live load and FlashVM publication. The fetch
utility writes Limbo source or a reusable `.module-info` block. Limbo
clients build from downloaded descriptions and link the remote providers.
AS2 View adds `nil`, cons chains, tuples, named ADT construction and
projection. Native channels and calls transfer copied plain value ADTs
through the checked tuple layout.

Первый формат метаданных хостового 64-битного Dis хранит открытые
декларации и имена полей ref одним проверяемым потоком zlib. DisVM и
FlashVM публикуют готовые описания по Styx. Выгрузка даёт исходник Limbo
или `.module-info`. Клиент собирается по полученному интерфейсу и
связывается с удалённой реализацией. В AS2 View появились `nil`, списки
`::`, кортежи, именованные ADT и преобразование полей. Обычный ADT
передаётся по значению через проверенную раскладку кортежа.

[Формат](../../lib/styxrpc/DIS_INTERFACE.ru.md) ·
[Выгрузка](../../lib/styxrpc/reference/fetch_interface.ru.md) ·
[Типы AS2](../../compiler/as2/view/LIMBO-VALUES.ru.md)

## v0.1825 — compiled Limbo module interfaces

Hosted 64-bit Limbo compilation retains managed call types, ref ADT field
names and the public `module` declaration by default. A Limbo caller can use
`include "catalogue.dis"` and the ordinary typed `load`. DisVM and the
independent C SDK expose `.module-info` on held module directories.
FlashVM reads that description or inspects an open image, with exact
named constants and declarations.
The Linux matrix covers local binding, mounted C providers, two DisVMs
using the live loader, and AS2 over Unix and TCP with both Dis engines.

Хостовая 64-битная сборка Limbo по умолчанию сохраняет типы вызовов,
имена полей ref ADT и открытую декларацию `module`. Клиент Limbo
собирается с `include "catalogue.dis"` и связывает модуль через обычный
`load`. DisVM и независимый SDK C публикуют `.module-info` в удерживаемом
каталоге. FlashVM читает описание из этого каталога или открытого образа
и находит объявления и точные константы по имени. В Linux проверены
локальное связывание, провайдер
C, живая загрузка между двумя DisVM и AS2 по Unix и TCP, с интерпретатором
и JIT.
[DisVM](../../disVM/COMPILED-INTERFACES.ru.md) ·
[FlashVM](STYX_RPC_MODULE_INFO.ru.md) ·
[Проводной формат](../../lib/styxrpc/DIS_INTERFACE.ru.md) ·
[Запускаемый пример](../../lib/styxrpc/examples/disvm/embedded-interface/README.ru.md).

## v0.1824 — named ADT fields for loaded Dis modules

The hosted Limbo compiler can retain field names of exported ref sites.
DisVM publishes the optional name maps on the held module directory.
FlashVM can encode ordinary AS2 Objects and write validated changes to
their named fields. Newly returned refs use the advertised names.
Array arguments, aliases and the compiled call frames remain compatible.

Хостовый компилятор Limbo сохраняет имена полей экспортируемых позиций
ref при сборке с `-D RGN`. DisVM публикует карты имён в удерживаемом
каталоге модуля. FlashVM принимает `Object` AS2 и применяет проверенные
изменения к его свойствам. Новые возвращённые ссылки получают имена
полей. Прежние аргументы `Array` и формат кадров вызова совместимы.
[EN](STYX_RPC_NAMED_ADT.md) · [RU](STYX_RPC_NAMED_ADT.ru.md) ·
[Runnable example](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md#named-adt-calls).

## v0.1823 — composite channel results and owner endpoints

The hosted C SDK and FlashVM can return a typed graph value and multiple
channels under one scoped call token. Aliases share an exact key. A reply
with only nil channel positions transfers its ordinary data and graph
changes without issuing a lease. The stock movie can retain the owner end
of a sole result channel using `vfs.chan`. Both FIFO and rendezvous
use the existing DisVM wire profile, with distinct directions of exchange.

Хостовый SDK C и FlashVM возвращают в одном контекстном ответе граф,
изменения и несколько каналов под общим токеном. Алиасы используют один
ключ. Ответ с одними nil в канальных позициях переносит обычные данные и
изменения без аренды. В штатном фильме `vfs.chan` даёт локальный
конец единственного канала результата. Для FIFO и rendezvous используется
существующий формат DisVM с двумя направлениями обмена.
[EN](STYX_RPC_RESULT_CHANNELS.md) · [RU](STYX_RPC_RESULT_CHANNELS.ru.md) ·
[Native examples](../../lib/styxrpc/examples/disvm/CHANNEL_RESULTS.md).

## v0.1822 — live variables and typed scoped calls

FlashVM and the independent C SDK read and change Dis-owned Int32 arrays,
string and big cells, big vectors and published record fields by exact fid.
A replaced publication requires a new binding. Typed RPC copies Limbo
lists and preserves sparse AS arrays with an explicit length and index
tuple. A single scoped call can preserve ref identities and carry hybrid
edits alongside a channel lease, using the shared DisVM codec. The paired
tests exercise real values and cancellation in the interpreter and JIT,
over Unix sockets and TCP.

FlashVM и независимый SDK C читают и меняют массивы Int32, строки и
скаляры big, векторы big и опубликованные поля записей DisVM по точному
fid. Замена публикации требует новой привязки. Типизированный RPC
копирует списки Limbo и сохраняет пропуски AS через явный кортеж с
длиной и индексами. Один контекстный вызов сохраняет идентичность ref,
может менять гибридную таблицу и выдавать аренду канала в том же ответе.
Парные тесты проверяют данные и отмену в интерпретаторе и JIT через
Unix-сокеты и TCP.
[EN](STYX_RPC_LIVE_VARIABLES.md) · [RU](STYX_RPC_LIVE_VARIABLES.ru.md) ·
[Runnable examples](../../lib/styxrpc/examples/disvm/LIVE_STAGE.md) ·
[Запускаемые примеры](../../lib/styxrpc/examples/disvm/LIVE_STAGE.ru.md).

## v0.1821 — exact signed big throughout typed FlashVM RPC

FlashVM translates signed 64-bit `big` in managed calls, reference graphs,
hybrid bindings and typed channel elements. Safe integers use AS Number.
Values outside that interval use canonical decimal text on the AS side
and the existing signed `big` record on the wire. Paired native tests
exercise strings and arrays by value, ref copy-back and leased channel
exchange over Unix sockets and TCP in the interpreter and JIT.

FlashVM преобразует знаковый 64-битный `big` в типизированных вызовах,
графах ссылок, гибридных таблицах и сообщениях каналов. В точном диапазоне
используется AS Number. За пределами диапазона AS получает десятичную
строку, а в протоколе остаётся прежняя запись `big`. Парные тесты
проверяют копирование строк и массивов, обратную запись ref и аренду
канала через Unix-сокет и TCP в интерпретаторе и JIT.
[EN](STYX_RPC_VALUE_TYPES.md) · [RU](STYX_RPC_VALUE_TYPES.ru.md).

## v0.1820 — cancel Limbo waits on a FlashVM Int32 export

DisVM's writable `/.varref` port can stop during remote capture,
identity verification and value I/O using the shared C SDK. Cancellation
retires the affected remote fid. The port retains the original descriptor
and resolves it with its full Qid on the next access. The paired test
covers a possibly applied assignment, recovery on the same port and
refusal after the movie publishes a new generation.

Записываемый порт `/.varref` DisVM поддерживает отмену удалённого
захвата, проверки идентификатора и обмена значением через общий SDK C.
Отмена освобождает затронутый fid. Порт сохраняет исходный описатель
и при следующем обращении сверяет полный Qid. Парный тест проверяет
присваивание с потерянным подтверждением, восстановление на том же
порту и отказ после публикации нового поколения фильма.
[EN](../../lib/styxrpc/examples/disvm/REF_PORT_CANCELLATION.md) ·
[RU](../../lib/styxrpc/examples/disvm/REF_PORT_CANCELLATION.ru.md).

## v0.1819 — cancel admission of delegated channel routes

The hosted SDK can interrupt reverse PID verification and module-token
authentication. FlashVM mailbox operations in a cancellable context
use the same waits. Every import publishes a complete route table after
confirmation. A stopped import preserves the issuing lease, admitted
indices and independent traffic. The C/DisVM acceptance withholds a
real token acknowledgement, then confirms recovery on the same result.

Хостовый SDK прерывает проверку встречного PID и подтверждение токена
модуля. Очереди FlashVM передают флаг отмены тем же операциям ожидания.
Импорт публикует полную таблицу маршрутов после подтверждения.
При отмене сохраняются выдавшая аренда, допущенные индексы и соседний
обмен. Сценарий C и DisVM удерживает реальное подтверждение токена
и проверяет восстановление на исходном результате.
[EN](../../lib/styxrpc/examples/disvm/CHANNEL_ADMISSION.md) ·
[RU](../../lib/styxrpc/examples/disvm/CHANNEL_ADMISSION.ru.md).

## v0.1818 — cancel exact Int32 reference resolution and access

FlashVM tasks can receive a DisVM-owned module variable and cancel
while opening or checking its exact fid, reading the signed Int32
or assigning a new value. The hosted C SDK uses the same operations
for path and temporary PID references. An unacknowledged assignment
can persist. Reopening a module reference still requires its original
Qid, including after replacement at the same path.

Задачи FlashVM принимают ссылку на переменную модуля DisVM и
могут прервать открытие и проверку точного fid, чтение Int32 или
присваивание. Хостовый SDK C использует те же операции для путей
и ссылок с временным PID. Неподтверждённая запись может сохраниться.
Повторное открытие ссылки требует исходный Qid даже после замены
по тому же пути.
[EN](../../lib/styxrpc/examples/disvm/INT32_REFERENCES.md) ·
[RU](../../lib/styxrpc/examples/disvm/INT32_REFERENCES.ru.md).

## v0.1817 — document shared-cell APIs and demonstrate a real C/Limbo exchange

The function references specify exact parameter units, output ownership,
stop points and acknowledgement outcomes. A runnable example uses one
hosted C provider and a native Limbo guest to demonstrate alias lifetime,
a cancelled assignment, a confirmed replacement and token retirement.

В справке каждой функции указаны единицы параметров, владение выходами,
точки отмены и исходы подтверждений. Исполняемый пример запускает
хостовый сервис C и нативного гостя Limbo и показывает время жизни
ссылки, отмену записи, подтверждённую замену и отзыв жетона.
[EN](../../lib/styxrpc/examples/shared-cell/README.md) ·
[RU](../../lib/styxrpc/examples/shared-cell/README.ru.md).

## v0.1816 — cancel shared-cell requests without dropping the issuing lease

The hosted C SDK can stop during cell creation, attachment, reading and
replacement. FlashVM tasks use a private operation fid for reads and
assignments to received cells. After a cancelled read or incomplete
assignment, the original lease still selects the same cell. A submitted
replacement with a lost acknowledgement can have taken effect.

SDK C поддерживает отмену создания, присоединения, чтения и замены общей
ячейки. Задачи FlashVM читают и записывают полученные ячейки через
отдельный fid операции. Отмена чтения или незавершённого присваивания
сохраняет исходную аренду той же ячейки. Отправленная замена может
вступить в силу, даже если подтверждение потеряно.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1815 — cancel named channel enrollment and typed bus setup

FlashVM tasks and the hosted SDK can cancel while walking and opening
the named channel service, writing an enrollment or preparing a typed
selection on a Dis bus. Before the first guard write, cancellation
preserves the route and sends no selection. A stopped enrollment retires
its temporary fid, releasing its name when the last peer leaves.

Задачи FlashVM и SDK отменяют обход и открытие службы именованных
каналов, запись запроса на вход и подготовку выбора на типизированной
шине Dis. Если ветвь ещё не записана, отмена сохраняет маршрут
и не отправляет выбор. Временный fid отменённого входа освобождается.
Имя снимается после выхода последнего участника.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1814 — cancel live Dis module and call setup

A FlashVM task can stop while opening the live load service, capturing
its exact generation, reading the interface or opening a checked
method. The hosted C SDK uses the same Styx controls. The paired test
holds real DisVM replies and checks that cancelling method setup sends
no request bytes. After submission the SDK preserves call uncertainty.

Задача FlashVM может остановиться при открытии службы загрузки,
получении её точного поколения, чтении интерфейса и открытии
проверенного метода. SDK C использует те же операции Styx.
Парный тест удерживает настоящие ответы DisVM и проверяет отсутствие
записи запроса отменённого метода. После отправки действуют прежние
правила неопределённого исхода.
[EN](STYX_RPC_LIVE_DIS.md) · [RU](STYX_RPC_LIVE_DIS.ru.md).

## v0.1813 — cancel deferred transfers in the standalone C provider

Ordinary libstyxrpc servers can opt individual file reads and writes into
native workers. The same Styx dispatcher handles exact-tag flush and keeps
other fids responsive. The C SDK and real Limbo clients verify short write
acknowledgements, cancellation, reopening and file-cookie retirement.

Обычные серверы libstyxrpc могут передавать выбранные чтения и записи в
нативные потоки. Тот же диспетчер Styx обрабатывает flush по точному тегу
и продолжает работу с соседними fid. SDK C и клиент Limbo проверяют
короткие подтверждения записи, отмену, новое открытие и освобождение
файловых состояний.
[EN](../../lib/styxrpc/DEFERRED_IO.md) · [RU](../../lib/styxrpc/DEFERRED_IO.ru.md).

## v0.1812 — cancel mounted VFS control waits in FlashVM tasks

The shared Styx client polls a stop flag across fragmented walks. The
standalone SDK and FlashVM tasks use the same cancellation rules for
metadata, open, directory steps and namespace mutations. A reply received
before flush retirement wins. A mutation without an acknowledgement
keeps its uncertain result.

Общий клиент Styx проверяет остановку на фрагментах обхода. SDK и задачи
FlashVM используют одни правила отмены для метаданных, открытия, чтения
каталога и изменений дерева. Исходный ответ, пришедший до завершения flush,
имеет приоритет. Изменение без ответа сохраняет неопределённый исход.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1811 — create and remove through mounted Styx trees

DisVM supports exclusive file creation and removal on writable mounts.
Standalone libstyxrpc serves the same ordinary `Tcreate` and `Tremove`
profile through opt-in callbacks. The shared Styx client preserves reply
and fid retirement semantics when a mutation is cancelled.

DisVM поддерживает исключительное создание и удаление файлов через
монтирование с правом записи. Libstyxrpc обслуживает тот же профиль
`Tcreate` и `Tremove` через явно подключаемые колбэки. Общий клиент Styx
сохраняет правила подтверждений и освобождения fid при отмене.
[EN](../../lib/styxrpc/examples/disvm/MUTATIONS.md) ·
[RU](../../lib/styxrpc/examples/disvm/MUTATIONS.ru.md).

## v0.1810 — cancel mounted writes and share the deferred Styx server

Detached FlashVM tasks can flush a pending file write. The C SDK preserves
confirmed byte counts while DisVM retires the targeted callback ticket.
The standalone Styx package and DisVM use the same original dispatcher
for both data directions. The paired test cancels a write after a short
acknowledgement, completes an independent read and reopens the file.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1809 — cancel mounted file reads in detached tasks

FlashVM tasks flush a pending file read through the hosted SDK. The
DisVM reverse dispatcher defers ordinary reads from interruptible providers
and retires the exact callback ticket on flush. A confirmed prefix remains
available to C callers. Paired tests hold two callback reads while the
movie reads an ordinary file, then cancel one and reopen its path.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1808 — maintain one Styx RPC wire contract

Coordinate protocol changes across native DisVM Styx RPC and standalone
libstyxrpc. Validate shared profiles over Styx with real DisVM and the C
SDK in both supported roles.

Изменения протокола согласуются между нативным Styx RPC в DisVM и
самостоятельной libstyxrpc. Общие профили проверяются по Styx на DisVM
и C SDK в обеих поддерживаемых ролях.
[EN](../../lib/styxrpc/README.md#protocol-compatibility-with-disvm) ·
[RU](../../lib/styxrpc/README.ru.md#совместимость-протокола-с-disvm).

## v0.1807 — cancel in-flight Styx data exchanges

The native Styx client checks the caller's stop flag while waiting for a
data reply. A transmitted request is flushed by tag. The SDK uses this
for Dis method calls, live image loads, typed channels and named
channels. A wire test holds each kind of data request and verifies that
another fid keeps working on the same session. Metadata and fid
retirement use the session's regular deadlines.
[EN](ASINC_CANCEL.md) · [RU](ASINC_CANCEL.ru.md).

## v0.1806 — cancel pending operations on live UniBus channels

Detached ActionScript tasks observe cancellation while sending, receiving
or selecting on a remote typed channel. The SDK clunks the operation fid
while retaining its issuing route and distinguishes cancellation before
an operation write from an uncertain outcome after writing. The paired
tests retain channels after module unload and reuse the same lease after
cancelling pending sends and receives.
[EN](STYX_RPC_CHANNELS.md) · [RU](STYX_RPC_CHANNELS.ru.md).

## v0.1805 — cooperative cancellation of pending Dis calls

Detached ActionScript tasks stop waiting on scalar, managed, graph and
channel method calls. The SDK distinguishes a stop before the first write
from cancellation after submission, clunks the exact call fid and revokes
the loan of argument channels. Native Dis owners observe scoped call
cancellation while parked on a local send, receive or alternation. The
paired test cancels all three waits while a separate proxy remains usable.
[EN](STYX_RPC_LIVE_DIS.md) · [RU](STYX_RPC_LIVE_DIS.ru.md).

## v0.1804 — explicit lifetime and cancellation for live Dis loads

The film and detached tasks can unload checked Dis proxies, retaining
any returned channels independently. DisVM cancels an admitted load at
its exact resident when the session clunks the pending request. Positioned
Limbo files can serve executable images and retire cancelled read tickets.
The paired test stalls one image read, cancels it, then loads successfully
from the same node and reuses more than 32 generations in sequence.
[EN](STYX_RPC_LIVE_DIS.md) · [RU](STYX_RPC_LIVE_DIS.ru.md).

## v0.1803 — scoped Dis calls from the playback owner

The stock FlashVM/DisVM pair gives the main movie its own reverse PID
and channel argument bus. A checked scoped method runs its wire exchange
away from the movie and serves only native program routes while waiting.
Paired interpreter and JIT tests over a local socket and TCP check direct
managed values, nested reference updates and live channels alongside a task.
[EN](STYX_RPC_LIVE_DIS.md) · [RU](STYX_RPC_LIVE_DIS.ru.md).

## v0.1802 — load an ordinary Dis library over the paired session

With `--live-dis-load`, ActionScript can open an ordinary file and call
`load()`. DisVM resolves the live path, stages the checked exports and
publishes an exact directory on the existing connection. The proxy and
returned channels retain that generation. Local socket and TCP tests in
the interpreter and JIT verify replacement with a live old proxy, scalar
and string calls, and lent and returned channels.
[EN](STYX_RPC_LIVE_DIS.md) · [RU](STYX_RPC_LIVE_DIS.ru.md).

## v0.1801 — validate a complete Dis interface before publication

The native Styx server can validate an owner's offer sequence in one pass.
It preserves compiler order, checks names, rejects partial or duplicate
offers and adds reverse-scope tags when the session supplies a reverse
root. Configured library exports use the same validation. Ordinary-file
load still needs the request endpoint, resident owner and route lifetime.
[EN](../../disVM/runtime/VFS-SCALAR-LOADED-PROFILE.md) ·
[RU](../../disVM/runtime/VFS-SCALAR-LOADED-PROFILE.ru.md).

## v0.1800 — private wire profile from a resident Dis instance

The owner can copy a complete sequence of compiled offers from one loaded
anchor. The names and the offers use the same gateway admission checks.
Interpreter and JIT checks verify the offer framing and the original
profile after image replacement. Remote ordinary-file loading still
requires an owner mailbox and session-scoped publication of call routes.
[EN](../../disVM/runtime/VFS-SCALAR-LOADED-PROFILE.md) ·
[RU](../../disVM/runtime/VFS-SCALAR-LOADED-PROFILE.ru.md).

## v0.1799 — compiled export discovery on a resident Dis instance

The Dis owner can list callable names on an existing loaded anchor and
bind local typed views without writing a profile file. Discovery and
linking use the same shape and frame checks. The native interpreter and
JIT tests retain two methods on the old instance while replacing their
source path with a different library. The old methods share data and a
fresh load sees the replacement. Remote loading of ordinary files still
needs a session request that starts the resident owner and publishes its
checked interface.
[EN](../../disVM/runtime/VFS-SCALAR-LOADED-EXPORTS.md) ·
[RU](../../disVM/runtime/VFS-SCALAR-LOADED-EXPORTS.ru.md).

## v0.1798 — scoped Dis calls and live channels in AS tasks

The stock paired player publishes a hidden reverse program tree on
the existing Styx connection. Each concurrent detached task borrows
a distinct caller PID and argument bus. A checked Dis proxy can lend
a local typed queue and return a live Dis channel in the same call.
The AS/Limbo test overlaps two calls and verifies independent replies.
The SDK test checks ordinary-path filtering and keeps a reverse fid
valid across an image replacement.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1797 — Dis module calls from native AS tasks

A detached task can open a published `.dis` image over the pair's mounted
VFS, load its checked proxy and call its methods after closing the open
handle. The independent fids preserve publication identity. The stock
DisVM/FlashVM check compiles both sides and covers a successful call and
a remote exception while the film polls the tasks. The worker can use
interfaces that require no reverse PID.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1796 — named rendezvous from native AS tasks

A detached task in a paired player can open the negotiated named channel
route through `vfs.chan` or `os.chan`. It waits on its own worker and closes
its enrollment on cancellation. The C SDK checks a stop hook between
reply polls. The player joins tasks before dropping their transport.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1795 — live mounted files in native AS tasks

Paired playback installs ordinary `vfs` and `os` for detached workers.
Each task has its own descriptors and current directory. The mixed
Limbo/AS check holds a worker read while the movie advances, then checks
the reply, writes through the live mount and verifies hidden names.
[EN](ASINC_VFS.md) · [RU](ASINC_VFS.ru.md).

## v0.1794 — copied arguments for native AS tasks

AS2 view carries the detached function's formals through FIR and SWL.
Calls to the compiled function accept up to eight positional arguments,
with exact arity. `Async.run` and the C worker API snapshot arguments and
the serializable closure in one graph, retaining aliases in the detached
heap. The paired-player test mutates a copied object through one argument
and reads it through another while the movie retains its original object.
[EN](ASINC_TASK.md) · [RU](ASINC_TASK.ru.md).

## v0.1793 — paired runtime and installed IDE

Limbo can issue a live Int32 reference to its own exported variable with
`Styxmodref.capturelocal`. The `Styxnamed.Message.Modref` variant carries
the descriptor in typed channel operations. Rebuild older Limbo typed
callers against the updated interface. The descriptor's on-wire format
is unchanged. [EN](../../disVM/runtime/STYX-MODULE-REFS.md) ·
[RU](../../disVM/runtime/STYX-MODULE-REFS.ru.md).

FlashVM can publish named UniBus exchange roots from the running script.
The C SDK owns each publication's generation and retires its fids on
withdrawal. Ordinary file operations hide these roots. The DisVM
namespace tests also verify new lookup and directory rewind on loss of
a higher-priority TCP Styx provider.
[EN](STYX_RPC_PUBLISH_MESSAGES.md) · [RU](STYX_RPC_PUBLISH_MESSAGES.ru.md) ·
[VFS](../../disVM/runtime/STYX-LIVE-REBIND.md).

The stock player can publish a typed channel factory with an ActionScript
object. Its Dis proxies keep the exact published image and reject calls
after withdrawal, even when a replacement uses the same name. The player
can enter the AVM1 debugger via `.state`, stop at an action offset, report
the stack, step and continue. The hosted Styx server initializes reply
fields deterministically, including the I/O unit used by repeat uploads.
[Modules](STYX_RPC_PUBLISH_OBJECT.md) · [Debugger](STYX_RPC_DEBUG.md).

AS2's closed, parameterless named `asinc` function profile runs on a
native worker. General closures and live VFS access from the workers
are separate from this profile. Loading an arbitrary unpublished Dis
file still requires a resident module owner.
[EN](../../compiler/ASINC.md) · [RU](../../compiler/ASINC.ru.md).

The installed menu 8 path has repeatable text, MDI, and SVG checks for
application files built with the project tools on CMake 3.10.2.
[EN](../../ide/DESKTOP-PAIRED.md) · [RU](../../ide/DESKTOP-PAIRED.ru.md).

Since v0.1792 the mounted pair can relay references to native variables
published by Limbo. In the current API the owning side supplies the live
reference and the SWF receives and forwards it over a named channel. DisVM
checks the exact Qid and path issued by its reverse server before opening
the local alias. Replacement at the same path invalidates the old aliases.
[EN](../../disVM/runtime/STYX-MODULE-REFS.md#export-owned-by-disvm) · [RU](../../disVM/runtime/STYX-MODULE-REFS.ru.md#экспорт-владельца-disvm).

In v0.1791, a mounted DisVM application captures an Int32 export on the
attached FlashVM and sends it through the ordinary named channel. AS can
update and return the same reference. Limbo opens returned references
through the original attachment, and restart retires the old generation.
[EN](../../disVM/runtime/STYX-MODULE-REFS.md) · [RU](../../disVM/runtime/STYX-MODULE-REFS.ru.md).

In v0.1790, a FlashVM pair can pass a live Int32 reference to an exported
module variable through an existing named channel. The receiver can forward
it and continue using the same export. Replacement retires references to
the previous generation, including when the new export has the same name.
[EN](STYX_RPC_PEER_CHANNELS.md#pass-an-exported-variable) ·
[RU](STYX_RPC_PEER_CHANNELS.ru.md#передача-переменной-модуля).

In v0.1789, two FlashVMs share named channels and live AS cells over the
already connected StyxRPC carrier. A native registry matches sends and
receives while movie owners wait. Local sockets and TCP exercise graph
transfer, reference forwarding and disconnect cleanup in both execution modes.
[EN](STYX_RPC_PEER_CHANNELS.md) · [RU](STYX_RPC_PEER_CHANNELS.ru.md).

In v0.1788, the two-player reference check binds aliases once and proves
that remote publication can arrive on a later frame. It also reads the
updated peer variable through a second proxy. The player reports frame
errors while DisVM can still inspect the status and upload a replacement.
[EN](STYX_RPC_PLAYER.md#run-acceptance) · [RU](STYX_RPC_PLAYER.ru.md#нативная-проверка).

In v0.1787, the paired DisVM directory export takes the current namespace
projection on the first zero-offset read. The paired check exercises
append, prepend, replacement and unmount from another Limbo thread
while FlashVM retains its original file descriptor.
[EN](../../disVM/runtime/STYX-LIVE-REBIND.md) · [RU](../../disVM/runtime/STYX-LIVE-REBIND.ru.md).

In v0.1786, mounted directory probes use the same host read-and-search
ceiling as directory open. The native suite verifies actual peer opens
and server refusals on both transports. The previously failing mount
scenarios run with their full protocol and retirement checks.
[EN](../../disVM/native/vfs/MOUNT-ACCESS.md) · [RU](../../disVM/native/vfs/MOUNT-ACCESS.ru.md).

In v0.1785, directory changes in the hosted callback tree invalidate only
the affected enumeration. FlashVM and Limbo can restart an existing
directory fid from zero over StyxRPC. The paired check covers multi-frame
directories, publication and withdrawal, and same-path replacement.
[EN](STYX_VFS_DIR_REWIND.md) · [RU](STYX_VFS_DIR_REWIND.ru.md).

In v0.1784, FlashVM and the hosted SDK withdraw one published callback
file at a time. Old fids expire, siblings keep working, and empty
implicit directories disappear from the live view. The paired
Limbo caller checks replacement and repeated publication.
[EN](STYX_RPC_RMNODE.md) · [RU](STYX_RPC_RMNODE.ru.md).

In v0.1783, FlashVM, Limbo and hosted C can publish fixed-length
VFS callback files with byte offsets. The two-way compiled pair tests
seek and binary I/O above 4 GiB over the existing libstyxrpc session.
[EN](../../disVM/runtime/STYX-NODE-OFFSETS.md) · [RU](../../disVM/runtime/STYX-NODE-OFFSETS.ru.md).

In v0.1782, Limbo publishes callback-backed files with any combination of
read, write and execute permissions. FlashVM uses ordinary VFS methods and
the existing execute service on its default libstyxrpc session. The paired
source check covers binary partial replies, access modes, refusal and withdrawal.
[EN](../../disVM/runtime/STYX-NODES.md) · [RU](../../disVM/runtime/STYX-NODES.ru.md).

In v0.1781, the stock DisVM pair publishes executable callbacks from Limbo.
FlashVM calls a live VFS entry through the shared libstyxrpc execute codec.
The paired checks build the Limbo callback and AS movie from source and
verify both directions, including fragmented binary replies and owner withdrawal.
[EN](../../disVM/runtime/STYX-EXEC-PUBLISH.md) · [RU](../../disVM/runtime/STYX-EXEC-PUBLISH.ru.md).

In v0.1780, `vfs.exec` and `os.exec` call executable nodes from AS on the
attached session. The stock two-player check builds both SWFs and tests
both service lanes over local streams and TCP in interpreter and JIT modes.
The live DisVM export filters reserved names from ordinary directories.
[EN](STYX_VFS_EXEC.md) · [RU](STYX_VFS_EXEC.ru.md).

In v0.1779, paired `vfs.newNode` supports the executable permission.
Limbo and the hosted C SDK invoke callback nodes over the existing mount.
The AS2, FIR and SWL pipeline builds the callback with named parameters
and a final return expression. The paired acceptance runs over local
streams and TCP in interpreter and JIT modes. [EN](STYX_RPC_NEWNODE.md) · [RU](STYX_RPC_NEWNODE.ru.md).

Checkpoint v0.1704: the workspace documentation viewer links independent Styx and libunibus source distributions, bilingual introductions, service tutorials and function dictionaries. Each library has a standard-library-only offline viewer. This changes documentation/export packaging; no Flash compatibility stage closes. [Libraries](../../lib/README.md).

Checkpoint v0.1703: the shared player exposes an explicit managed acquisition bridge for startup/root/child movie code and variable data, with purpose-aware raw VFS names and no native file/HTTP fallback. Real nested SWFs run in interpreter/JIT; Styx/S-record binding, streaming/input policy and physical acceptance remain open. [EN](MANAGED_SOURCE.md) / [RU](MANAGED_SOURCE.ru.md). No complete Flash compatibility stage closes.

Checkpoint v0.1702: opt-in confined directory anchors reject dot-dot and component/final symlink traversal for exported native resources. Ordinary anchors keep native semantics; Windows returns UNSUPPORTED. [Export SDK and boundaries](../../disVM/runtime/VFS-EXPORT.md). No full filesystem sandbox/Flash compatibility stage closes.

Checkpoint v0.1701: existing read/write opens use an explicit noncreating, nontruncating rwo mode with one shared cursor, supporting DisVM Sys.open(ORDWR). Legacy rw append-channel semantics remain separate. [EN/RU contract](../../disVM/runtime/PROVIDER-EVENT-FILES.md). No full VFS or Flash compatibility stage closes.

Checkpoint v0.1700: held POSIX directory anchors expose effective-ID access checks, including native groups/ACLs, without opening/truncating files. DisVM's explicit MAUTORWX union extension uses these checks before ordinary I/O. Windows relative access remains UNSUPPORTED. No Flash compatibility or complete VFS/security stage closes. [EN/RU contract](../../disVM/runtime/AUTO-UNION.md).

Checkpoint v0.1699: existing write-only opens use native O_WRONLY without create/truncate or read access, starting at offset zero. DisVM Sys.open(OWRITE) uses the same namespace selection and retirement as read-only opens. [EN/RU contract](../../disVM/runtime/WRITE-OPEN.md). Windows native-path adapter is implemented but untested; directory anchors remain unsupported there. No full VFS or Flash compatibility stage closes.

Checkpoint v0.1698: directory-relative removal unlinks final symlinks and removes only empty directories. DisVM Sys.remove retains namespace selection through native I/O; opened files/modules survive unlink. Windows backend remains UNSUPPORTED, complete VFS/union and all Flash compatibility stages stay open. [EN](DIRECTORY_REMOVE.md) / [RU](DIRECTORY_REMOVE.ru.md).

Checkpoint v0.1697: portable directory anchors retain POSIX directory identity through rename and support independent relative file/directory operations. DisVM namespace groups and in-flight imports retain these handles without global execution exclusion. Windows returns UNSUPPORTED; physical non-Linux acceptance, full Chan/provider VFS and all Flash compatibility stages remain open. [EN](DIRECTORY_ANCHORS.md) / [RU](DIRECTORY_ANCHORS.ru.md).

Checkpoint v0.1696: the portable mutex adapter supports a nonblocking ownership attempt. Dis collector channel observations conservatively retain a channel when the queue is occupied, avoiding cell-to-queue / ALT queue-to-cell deadlock. Forced-contention acceptance includes a blocking negative control. No Flash compatibility stage closes.

Checkpoint v0.1695: a copied AVM1 closure executes on an independent OS worker after sender destruction. [Contract](WORKER_FUNCTION.md). This does not close AS asinc lowering, frame capture synchronization or any compatibility stage.

Checkpoint v0.1694: a separately compiled C namespace example reuses rooted native methods/accessors, exercises actual GC and linked AS/SWF property writes, and documents host-state ownership. [Example](../examples/embedding/native_module/README.md). This is not a dynamic library loader or full AS call-lowering milestone; no compatibility stage closes.

Checkpoint v0.1693: native colour contour ranges share whole-field shaping and scroll; the IDE presents lazy revision-bound Dis palettes without advancing the input ticket. [EN](TEXT_COLOR_RANGES.md) / [RU](TEXT_COLOR_RANGES.ru.md). Full AS mixed-font/HTML TextFormat and physical platform acceptance remain open; no compatibility stage closes.

Checkpoint v0.1678: the Dis desktop captures real solid MovieClip geometry into independent native commands and rasterizes only damaged tiles on up to four workers. Keyboard admission no longer waits for raster completion; owner/VM/channel isolation and legacy timeline behavior remain explicit. [EN](RENDER_ASYNC.md) / [RU](RENDER_ASYNC.ru.md). Arbitrary-SWF capture, persistent tile pools and physical platform performance remain open.

Checkpoint v0.1672: explicit Dis IDE export uses OS-exclusive binary creation through the shared file port. Existing paths/symlinks are preserved; byte/CLI and concurrent-create fixtures are separate from physical platform acceptance. [Contract](EXCLUSIVE_FILES.md). No Flash compatibility milestone closes.

Checkpoint v0.1657: our Coco/R interface library resolves outer aliases through lexical scopes; the native C backend emits canonical primitive ABI metadata. [EN](../../compiler/limbo/frontend/ALIASES.md) / [RU](../../compiler/limbo/frontend/ALIASES.ru.md). Inferno dial/file2chan updates and our published exact-control-write correction pin the core at 0ac9d293. Full body typing/FIR lowering, composite ABI and physical platform milestones remain open.

Checkpoint v0.1656: six incoming Inferno Sys commits plus our published pipe element-layout correction pin the selected core at 9ee638bb. The NC64 host captures twelve Sys builtin frames/results and validates previous owners. [EN](../../disVM/runtime/SYS_CAPTURE.md) / [RU](../../disVM/runtime/SYS_CAPTURE.ru.md). Full Sys/native platform and Flash compatibility milestones remain open.

Checkpoint v0.1655: detached editor paths render on a persistent background worker; latest-frame queue bounds stale work. Layout/AS/GC and SDL remain owner-only. [EN](RENDER_ASYNC.md) / [RU](RENDER_ASYNC.ru.md). Full SWF async rendering and physical platform acceptance remain open.

Checkpoint v0.1654: our Coco/R Limbo compiler emits checked native C frames/signatures/maps for an explicit scalar classic32/NC64 profile. A runnable, every-line-commented C/Limbo module tutorial verifies GC, errors and channel ownership. Direct Dis channels remain available alongside AS presentation and parallel native raster jobs. [EN](../../disVM/runtime/NATIVE_MODULES.md) / [RU](../../disVM/runtime/NATIVE_MODULES.ru.md). Composite ABI types, complete AS/widget migration and physical platform acceptance remain open; no Flash compatibility stage closes.

Checkpoint v0.1653: the limited AS2 IDE view now follows frontend → FIR → peepholes → SWO → SWL → SWF and executes in FlashVM; browser policy stays in Limbo with multiline/mouse/parent actions. Current-run zoom/caret formatting is synchronized. [EN](../../compiler/as2/view/README.md) / [RU](../../compiler/as2/view/README.ru.md). Full AS2, all widget migration, file trees and complete debugging remain open; no Flash compatibility stage closes.

Checkpoint v0.1652: graphical selected-entry browsing runs in Limbo over the typed directory owner; ticket/revision checks and dirty-source admission precede file adoption. Renderer receives bounded labels only. [EN](../../ide/dis/GRAPHICAL-BROWSER.md) / [RU](../../ide/dis/GRAPHICAL-BROWSER.ru.md). This closes no Flash compatibility stage or complete debugger milestone.

Checkpoint v0.1651: Limbo directory owners support bounded IDE browsing through typed channels and OS ports. Explicit instruction limits supersede the legacy slice budget at quantum 1. [EN](../../ide/dis/DIRECTORIES.md) / [RU](../../ide/dis/DIRECTORIES.ru.md). This adds no graphical file-tree or completed debugger milestone and closes no Flash compatibility stage.

Checkpoint v0.1650: native filesystem metadata and bounded directory cursors live in OS-selected ports. DisVM maps stat/fstat/dirread without OS headers; [EN](../../disVM/runtime/FILESYSTEM.md) / [RU](../../disVM/runtime/FILESYSTEM.ru.md). Windows/macOS/Android native acceptance remains open; no Flash compatibility stage closes.

Workspace checkpoint v0.1565: reviewed Inferno Rune/Type guards and channel-owned Unicode source clipboard run in the experimental matched Dis/FlashVM host. Path transaction growth preserves public semantics. [Clipboard contract](../../ide/dis/CLIPBOARD.md). This does not close any of the nine Flash compatibility stages or physical/platform acceptance.

Checkpoint v0.1563: public path append stages transformed source fragments and reserves destination growth geometrically. Allocation/transform failures preserve commands and contour state; no compatibility stage closes. [EN](PATH_APPEND_GROWTH.md) / [RU](PATH_APPEND_GROWTH.ru.md).

Build/runtime checkpoint v0.1534: local channels add an explicit rendezvous mode and mutex-protected native waiter snapshots. Dis host adapters reuse FlashVM platform files/sockets/threads; experimental native register isolation is not full parallel-VM/GC acceptance. No compatibility stage is closed. See [shared host and native threads](../../disVM/host/README.md).

Build checkpoint v0.1531: the native library and reference SWF runner build with real CMake 3.10.2. Build-only Python discovery compatibility; no runtime/graphics compatibility stage is closed. See [workspace build paths](../../README-FIRSTSTEPS.md).

Checkpoint v0.1524 / Контрольная точка v0.1524: tiny public round-stroke queries avoid squared-distance underflow. Seventeen new fixtures; 360 no-graphics Release and 182 no-graphics ASan/UBSan executables pass. All nine stages and reference/device acceptance remain open. [EN](PUBLIC_ROUND_SCALE.md) / [RU](PUBLIC_ROUND_SCALE.ru.md).

Checkpoint v0.1504 / Контрольная точка v0.1504: nearby translated Bezier controls retain extrema through exact local subtraction. Seventeen new fixtures; fresh no-graphics Release 149 and no-graphics ASan/UBSan 149 pass. Earlier native AGG/JIT 395 passed before workspace maintenance; interrupted text-JIT sanitizer run is not counted. All nine stages and physical/reference acceptance remain open. [EN](TRANSLATED_CURVE_EXTREMA.md) / [RU](TRANSLATED_CURVE_EXTREMA.ru.md).

Checkpoint v0.1484 / Контрольная точка v0.1484: 378 native direct-launch, 132 no-graphics CTest, 132 ASan/UBSan CTest checks pass. Tiny cubic derivative scaling preserves analytic extrema and round bounds; an executable C89 example demonstrates the public path API. General numerical/reference/device acceptance and all nine stages remain open. [EN](CUBIC_EXTREMA_SCALING.md) / [RU](CUBIC_EXTREMA_SCALING.ru.md).

Checkpoint v0.1464 / Контрольная точка v0.1464: 360 native, 114 no-graphics, 114 ASan/UBSan tests pass. Stable Y-column measurement preserves tiny nonzero stroke bounds; excessive affine components remain rejected. General transform/raster metrics, reference/devices and all nine stages remain open. [EN](SECONDARY_AXIS_BOUNDS.md) / [RU](SECONDARY_AXIS_BOUNDS.ru.md).

Checkpoint v0.1445 / Контрольная точка v0.1445: 343 native, 97 no-graphics, 97 ASan/UBSan tests pass. Subnormal tangent normalization, round-cap distances and bevel orientation are corrected. All nine stages and reference/device acceptance remain open. [EN](SUBNORMAL_STROKE_NORMS.md) / [RU](SUBNORMAL_STROKE_NORMS.ru.md).

Checkpoint v0.1427 / Контрольная точка v0.1427: 329 native, 83 no-graphics, 83 ASan/UBSan tests pass. Nonzero stroke tangents survive squared-length underflow. All nine stages and device/reference acceptance remain open. [EN](SCALED_STROKE_TANGENTS.md) / [RU](SCALED_STROKE_TANGENTS.ru.md).

Checkpoint v0.1421 / Контрольная точка v0.1421: 325 native, 79 no-graphics, 79 ASan/UBSan tests pass. Exact adaptive relative vectors extend linear Bezier bounds; arbitrary curves, transform metrics, reference/devices and all nine stages remain open. [EN](ADAPTIVE_CURVE_BOUNDS.md) / [RU](ADAPTIVE_CURVE_BOUNDS.ru.md).

Adaptive exact linear vectors / Адаптивные точные линейные векторы: [EN](ADAPTIVE_CURVE_BOUNDS.md) / [RU](ADAPTIVE_CURVE_BOUNDS.ru.md). Exact subtraction and integral scaled vectors extend non-round segment bounds beyond the absolute lattice; all nine stages remain open.

Checkpoint v0.1400 / Контрольная точка v0.1400: 307 native, 61 no-graphics, 61 ASan/UBSan tests pass. Certified lattice-linear Beziers and bounded unordered controls share exact segment caps/joins. General non-round curves, transform metrics, reference/devices and all nine stages remain open. [EN](LINEAR_CURVE_BOUNDS.md) / [RU](LINEAR_CURVE_BOUNDS.ru.md).

Certified linear Bezier bounds / Сертифицированные линейные Bezier: [EN](LINEAR_CURVE_BOUNDS.md) / [RU](LINEAR_CURVE_BOUNDS.ru.md). Exact lattice collinearity and bounded unordered controls reuse segment caps/joins. All nine stages remain open.

Checkpoint v0.1379 / Контрольная точка v0.1379: 289 native, 43 no-graphics, 43 ASan/UBSan tests pass. Ordered axis Beziers share exact segment cap/join bounds. General non-round curves, nonuniform metrics, full reference/device acceptance and all nine roadmap stages remain open. [EN](AXIS_CURVE_BOUNDS.md) / [RU](AXIS_CURVE_BOUNDS.ru.md).

Monotone axis Bezier bounds / Границы монотонных осевых Bezier: [EN](AXIS_CURVE_BOUNDS.md) / [RU](AXIS_CURVE_BOUNDS.ru.md). Supported caps/joins share exact segment geometry for ordered axis controls. General non-round curves and all nine stages remain open.

Checkpoint v0.1358 / Контрольная точка v0.1358: 276 native (275 selected + vector_paths), 22 no-graphics, 22 ASan/UBSan tests pass. Analytic round quadratic/cubic bounds exclude isolated moves; managed paths remain quadratic-only. Non-round curves, transform metrics, full reference/device acceptance and all nine stages remain open. [EN](ROUND_CURVE_BOUNDS.md) / [RU](ROUND_CURVE_BOUNDS.ru.md).

Analytic round-curve bounds / Аналитические round-границы кривых: [EN](ROUND_CURVE_BOUNDS.md) / [RU](ROUND_CURVE_BOUNDS.ru.md). Native quadratic/cubic centerline extrema exclude isolated moves and constant segments; managed quadratic bounds share the result. Other curve styles and all nine roadmap stages remain open.

Round/hairline bounds continuation: [EN](ROUND_STROKE_BOUNDS.md) / [RU](ROUND_STROKE_BOUNDS.ru.md). All straight cap/join styles share the geometric walker; zero width contributes one destination unit and empty strokes contribute no extent. Curves remain conservative; all nine stages remain open.

Script lineStyle options v0.1304–v0.1324: SWF8 and unloaded host contexts now accept round/none/square caps and round/bevel joins through the existing ActionScript method. Current state publishes atomically after ordered conversion and allocation; new paths copy selectors, completed paths retain their own styles, and clear restores defaults. Missing/undefined thickness disables strokes; finite width clamps to 0..255 and optional undefined color/alpha retain defaults. SWF1-7 ignore extra arguments without conversion. Hinting, non-normal scale modes, miter and unknown options return explicit unsupported status without partial publication; non-finite width/color/alpha remain invalid. Eighteen new fixtures cover solid/gradient geometry, six widths and default/disable cases, version gates, unsupported/NUL/non-finite errors, separate records and resets, eighteen gradient styles, 48 curve/corner cases, 96 quality cases, bounds/hits, mixed fill state, six ordered callback failure stages plus native GC rejection/recovery and deliberate fill side effects, six C++ allocation-fault publication sweeps, six duplicates, 24 graphs through both binary and channel after sender teardown, four OS workers with 96 render/GC epochs, eighteen real AVM1 cases, 36 interpreter/manual/native-JIT configurations with native-entry counters and frame actions across sixteen alternating seeks. A fully commented C89 tutorial verifies bounds, a square-only corner hit and available raster alpha, with explicit roots for its result object. Validation passes 247 selected native tests including the tutorial, 18 SDK-free no-graphics tests (17 fixtures and tutorial), 17 ASan/UBSan tests (16 fixtures and tutorial) plus allocation with explicit --no-faults, and source/example checks. JIT evidence is native; real C++ fault sweeps pass natively and without graphics. Sanitizer unwind limits remain and LeakSanitizer is disabled. Public C89 ABI, callback IDs and wire formats stay unchanged. Full coercion/reference raster, pre-SWF6 method visibility, miter/hinting/non-scaling, exact curves/nonuniform metrics, Cairo and physical-platform acceptance remain open. All nine stages remain open. [Contract](SCRIPT_STROKE_STYLES.md).

Параметры script lineStyle v0.1304–v0.1324: SWF8 и незагруженный host принимают round/none/square и round/bevel через существующий AS-метод. Текущий стиль публикуется атомарно после упорядоченных преобразований и выделений; новый путь копирует selectors, завершённый сохраняет стиль, clear возвращает defaults. Отсутствие/undefined thickness отключает штрих; конечная ширина ограничивается 0..255, undefined color/alpha сохраняют defaults. SWF1-7 игнорируют дополнительные аргументы без преобразований. Hinting, non-normal scale, miter и неизвестные опции явно неподдержаны без частичной публикации; неконечные width/color/alpha недопустимы. Восемнадцать fixtures проверяют сплошную/градиентную геометрию, шесть ширин и defaults/disable, версии, unsupported/NUL/неконечные значения, отдельные записи и сброс, 18 градиентных стилей, 48 кривых/углов, 96 качеств, bounds/hit, независимость заливки, шесть этапов ошибок callbacks с восстановлением GC-барьера и явными побочными эффектами fill, шесть серий отказов C++-памяти, шесть дубликатов, 24 графа через binary и канал после удаления отправителя, четыре OS-потока с 96 циклами render/GC, 18 реальных AVM1 случаев, 36 конфигураций интерпретатора/manual/native JIT со счётчиками нативных входов и действия кадров при 16 чередующихся seek. Полностью комментированный C89-пример проверяет bounds, square-only hit и доступный пиксель, явно удерживая объект результата. Пройдены 247 выбранных нативных тестов с примером, 18 SDK-free тестов без графики (17 fixtures и пример), 17 ASan/UBSan (16 fixtures и пример), allocation с явным --no-faults и проверки исходников/примеров. JIT подтверждён нативно; реальные C++-отказы проверены нативно и без графики. Sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI, callback ID и wire-форматы сохраняются. Полная coercion/reference-приёмка, видимость до SWF6, miter/hinting/non-scaling, точные кривые/неравномерные метрики, Cairo и реальные платформы открыты. Все девять этапов открыты. [Контракт](SCRIPT_STROKE_STYLES.ru.md).

Selected stroke bounds v0.1285–v0.1303: straight paths with a non-round cap or bevel join now measure finite bodies, cap corners and outer round-sector extrema instead of expanding every path box as a round stroke. getBounds, root dimensions and non-shape point hits share the result; getRect stays stroke-free. Empty selected strokes and isolated Moves do not create extents; mixed fill/stroke paints retain the union. The private allocation-free walker rejects curves transactionally. Managed curves use an explicit conservative fallback, widened by sqrt(2) for square caps. Seventeen new fixtures cover analytic axial and independent diagonal equations, outer sectors and short edges, contour closure, empty geometry, transactional errors, 24 SWF paint/style cases, 120 width cases, twelve curve envelopes, restored metadata, 96 uniform transforms plus 24 complete collapses, sixteen mixed/degenerate graphs, root dimension reads/writes and hit boxes, 96 stage-quality cases, 24 graphs through binary/channel after sender teardown, replacement and sixteen seeks, four workers with 96 bounds/GC epochs and 24 managed C++ allocation-fault sweeps. Validation passes 228 selected native regressions, all 17 fixtures in the SDK-free no-graphics interpreter profile, 16 ASan/UBSan fixtures plus allocation with explicit --no-faults, and documentation/example checks. Real allocation failures pass natively; sanitizer unwinding remains limited and LeakSanitizer is disabled. Public C89 ABI, wire formats and legacy round-only bounds policy stay unchanged. Exact curve bounds, round hairline discrepancies, nonuniform/shear metrics, unsupported LINESTYLE2 options, independent full Flash reference acceptance, Cairo and physical platforms remain open. All nine stages remain open. [Contract](STROKE_BOUNDS.md).

Границы выбранных штрихов v0.1285–v0.1303: прямые пути с некруглым торцом или bevel измеряются по телам отрезков, углам торцов и экстремумам внешних round-секторов вместо общего расширения рамки как для round. Результат общий для getBounds, размеров корня и hitTest без shape; getRect остаётся без толщины. Пустой штрих и одиночный Move не создают границ, смешанная заливка/линия сохраняет объединение. Внутренний обход без выделений атомарно отклоняет кривые; управляемые кривые используют явный консервативный fallback, расширенный для square в sqrt(2) раз. Семнадцать fixtures проверяют осевые и независимые диагональные уравнения, внешние сектора и короткие рёбра, замыкание, пустую геометрию, ошибки, 24 сочетания SWF-стилей, 120 ширин, 12 оболочек кривых, метаданные, 96 равномерных преобразований и 24 полных схлопывания, 16 смешанных/вырожденных графов, чтение/запись размеров корня и hit boxes, 96 качеств Stage, 24 графа через binary/канал после удаления отправителя, замену персонажа и 16 seek, четыре потока с 96 циклами bounds/GC и 24 серии отказов C++-памяти. Пройдены 228 выбранных нативных регрессий, все 17 fixtures в SDK-free интерпретаторе без графики, 16 ASan/UBSan плюс allocation с явным --no-faults и проверки документации/примеров. Реальные отказы проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI, wire-форматы и прежняя политика round-only bounds сохраняются. Точные границы кривых, расхождение round hairline, неравномерные/shear метрики, неподдержанные опции LINESTYLE2, полная независимая Flash-приёмка, Cairo и реальные платформы открыты. Все девять этапов открыты. [Контракт](STROKE_BOUNDS.ru.md).

Cap/join-aware shape hits v0.1267–v0.1284: MovieClip point hitTest with shape=true now queries finite stroke bodies, selected round/butt/square ends and round/bevel outer joins for restored solid, linear/focal-gradient and bitmap paints. One own-scalar validator serves drawing and querying; absent selectors remain round. Curves retain bounded adaptive chords. Sixteen new fixtures cover analytic equations, short-edge outer sectors, contour topology, curve queries, legacy round equivalence, argument/metadata rejection, 24 SWF paint/style combinations, 120 width cases, 96 uniform transformations, 96 quality cases, 24 graphs through binary and channel after sender destruction, replacement and sixteen seeks, four workers with 96 query/GC epochs and 24 managed allocation-fault sweeps. Validation passes 187 selected native regressions plus the separate legacy MovieClip shape-hit regression, all 16 fixtures in a fresh SDK-free no-graphics interpreter build, 15 ASan/UBSan fixtures and allocation with explicit --no-faults. Real allocation failures pass natively; sanitizer unwinding remains limited and LeakSanitizer is disabled. Public C89 ABI and serialization formats are unchanged. Exact bounds, nonuniform/shear width metrics, unsupported LINESTYLE2 options, independent full Flash reference acceptance, Cairo and physical platforms remain open. All nine stages remain open. [Contract](STROKE_HIT_TEST.md).

Геометрический shape hitTest v0.1267–v0.1284: точечный MovieClip.hitTest с shape=true учитывает конечные тела отрезков, round/butt/square торцы и внешние round/bevel соединения сплошных, линейных/фокальных градиентных и bitmap-линий. Валидация собственных скаляров общая с отрисовкой; отсутствие selectors сохраняет round. Кривые используют ограниченное адаптивное деление. Шестнадцать новых fixtures проверяют независимые уравнения, внешние сектора коротких рёбер, топологию, кривые, прежний round, аргументы/метаданные, 24 сочетания SWF-стилей, 120 ширин, 96 равномерных преобразований, 96 качеств, 24 графа через binary и канал после уничтожения отправителя, замену персонажа и 16 seek, четыре потока с 96 циклами запроса/GC и 24 серии отказов памяти. Пройдены 187 выбранных нативных регрессий плюс отдельный прежний MovieClip shape-hit, все 16 fixtures в новой SDK-free сборке интерпретатора без графики, 15 ASan/UBSan и allocation с явным --no-faults. Реальные отказы памяти проверены нативно; sanitizer unwinding ограничен, LeakSanitizer отключён. Публичный C89 ABI и сериализация не меняются. Точные bounds, неравномерные/shear метрики, неподдержанные опции LINESTYLE2, полная независимая Flash-приёмка, Cairo и реальные платформы остаются открытыми. Все девять этапов открыты. [Контракт](STROKE_HIT_TEST.ru.md).

Current cap/join checkpoint: [symmetric caps and bevel joins](STROKE_CAPS.md) / [симметричные концы и bevel](STROKE_CAPS.ru.md). Miter, asymmetric caps and all nine stages remain open.

Current image-stroke checkpoint: [bitmap LINESTYLE2 strokes](BITMAP_STROKES.md) / [bitmap-обводки LINESTYLE2](BITMAP_STROKES.ru.md). Other stroke semantics and all nine stages remain open.

Current stroke checkpoint: [bounded LINESTYLE2](SHAPE4_STROKES.md) / [ограниченные обводки LINESTYLE2](SHAPE4_STROKES.ru.md). Round solid/gradient strokes and NoClose are available; other stroke semantics and all nine stages remain open.

Current file-graphics checkpoint: [SWF8 DefineShape4 fills](SHAPE4_FILLS.md) / [заливки DefineShape4](SHAPE4_FILLS.ru.md). LINESTYLE2 and focal endpoints remain open; all nine stages remain open.

Interior radial focal fills/strokes: [EN](FOCAL_GRADIENTS.md) / [RU](FOCAL_GRADIENTS.ru.md). Endpoints and all nine stages remain open.


Linear-light RGB gradient fills/strokes: [EN](LINEAR_RGB_GRADIENTS.md) / [RU](LINEAR_RGB_GRADIENTS.ru.md). This extension does not close any roadmap stage.


Gradient strokes and bounded SWF8 lineGradientStyle: [EN](GRADIENT_STROKES.md) / [RU](GRADIENT_STROKES.ru.md). All nine stages remain open.


Gradient spread extension: see [current contracts and remaining work](GRADIENT_SPREAD.md). This does not close any roadmap stage.


TextField visible-line observers and metered descriptor admission: [EN](TEXT_VISIBLE_EVENTS.md) / [RU](TEXT_VISIBLE_EVENTS.ru.md). All nine roadmap stages remain open.


TextField text/style scroll observers: [EN](TEXT_EDIT_EVENTS.md) / [RU](TEXT_EDIT_EVENTS.ru.md). Supported native content/current-format edits notify changed ranges. Input, mixed styled/display-list text and all nine roadmap stages remain open.


TextField geometry observers: [EN](TEXT_GEOMETRY_EVENTS.md) / [RU](TEXT_GEOMETRY_EVENTS.ru.md). Dimensions and layout-policy range changes publish before synchronous callbacks. Input, full reference text acceptance and all nine roadmap stages remain open.


Bounded explicit TextField scroll observers: [EN](TEXT_SCROLL_EVENTS.md) /
[RU](TEXT_SCROLL_EVENTS.ru.md). Field-first synchronous delivery, graph-owned
listeners and reentrant snapshots are implemented. Geometry-wide notifications,
input and complete TextField acceptance remain open; all nine stages remain open.


Bounded host-created TextField scrolling: [EN](TEXT_SCROLL.md) /
[RU](TEXT_SCROLL.ru.md). Native viewport geometry, AS2 offsets, translated
contours and graph ownership are implemented. Full HTML/mixed-font/event/display-list
TextField acceptance and all nine roadmap stages remain open.


Prepared root MP3 seek alignment: [EN](MP3_FRAME_SEEK.md) /
[RU](MP3_FRAME_SEEK.ru.md). Signed authored positions and transactional desktop
navigation are implemented; full reference source-time/read-ahead/A/V acceptance,
child streams and negative initial latency remain open. No roadmap stage closes.


Принят пользователем 12 октября 2026 года. Основной ориентир дальнейшей
разработки. Исходная контрольная точка: v0.14. Добавление этого документа в
v0.15 не означает появления новых возможностей VM.

Цель: полная реализация Flash SWF ≤ 8 и соответствующих AS1/AS2 API,
запрошенные расширения, JIT и поддержка Windows/Linux/macOS/Android.
Требования: C89/C++98, без STL-контейнеров; платформенные адаптеры в ports/;
внешние библиотеки в external/, статическое подключение; читаемый код и
комментарии, тесты, документация на русском и английском.

## Просмотрщик документации (реализован в v0.544)

Пользователь 2026-10-17 запросил отдельный браузерный просмотрщик после текущих
работ. Запускаемый Python-файл разместить в корне репозитория; остальные файлы
движка — в `doku_viewer/`. Поддерживать Python 2.7.9 и Python 3: локальный HTTP
сервер, рендер Markdown и навигация по корневым README, основной документации,
каталогу примеров и README каждого примера. Сохранять относительные ссылки,
якоря и переходы назад. Ссылки на исходники открывать внутри просмотрщика с
подсветкой синтаксиса (например, Pygments), нумерацией строк и прокруткой к
нужной строке. Версии зависимостей для Python 2/3 выбирать явно; проверить обе
ветки интерпретатора отдельно, не выдавая запуск на Python 3 за проверку 2.7.9.
При реализации документировать установку, запуск и ограничения; сервер по
умолчанию слушает loopback, доступ к файлам ограничен деревом репозитория.

Deferred documentation viewer: root Python launcher, engine in `doku_viewer/`,
Python 2.7.9/3 compatibility, browser Markdown navigation across README/docs/
examples, and syntax-highlighted source links with exact line navigation.
Implemented in v0.544: see [viewer guide](../doku_viewer/README.md).
Implementation does not close the remaining roadmap stages.

## Структура репозитория с v0.572 / Repository layout

Компонент VM целиком расположен в `flashVM/`. Пути проекта в этом плане
считаются относительно него. В корне остаются общая MIT-лицензия, README
на двух языках и `view_docs.py`, передающий запуск просмотрщику FlashVM.
Компиляторы в будущем будут отдельными соседними компонентами.
Из корня: `cmake -S flashVM -B flashVM/build`; из компонента прежние команды
сохраняются. Перенос не закрывает стадии 1–9.

The VM component now lives in `flashVM/`; project paths in this roadmap are
relative to it. The repository root retains the shared license, bilingual
READMEs and a delegating documentation launcher. Future compilers will be sibling
components. This layout change does not complete any roadmap stage.

## Этапы

Таблица ниже сохраняет исходные направления плана: её перечисления не являются
актуальным списком полностью отсутствующих функций. Текущее резюме существующей
реализации и незакрытой приёмки: [ROADMAP_STATUS.md](ROADMAP_STATUS.md).
Подробные проверенные сценарии: [COMPATIBILITY_STATUS.md](COMPATIBILITY_STATUS.md).

| № | Этап | Исходный объём плана (не текущий список отсутствующих функций) |
| --- | --- | --- |
| 1 | Простые типы и стандартные объекты | Полноценные UTF-16 строки, встроенный NUL, одиночные суррогаты, Unicode-регистр; оставшаяся семантика Object/Array, наследуемые индексы, заимствованные методы, registerClass. |
| 2 | Интерпретатор AVM1 | DefineFunction2, регистры и preloads, связанность arguments с параметрами, области видимости, интерфейсы, исключения и точные правила преобразований для разных версий SWF. |
| 3 | MovieClip и сцена SWF | Связать модель MovieClip с ресурсами и display list SWF; attach/duplicate, глубины, кадры, маски, размеры, shape hit testing, drag/input, загрузка клипов и создание текстовых полей. |
| 4 | Графика, текст и мультимедиа | Градиенты, bitmap-заливки, фильтры и blend modes; полное поведение TextField/TextFormat, встроенные и системные шрифты; звук, потоковое аудио и видео соответствующих версий Flash. |
| 5 | Остальные стандартные API | Полный перечень объектов и методов AS1/AS2 и реализация недостающих: загрузчики, XML, сетевые объекты, SharedObject, события, ввод и системные службы. |
| 6 | Расширения FlashVM | Согласованная модель потоков, каналов, мутексов, метатаблиц и сериализации всех объектов, включая встроенные; перенос ресурсных аннотаций; сетевые обрывы, устаревшие ссылки и распределённые блокировки; API C-расширений по образцу Lua. |
| 7 | GC и отладчик | Подтвердить полноту корней AVM1, нативных функций и новых подсистем, финализацию и циклы при конкуренции; дедлоки с привязкой к исходникам, перехват и заморозка посылок каналов для анализа. |
| 8 | JIT | Генерация кода ARM, ARM64, x86, x64, RISC-V и RISC-V64; согласование с GC, исключениями, отладчиком и интерпретатором; проверка эквивалентности исполнения. |
| 9 | Переносимость и выпуск | Реальные сборки и запуски на Windows, Linux, macOS и Android; статические зависимости, выбранные графические адаптеры, документация RU/EN и воспроизводимые архивы с полной историей Git. |

Все этапы остаются открытыми; реализованные части не означают завершения этапа.
Конкретные подтверждённые возможности исходной точки и ограничения описаны в
[STANDARD_OBJECTS.ru.md](STANDARD_OBJECTS.ru.md), [PROPERTY_WATCH.md](PROPERTY_WATCH.md)
и [OBJECTS_CHECKPOINT.md](OBJECTS_CHECKPOINT.md).

## Завершение функциональности FlashVM-плеера до полной поддержки SWF ≤ 8

Устранение оставшихся функциональных ограничений плеера: аудиокодеки и смешивание
звука, дочерние потоки, синхронизация аудио/видео, перемотка, графика, текст,
AS1/AS2 API, таймлайн, JIT, конкурентность, GC и отладчик. Проверки на реальных
устройствах и платформах учитываются отдельно.

Этот раздел объединяет функциональную приёмку стадий 1–8, не заменяет их и не
считает сборку или тест на dummy-устройстве завершением функциональности.
Наличие отдельных API не закрывает автоматическое поведение настольного плеера.

| Направление | Оставшаяся приёмка |
| --- | --- |
| Аудиокодеки | MP3: поддержанный bounded decoder/player [EN](MP3_AUDIO.md) / [RU](MP3_AUDIO.ru.md), free-format добавлен [EN](FREE_FORMAT_MP3.md) / [RU](FREE_FORMAT_MP3.ru.md), CRC защищённых областей [EN](MP3_CRC.md) / [RU](MP3_CRC.ru.md), остаются короткие события без framing evidence, negative latency в DefineSound и reference seek; неоднозначные длины неполных ADPCM-пакетов (явный C-путь: [EN](STREAM_ADPCM_COUNTED.md) / [RU](STREAM_ADPCM_COUNTED.ru.md)), корректные задержки/seek и независимые эталонные отсчёты. |
| Смешивание | Stream PCM и событийные голоса с одним насыщением, точный retry, хвосты и управление в общем плеере. Первый ограниченный C-путь: [EN](STREAM_EVENT_MIX.md) / [RU](STREAM_EVENT_MIX.ru.md); адаптер точного retry очереди: [EN](MIX_QUEUE.md) / [RU](MIX_QUEUE.ru.md). Ограниченная desktop root-интеграция: [EN](DESKTOP_MIX.md) / [RU](DESKTOP_MIX.ru.md); root-события через gates/authored Stop: [контракт](MIXED_GATES.ru.md); адаптивный остаток FIFO и точный short retry: [контракт](ADAPTIVE_TAILS.ru.md); opt-in finite TAIL без свежего padding: [контракт](FINITE_TAILS.ru.md); конечные event-only хвосты и завершение FIFO: [контракт](EVENT_TAILS.ru.md); раздельный BASE/TAIL dequeue-учёт: [контракт](MIX_ORIGIN_CLOCK.ru.md); дочерние потоки и полная reference/A/V приёмка mixing остаются открытыми. |
| Дочерние потоки | Отдельное состояние каждого клипа, загрузка/удаление, остановка, навигация и общий микшер. |
| A/V и перемотка | Согласованные часы, дрейф, pause/seek/loop и взаимодействие потоковых звука/видео. |
| Графика и текст | Полная матрица тегов, заливок, масок, фильтров, шрифтов и TextField/TextFormat с эталонами. |
| AS1/AS2 и таймлайн | Пооперационная/пометодная матрица, преобразования, наследование, события, загрузки и управление сценой. |
| JIT | Эквивалентность интерпретатору, исключения/GC/debugger, каждый заявленный backend. |
| Конкурентность, GC, отладчик | Корни, финализация, каналы/мутексы, гонки/дедлоки и отладка нативных подсистем. |

Functional completion of the FlashVM player for full SWF ≤ 8 support is tracked
separately from physical-device/platform acceptance. These are acceptance areas,
not claims that every listed component is absent or complete. The detailed
compatibility registry and revision guides record actual implemented subsets.

## Порядок работы и контроль выполнения

Ближайший порядок: этап 1 → этап 2 → этап 3 → этапы 4 и 5.
Этапы 6 и 7 сопровождают разработку каждого объекта и подсистемы; их проверки
нельзя откладывать до конца. Этап 8 требует устойчивой семантики интерпретатора.
Платформенные проверки этапа 9 наращиваются по мере реализации, затем проходят
общую приёмку.

Перед продолжением разработки читать этот план и выбирать следующий конкретный
пункт. Вести реестр совместимости SWF/AS с отметками «отсутствует», «реализовано»,
«проверено», «завершено». Для проверенных пунктов указывать реальные тесты,
конфигурации и оставшиеся ограничения. Пересматривать реестр при изменениях.
Закрывать этап только после подтверждающих тестов и обновления RU/EN документации.
Не оценивать процент готовности или срок без полного реестра и основания.

Каждый коммит: повысить версию, использовать английское сообщение с префиксом
v<версия>, провести необходимые проверки. Внутренний Git основной. По действующей
команде пользователя обновлять зеркало после каждого коммита без force push,
с HTTP-буфером 67108864; после fetch проверять серверный коммит. Это правило
действует до нового указания пользователя.

## Итоговая приёмка

- Реальные SWF версий до 8 включительно и сравнение поведения с эталоном;
  полный реестр объектов, методов, Action-кодов и поддерживаемых SWF-тегов.
- Сериализация и десериализация всех заявленных типов через очередь, файл и сеть;
  циклы, общие ссылки, ресурсы и метатаблицы; исключения с кодом, текстом и контекстом.
- Повреждённые входные данные, отказы выделения памяти, финализация, корни GC;
  проверки памяти с явно указанными ограничениями инструментов.
- Длительные многопоточные и сетевые испытания, обрывы соединений и дедлоки;
  работоспособность средств отладки.
- Совпадение результатов интерпретатора и каждого заявленного JIT backend.
- Сборка и запуск на каждой целевой платформе и проверка поддерживаемых адаптеров.
- Документация и примеры RU/EN; исходники с полной историей Git в архиве с версией.
  Технические результаты выдаются отдельным архивом и не коммитятся.

Уточнение выдачи от пользователя 15 октября 2026 года: продолжать в существующей
рабочей копии и обновлять только зеркало. Не создавать и не выдавать архивы
исходников/локального Git до новой явной просьбы. Это заменяет прежнюю выдачу
архивов; проверки воспроизводимости и сохранение истории в зеркале остаются.

Количество прошедших тестов само по себе не доказывает полноту совместимости.
Особенно велики оставшиеся объёмы MovieClip/SWF, мультимедиа и JIT.

## English reference

This is the user-approved completion roadmap, adopted on 12 October 2026.
The implementation baseline is v0.14; v0.15 records the plan without adding VM
features. All nine stages remain open:

1. Complete primitive types and Object/Array semantics, including full UTF-16.
2. Complete AVM1 execution, Function2, registers, arguments and version semantics.
3. Integrate MovieClip with the full SWF display list and resource model.
4. Complete graphics, text, audio and video for the supported Flash versions.
5. Inventory and complete the remaining standard AS1/AS2 objects and APIs.
6. Complete threads, channels, mutexes, metatables, graph transport and Lua-style
   C extensions, including remote failures and shared resource identity.
7. Verify GC roots/cycles/finalization throughout, and complete debugger support
   for source locations, deadlocks and intercepted/frozen channel payloads.
8. Implement and verify ARM/ARM64/x86/x64/RISC-V/RISC-V64 JIT backends.
9. Verify real Windows/Linux/macOS/Android builds and deliver documented releases.

Work through stages 1, 2 and 3 first, then 4 and 5. Stages 6 and 7 accompany all
implementation work. JIT depends on stable interpreter semantics. Platform
verification grows throughout and is part of final acceptance.

Read this roadmap before resuming development. Maintain a detailed compatibility
inventory with absent/implemented/tested/complete states, test evidence, profiles
and limitations. Do not close a stage without acceptance tests and RU/EN docs.
Do not claim a percentage or deadline without an evidence-based inventory.
Final acceptance requires real SWFs, reference comparisons, malformed-input and
allocation-failure tests, graph transport tests, concurrency/network endurance,
GC/memory checks, JIT equivalence and real runs on every target platform.
Keep C89/C++98 and project-owned containers; static libraries belong in external/,
platform adapters in ports/. Internal Git is authoritative. Increment the version
for each commit and use an English v<version> subject. The current standing user
instruction authorizes a verified mirror update after every commit until revoked.
Ship versioned source archives with full Git history and separate validation
archives. Never commit generated validation logs.

Delivery update, 15 October 2026: the user's current instruction is to continue
in the existing checkout and update the verified mirror only. Do not create or
export source/local-Git archives unless explicitly requested again. This replaces
the earlier archive-delivery requirement, while build reproducibility and full
history preservation in the mirror remain acceptance requirements.

## Контрольная точка v0.346 / Native checkpoint

По указанию пользователя 15 октября приоритет текущей работы перенесён на
работающий JIT и возможность запускать интерпретатор. Добавлен явный Linux
x86-64 backend для ограниченного подмножества AVM1 с примером запуска; см. JIT.md.
Это начало реализации стадии 8, не её закрытие. Предыдущая семантика VM,
полнота инструкций, остальные backend и платформенная приёмка остаются открытыми.

The user reprioritized working JIT/interpreter use on 15 October. v0.346 adds an
explicit Linux x86-64 native subset and runnable C89 example (JIT.md). Stage 8
remains open: this is not full AVM1 coverage, automatic compilation, other-CPU
code generation or cross-platform acceptance.

Контрольная точка v0.347: по уточнению пользователя добавлены опции interpreter/JIT
при входе, переключение для следующих кадров во время исполнения, автоматический
контекстный кеш и явный диагностический replay с логом/статистикой. См.
EXECUTION_MODES.md. Активный native-кадр не переписывается; побочные эффекты
повтора не откатываются. Полнота backend/AVM1 и стадии 8/9 остаются открытыми.

v0.347 adds user-requested runtime mode selection/switching and opt-in interpreter
exception replay with logs/statistics. See EXECUTION_MODES.md. Active native
frames are not deoptimized in place; replay is not state rollback. Full native
coverage and roadmap acceptance remain open.

Контрольная точка v0.348: добавлены Linux ABI encoders x86, ARMv7 A32, ARM64,
RV32I и RV64I, а также исключение тел с breakpoint из JIT, примеры workers и
нескольких VM. См. JIT_ARCHITECTURES.md. Новые ISA проверены в Unicorn; полные
сборки/запуски VM на чужих CPU и ОС не проверены. Стадии 8/9 остаются открытыми.

v0.348 adds five Linux machine encoders and interpreter-only breakpoint bodies,
plus worker/multiple-VM examples. New ISA evidence is synthetic-helper emulator
execution, not full foreign-CPU/OS acceptance; stages 8/9 remain open.

Контрольная точка v0.349: повторяемые Release-профили AGG/Cairo/minimal,
проверочный прогон с журналами и статусом ошибок, ADB-адаптер исполнения CTest.
Кросс-сборка больше не регистрирует Python-сценарии, запускающие целевые бинарники
на хосте в обход адаптера. См. PLATFORM_VALIDATION.ru.md. Реальные запуски
Windows/macOS/Android и окончательная приёмка всех стадий по-прежнему необходимы.

v0.349 adds native release-profile validation and an explicit-device Android
CTest adapter. Cross-builds omit host-only process harnesses instead of launching
foreign binaries locally. See PLATFORM_VALIDATION.md. This is stage 9 validation
infrastructure; it does not close any stage or supply missing target-OS evidence.

v0.350 extends the native subset with SetVariable, DefineLocal/DefineLocal2,
GetMember/SetMember and Delete/Delete2 using the shared interpreter C services.
JIT_REFERENCES.md records host/SWF4–8, GC/setter/exception and allocation checks.
Это расширение стадии 8; полнота AVM1 и итоговая приёмка всех стадий ещё открыты.

v0.351 adds native float/double literals and seven unary operations with shared
interpreter numeric decoding, explicit/automatic execution checks and restricted
memory-tool coverage (JIT_NUMBERS.md). Полная семантика AVM1, оставшиеся подсистемы
и реальные запуски других ОС по-прежнему необходимы для закрытия всех стадий.

v0.352 adds native register reads/stores over shared prepared Function2/legacy
banks and rooted native root-block banks. JIT_REGISTERS.md records versioned,
manual/automatic, GC and allocation checks. Это ещё один проверяемый пункт стадии
8; полнота всех стадий, другие CPU/ОС и финальная приёмка остаются открытыми.

v0.353 adds ConstantPool and indexed Push to native execution, with captured
activation snapshots, runtime branch-dependent selection and scoped nested-body
restoration (JIT_POOLS.md). Все форматы Push представлены в нативном подмножестве;
полная реализация инструкций, остальных подсистем и приёмка всех стадий ещё нужны.

## v0.354: native method dispatch

CallMethod/NewMethod use shared rooted AVM1 services, preserving count/name
validation, ordered arguments, nullish-owner behavior and constructor semantics.
JIT_METHODS.md records host/SWF4–8, explicit/automatic, GC, exception and
allocation checks. Именованные вызовы, остальные инструкции и все стадии
роудмапа, включая реальные запуски других платформ, остаются открытыми.

## v0.355: native named calls

CallFunction/NewObject use shared rooted lexical/target lookup and invocation.
JIT_NAMED_CALLS.md records versioned host/SWF4–8 comparisons, local/qualified
function names, literal loaded constructor names, collecting name/count coercion,
exceptions and allocation failures. Автоматический JIT проверен для обоих тел
вложенного вызова. Все стадии и реальные запуски других платформ ещё открыты.

## v0.356: native target selection

SetTarget/SetTarget2 use shared versioned selection and scene validation.
JIT_TARGETS.md records host/SWF4–8 comparisons, literal/dynamic/missing/removed
paths, collecting path coercion, exceptions, compile/invoke allocation failures
and suspended-target restoration. Все стадии и приёмка других CPU/ОС открыты.

## v0.357: native string Actions

Twelve string Actions now share counted/versioned interpreter services, preserving
conversion order, rooted operands and existing SWF4–5 ASCII/character limits.
JIT_STRINGS.md records exact UTF-16, missing-input, manual/automatic, collecting/
throwing coercion, allocation and returned-text lifetime checks. Полная строковая
совместимость Flash, другие инструкции и все стадии приёмки ещё открыты.

## v0.358: native Array/Object initializers

InitArray/InitObject use shared count normalization and construction, preserving
entry order, independent missing pair members, own Array slots and counted keys.
JIT_LITERALS.md records versioned native/interpreted, collecting/throwing callback,
allocation and result-lifetime checks. Определения функций, остальные инструкции
и полная совместимость и приёмка всех стадий ещё открыты.

## v0.359: native legacy comparisons and logic

Equals/Less and And/Or use shared versioned coercion and metamethod services.
JIT_LEGACY.md records 1944 primitive combinations in three execution modes,
missing inputs, numeric conversion order, collecting/throwing left/right hooks
and allocation failures. Остальные инструкции, полная совместимость и все стадии
приёмки, включая реальные запуски других CPU/ОС, остаются открытыми.

## v0.360: native class Actions

Extends/Implements/InstanceOf/Cast share rooted class/interface services.
JIT_CLASSES.md records isolated versioned execution, interface snapshots,
collecting/throwing accessors and primitive boxing, missing operands and allocation
failures. Полная семантика Flash, остальные инструкции и все стадии открыты.

## v0.361: repeatable encoder validation gate

validate_platform.py --jit-emulator resolves the configured Release generator
from CTest, records Unicorn version and runs freshly generated ISA/ABI fixtures.
Failures and optimized Python cannot produce passing emulation evidence; five
host-only orchestration tests cover failure states and stale-fixture isolation.
PLATFORM_VALIDATION.md records usage and scope. Это инфраструктура стадий 8/9,
а не реальный запуск полной VM на других CPU/ОС или завершение стадий.

## v0.362: native display-property and path Actions

GetProperty/SetProperty/TargetPath share rooted scene and counted-path services.
JIT_DISPLAY.md records isolated host/SWF4–8 execution, target selection, ordered
collecting/throwing coercion, skipped readonly/invalid writes, counted native paths
and allocation failures. Остальные поля, полная семантика Flash и все стадии
приёмки, включая реальные запуски других CPU/ОС, остаются открытыми.

## v0.363: native effect Actions

Trace/Throw/GetTime/RandomNumber share rooted execution and exception services.
JIT_EFFECTS.md records host/SWF4–8 equivalence, collecting/throwing conversions,
trace sink failures, exact random state, clock samples and allocation failures.
Полная совместимость Flash, остальные инструкции и реальные запуски на других
ОС остаются открытыми; ни одна стадия не закрыта.

## v0.364: native enumeration Actions

Enumerate/Enumerate2 share rooted qualified/plain lookup and property-name snapshots.
JIT_ENUMERATE.md records host/SWF4–8 equivalence, counted/hidden/inherited keys,
MovieClip lookup, collecting/throwing conversions/getters, allocation failures and
exact stack bounds. Полная совместимость Flash и реальные запуски других ОС/CPU
остаются открытыми; ни одна стадия не закрыта.

## v0.365: native timeline Actions

NextFrame/PreviousFrame/Play/Stop/GotoFrame/GotoLabel/GotoFrame2 share intrinsic
timeline services, rooted request conversion and versioned target selection.
JIT_TIMELINE.md records isolated host/SWF4–8 equivalence, bounds/labels/bias,
collecting/throwing coercion, changed targets, malformed records and compile/invoke
allocation failures. Полная сцена SWF, совместимость Flash и реальные запуски
других ОС/CPU остаются открытыми; ни одна стадия не закрыта.

## v0.366: native clone, remove and drag Actions

CloneSprite/RemoveSprite/StartDrag/EndDrag share rooted native scene services.
JIT_SCENE.md records isolated host/SWF4–8 equivalence, intrinsic clone/removal,
selected-target repair, ordered collecting/throwing coercion, detached drag roots,
EndDrag exception/retry and allocation failures. Полная совместимость сцены Flash,
оставшиеся инструкции и реальные запуски других ОС/CPU остаются открытыми.
Ни одна стадия не закрыта.

## v0.367: native frame waits and counted skips

WaitForFrame/WaitForFrame2 share rooted availability queries and native conditional
branches over complete source records. JIT_WAIT_FRAMES.md records host/SWF4–8
equivalence, strict text/missing inputs, collecting/throwing conversion, compile/
invoke allocation failures, invalid targets and exact early/implicit-End budgets.
Неподдерживаемые блоки, полная совместимость Flash и реальные запуски других
ОС/CPU остаются открытыми; ни одна стадия не закрыта.

## v0.368: native URL and stored-frame dispatch

GetURL/GetURL2/Call share rooted host/frame services. Validated stored frame
blocks now follow automatic JIT selection with named-breakpoint exclusion.
JIT_DISPATCH.md records host/SWF4–8 behavior, counted requests, ordered GC/throws,
nested frame/pool/target preservation, bounded recursion/budget, fallback and
compile/invoke allocation failures. Полная совместимость Flash, browser/streaming
и реальные запуски других ОС/CPU остаются открытыми; ни одна стадия не закрыта.


v0.369: bounded stored-frame diagnostic replay preserves implicit End framing;
`execution_mode_frame_replay` checks host/SWF4–8 and success/throw retries.
Диагностический повтор сохраняет границы кадра с неявным End, исходное исключение,
бюджет и корни. This correction does not close any roadmap stage; все стадии открыты.


v0.370: DefineFunction/DefineFunction2 compile to rooted native creation/publication.
Shared interpreter/native materialization retains executed constant pools, lexical
closures, parameter registers and preload metadata; nested unsupported bodies fall
back independently. JIT_DEFINITIONS.md / .ru.md record tests and remaining gaps.
Нативные определения функций проверяются с GC/setter-исключениями, повреждёнными
записями и отказами памяти. With/Try и полная совместимость остаются открытыми;
ни одна стадия не закрыта.


v0.371: native With owns compiled child bodies and shares rooted operands,
registers, executed pools and instruction accounting. Nested Return propagates;
lexical scopes and code activity unwind on errors/GC/OOM. Aggregate native bytes
include children; 64-level nesting and breakpoint/cache behavior are tested.
JIT_WITH.md / .ru.md record evidence and limits. Try/remaining Actions, full
conformance and real foreign-platform acceptance remain open; все стадии открыты.


v0.372: native Try/Catch/Finally shares compiled block state with With, roots
suspended baselines/returns/exceptions/host bindings, restores rich faults and
preserves versioned catch-name/register rules. Root JIT selection now contains
allocation failure before breakpoint lookup. JIT_TRY.md / .ru.md document tests,
non-script error behavior and remaining conformance/platform gaps. Ни одна стадия
не закрыта; полная совместимость и реальные запуски других ОС остаются открытыми.


v0.373: borrowed loaded negative-length splice uses signed own insertion keys,
captured conversion bounds and rooted empty removals; native negative storage
and signed overflow remain unsupported. Этапы остаются открытыми.
See [EN](ARRAY_NEGATIVE_SPLICE.md) / [RU](ARRAY_NEGATIVE_SPLICE.ru.md).

Validation v0.373: 769 AGG / 769 Cairo / 750 minimal Release checks pass after
private-header rebuild and ELF permission repairs/reruns; five restricted
heap/global ASan+UBSan splice checks pass (stack ASan/LSan disabled).


v0.374: loaded borrowed push/pop/shift/unshift accept negative own lengths;
signed keys, distinct length/deletion rules, flags, budgets and allocation
cleanup are covered. See [EN](ARRAY_NEGATIVE_ENDS.md) / [RU](ARRAY_NEGATIVE_ENDS.ru.md).
Все стадии остаются открытыми; native negative storage/overflow remain open.

Validation v0.374: all 771 AGG / 771 Cairo / 752 minimal Linux Release checks
have passing evidence after ELF execution-permission repairs and failed-test
reruns. Five restricted heap/global ASan+UBSan checks pass (stack ASan and LSan
disabled): both new end-operation tests, legacy push/unshift and negative splice.


v0.375: loaded slice preserves negative signed length through bound conversion
and copies selected own negative keys for borrowed/native sources. Dense holes,
raw accessors, source retention, budget and allocation cleanup are covered.
See [EN](ARRAY_NEGATIVE_SLICE.md) / [RU](ARRAY_NEGATIVE_SLICE.ru.md).
Все стадии остаются открытыми; signed overflow/result Int32 bounds remain.

Validation v0.375: 773 AGG / 773 Cairo / 754 minimal Linux Release checks
have passing evidence (AGG/Cairo ELF permission repairs and failed-test reruns;
minimal passed the full run directly). Five restricted heap/global ASan+UBSan
checks pass: both negative-slice tests, both negative-end tests and legacy slice.
Stack ASan and LeakSanitizer remain disabled in this environment.


v0.376: loaded generic shift/unshift/reverse/splice drop the arbitrary 65536
source-length restriction; charged loops keep shared budget/cancellation policy.
Successful native/borrowed traversal, SWF4–8 budget failure and allocation/GC/retry
are covered; host/sort limits remain. [EN](ARRAY_LOADED_LARGE_MUTATION.md) /
[RU](ARRAY_LOADED_LARGE_MUTATION.ru.md). Все стадии остаются открытыми.

Validation v0.376: all 775 AGG / 775 Cairo / 756 minimal Linux Release checks
have passing evidence after nine ELF permission repairs and failed-test reruns
(4 AGG, 2 Cairo, 3 minimal). Five restricted heap/global ASan+UBSan checks pass,
including both new large-mutation checks, legacy unshift/splice flags and negative
end operations. Stack ASan and LeakSanitizer remain disabled. The new scoped
constant header also passes a strict C89 syntax probe.


v0.377: loaded native/borrowed sort and sortOn drop the positive 65536 bound.
Partial rooted input capture, descending reversal and index output are charged;
large permutation/index sorting and budget/OOM/GC/retry are covered. Host bounds
remain. [EN](ARRAY_LOADED_LARGE_SORT.md) / [RU](ARRAY_LOADED_LARGE_SORT.ru.md).
Все стадии остаются открытыми.

Validation v0.377: all 777 AGG / 777 Cairo / 758 minimal Linux Release checks
have passing evidence after five ELF permission repairs (2/2/1) and six failed-test
reruns, including the dependent timezone profile runner. Six restricted heap/
global ASan+UBSan checks pass: both new large-sort checks, legacy allocation,
comparator, snapshot and no-op checks. Stack ASan and LeakSanitizer remain
disabled. The revised scoped constant header passes strict C89 syntax checking.
Original external SWF traces were not rerun; no new external oracle pass is claimed.


v0.378: SWF4–6 display paths accept non-ASCII names through allocation-free
Flash UTF-16-unit lowercase comparison; SWF7–8/host remain sensitive. Child/alias
lookup, counted NUL/surrogates, collecting script getters, OOM/retry and native/
interpreted target selection are covered. [EN](MOVIECLIP_UNICODE_PATHS.md) /
[RU](MOVIECLIP_UNICODE_PATHS.ru.md). Все стадии остаются открытыми.

Validation v0.378: all 781 AGG / 781 Cairo / 762 minimal Linux Release checks
have passing evidence after six ELF execution-permission repairs and failed-test
reruns (two per profile). Seven restricted heap/global ASan+UBSan checks pass:
four new Unicode path/target checks plus existing resolver, JIT target and point
case checks. Stack ASan and LeakSanitizer remain disabled. Both revised scoped
constant headers pass strict C89 syntax checking. No new external SWF oracle
or foreign-OS runtime acceptance is claimed.


v0.379: indexed MovieClip width/height reads use parent-space vector bounds,
including descendant transforms and singular ancestors. Traversal snapshots and
native barriers protect reentrant removal; coercion GC, errors/OOM, aliasing and
interpreter/explicit/automatic JIT are covered. Writes and full resource/stroke/
named dimension semantics remain open. [EN](MOVIECLIP_INDEXED_SIZE.md) /
[RU](MOVIECLIP_INDEXED_SIZE.ru.md). Все стадии остаются открытыми.

Validation v0.379: all 785 AGG / 785 Cairo / 766 minimal Linux Release checks
have passing evidence after nine executable-permission repairs on eight ELF
files and targeted reruns (four repair operations AGG, three Cairo, two minimal).
Eight restricted heap/global ASan+UBSan checks pass: the four new dimension
checks plus standard MovieClip, AVM1/JIT display properties and geometry
allocation. Stack ASan and LeakSanitizer remain disabled. No new external SWF
oracle or foreign-OS runtime acceptance is claimed. All nine stages remain open.


v0.380: SWF4–6 registerClass linkage names use shared Flash unit folding for
registration, C lookup/removal and native attach/duplicate/fallback selection.
Case replacement publishes constructor and new spelling atomically; GC/transfer,
OOM/retry and interpreted/explicit/automatic CallMethod are covered. Separate
global environments and exact mixed-movie provenance remain open.
[EN](OBJECT_REGISTER_CLASS_CASE.md) / [RU](OBJECT_REGISTER_CLASS_CASE.ru.md).
Все стадии остаются открытыми.

Validation v0.380: all 789 AGG / 789 Cairo / 770 minimal Linux Release checks
have passing evidence after three ELF execution-permission repairs and targeted
reruns (one AGG, two Cairo; minimal passed initially). Eight restricted heap/
global ASan+UBSan checks pass: four new registry/scene/JIT cases plus existing
C89 registry, name/transfer, sprite resources and duplicate-version checks.
Stack ASan and LeakSanitizer remain disabled. No new original external SWF
oracle or foreign-OS run is claimed. All nine roadmap stages remain open.


v0.381: loaded InstanceOf replaces the 4096-node rejection/linear visited
scan with an identity hash set and shared native execution accounting. Cyclic
8192-node true/false graphs, nested/unlimited/saturated budgets, OOM/GC/retry
and large interpreter/explicit/automatic native membership are covered. Array
retains its accounting through the shared scope alias. Ordinary prototype bounds
and host policy remain. [EN](INSTANCE_OF_GRAPH_WORK.md) /
[RU](INSTANCE_OF_GRAPH_WORK.ru.md). Все стадии остаются открытыми.

Validation v0.381: all 792 AGG / 792 Cairo / 773 minimal Linux Release checks
have passing evidence; AGG/Cairo passed initially, minimal required one ELF
execution-permission repair and targeted rerun. Eight restricted heap/global
ASan+UBSan checks pass: three new graph/native checks, existing membership
callbacks/allocation/data and large-sort/negative-end Array regressions.
Stack ASan and LeakSanitizer remain disabled. The new native polling and revised
membership constants headers pass a strict C89 syntax probe. No new original
external SWF oracle or foreign-OS acceptance is claimed. All nine stages remain open.


v0.382: loaded String.split removes its 65536-field runtime rejection;
loaded split/indexOf/lastIndexOf share nested execution work for scan positions,
comparisons and split UTF-16 copies. Large results, failed long prefixes,
finite/unlimited/saturated/nested budgets, OOM/GC/retry and interpreter/native
calls are covered. Host bounds and existing SWF delimiter/limit rules remain.
[EN](STRING_LOADED_WORK.md) / [RU](STRING_LOADED_WORK.ru.md).
Все стадии остаются открытыми.

Validation v0.382: all 796 AGG / 796 Cairo / 777 minimal Linux Release checks
have passing evidence after three ELF execution-permission repairs and targeted
reruns (two AGG, one minimal; Cairo passed initially). Eight restricted heap/
global ASan+UBSan checks pass: four new work/allocation/callback/native cases
plus legacy split/search/receiver and character-allocation checks. Stack ASan
and LeakSanitizer remain disabled. The revised String constants header passes
a strict C89 syntax probe. No new original external SWF oracle or foreign-OS
run is claimed. All nine roadmap stages remain open.


v0.383: SWF7–8 interface snapshot capture/inspection shares native AVM1 work;
budget/OOM failure preserves edges and first-installation state. Validated
loaded zero-count/primitive/SWF4–6 noops avoid direct-service root allocation.
The full 65536-reference bound, GC, saturation, allocation sweeps and interpreted/
explicit/automatic native failure/retry are covered. Host/count policies remain.
[EN](IMPLEMENTS_WORK.md) / [RU](IMPLEMENTS_WORK.ru.md).
Все стадии остаются открытыми.

Validation v0.383: all 799 AGG / 799 Cairo / 780 minimal Linux Release checks
have passing evidence after five ELF execution-permission repairs and targeted
reruns (two AGG, three Cairo; minimal passed initially). Eight restricted heap/
global ASan+UBSan checks pass: three new declaration/work cases, existing
snapshot allocation/transport, membership data/large-graph and collecting
membership-callback regressions. Stack ASan and LeakSanitizer remain disabled.
No new original external SWF oracle or foreign-OS run is claimed.
All nine roadmap stages remain open.


v0.384: loaded Number.toString nondecimal values follow pinned Int32 truncation
and MIN-sentinel byte formatting without signed overflow. All 34 bases, fractions,
range/NaN/Infinity inputs, captured radix coercion, OOM/GC/transfer and native/
interpreted results are covered. Decimal and unloaded host formats remain.
Historical player-specific behavior is not certified.
[EN](NUMBER_LOADED_RADIX.md) / [RU](NUMBER_LOADED_RADIX.ru.md).
Все стадии остаются открытыми.

Validation v0.384: all 803 AGG / 803 Cairo / 784 minimal Linux Release checks
have passing evidence after nine ELF execution-permission repairs and targeted
reruns (four AGG, four Cairo, one minimal). Eight restricted heap/global
ASan+UBSan checks pass: four new radix/callback/allocation/native cases plus
legacy radix/conversion, C89 standard Number and native numeric regressions.
Stack ASan and LeakSanitizer remain disabled. The new scoped radix constants
header passes a strict C89 syntax probe. No original external SWF oracle or
foreign-OS acceptance was added. All nine roadmap stages remain open.


v0.385: SetProperty width/height computes both intrinsic scales from
untransformed vector/descendant bounds using pinned rotation rules. Singular
ancestors, degenerate geometry, coercion GC/detachment, atomic OOM/errors and
interpreted/explicit/automatic native writes are covered. Named dimensions and
full geometry conformance remain open.
[EN](MOVIECLIP_DIMENSION_WRITES.md) / [RU](MOVIECLIP_DIMENSION_WRITES.ru.md).
Все стадии остаются открытыми.

Validation v0.385: all 807 AGG / 807 Cairo / 788 minimal Linux Release checks
have passing evidence after six ELF execution-permission repairs and targeted
reruns (one AGG, two Cairo, three minimal). Eight restricted heap/global
ASan+UBSan checks pass: four new dimension write/allocation/callback/native
cases plus previous dimension reads, AVM1 display properties, native indexed
reads and geometry allocation. Stack ASan and LeakSanitizer remain disabled.
The revised MovieClip constants header passes a strict C89 syntax probe.
No new original external SWF oracle or foreign-OS run is claimed.
All nine roadmap stages remain open.


v0.386: loaded String range copies charge each emitted UTF-16 unit with shared
nested work, saturation/error atomicity and missing-argument noops.
RU: учёт копирования slice/substring/substr; все девять стадий открыты.


v0.387: concat/fromCharCode charge argument visits and UTF-16 output, sharing
work with callbacks. RU: общий бюджет построения строк; все стадии открыты.


v0.388: public loaded String casing charges UCS2 mapping and UTF-16 output
with shared work; internal property folding keeps its caller policy.
RU: учёт публичного изменения регистра; все девять стадий открыты.


v0.389: loaded charAt/charCodeAt share receiver/index callback work and charge
one extracted UTF-16 unit. RU: общий бюджет извлечения символа; стадии открыты.


v0.390: independent traced legacy/exact registerClass maps survive reload, GC,
channel transport and replacement OOM. Старые плоские записи сохраняют прежнюю
политику; полное разделение globals/base-clip provenance открыто. Все стадии открыты.


v0.391: retained source-movie metadata selects registerClass environment from
the activation base clip, independently of SetTarget/ambient version.
RU: версия базового клипа для регистрации; старые графы используют fallback. Стадии открыты.


v0.392: attach/duplicate/authored placement choose registered constructors by
source symbol version, including transported fallback maps.
RU: версия символа при создании экземпляров; старые библиотеки используют fallback. Стадии открыты.


v0.393: counted TextField storage preserves embedded NUL through layout, UTF-16
range edits, GC and binary/queue graph transport. RU: хранение текста с NUL.
Strict scalar text and native size bounds are retained; full TextField compatibility remains open.


v0.394: TextFormat validates complete counted alignment/font/URL/target values.
RU: скрытый NUL не обходит ограничения форматирования; стадии остаются открытыми.


v0.395: TextField graph restore enforces native byte/scalar storage bounds
before native/font allocation. RU: проверка повреждённых графов и отката. Стадии открыты.


v0.396: identical counted loaded TextField text assignment preserves current
format/layout; changed text applies future format. RU: повторное присваивание
сохраняет формат; host-политика прежняя. Стадии остаются открытыми.


v0.397 — этапы 6/7/9: явно включаемая передача функций интерфейсами оригинала,
включая C callback без кодека; существующий порт и поток брокера, ID цели/источника/
запроса, результаты и исключения. Эксклюзивная передача бездействующего контекста
обязательна; постоянное соединение и реентерабельные вызовы остаются открытыми.
См. REMOTE_FUNCTIONS.md / .ru.md. Все стадии открыты.

v0.398 — этапы 6/7: строгая проверка тела ответа функции; циклические аргументы,
алиасы получателя и возврат интерфейса C-функции. Все стадии открыты.

v0.399 — этапы 6/7/8: выделение URI до публикации цели, отказы памяти без лишних
корней и GC внутри оригинального prepared body с самоснятием привязки.
Откат экспортов всего графа и все стадии остаются открытыми.

v0.400 — этапы 6/7: вложенные интерфейсы функций одного брокера исполняются
на его потоке с графами и защитой оригинальных куч; предел 32 активных вызова.
A→B→A и возврат ошибок проверяются отдельно; циклы разных брокеров и все стадии открыты.

v0.401 — этапы 6/7/9: учебный пример C89 и запуск C callback без кодека между
двумя независимыми процессами; URI, ответ, NUL-исключение, статусы и исходная
userdata. Межплатформенная приёмка и все стадии остаются открытыми.

v0.402 — этапы 6/7/9: примеры между процессами, независимыми VM в разных потоках
и компьютерами LAN; настраиваемые bind/advertised host/port. Локальные проверки
не заменяют физические LAN/иные ОС; все стадии остаются открытыми.

v0.403 — этапы 6/7: отзыв одной исходной функции, новый URI при повторном
экспорте и фиксированные токены для удаления записей брокера без выделений.
Чужие цели/корни сохраняются; полный откат графа и все стадии остаются открытыми.

v0.404 — этап 9, документация: самостоятельные README EN/RU внутри примера
function_rpc: назначение, требования, сборка и три схемы запуска, CTest.
Исполнение и статусы стадий не изменены.

v0.405 — этапы 6/7: остановка с постоянными клиентскими контекстами мутексов
без выделений ключей; удерживаемые блокировки освобождаются, корни функций
сохраняются до отключения источника. Все стадии остаются открытыми.

v0.406 — этапы 6/7/9: граница C API при создании брокера удерживает исключения
конструкторов; OOM, занятый порт и повторный запуск проверяются отдельно.
Межплатформенная приёмка и все стадии остаются открытыми.

v0.407 — этапы 6/7/9: полная побайтовая проверка входящих ID и контекста
источника до создания peer/вызова функции; сырые TCP-пакеты и восстановление
проверяются отдельно. Все стадии остаются открытыми.

v0.408 — этап 9: VERSION.txt становится входом конфигурации CMake; обычная
сборка после изменения только версии обновляет метаданные. Проверка использует
рабочий модуль и временный проект, не изменяя репозиторий. Все стадии открыты.

### v0.409 — UTF-16 count memory / Память подсчёта UTF-16

Implemented allocation-free count queries and boxed String length validation;
see [UTF16_STRINGS.md](UTF16_STRINGS.md). Проверка без выделений добавлена;
этапы 1–9 остаются открытыми. Linux minimal Release: 822/822 CTests passed. Generated native-test launchers
restore executable mode before exec because the workspace resets file modes;
test bodies and assertions are unchanged. Other-platform acceptance remains open.

### v0.410 — UTF-16 buffer preflight / Проверка ёмкости UTF-16

Valid short buffers now publish required length without allocation or writes;
malformed input and overlapping copy behavior are preserved.
[Details / Подробности](UTF16_STRINGS.md). All nine stages remain open.

Validation v0.410 / Проверка: Linux minimal Release 822/822; AGG Release
4/4 focused string tests; heap/global ASan+UBSan 4/4. Generated native launchers
restore workspace executable permissions; stack ASan and LSan remain disabled.
No other-platform runtime or complete stage acceptance is claimed.

### v0.411 — one UTF-16 snapshot allocation / Одно выделение снимка

The sufficient-capacity C API copy reserves the measured UTF-16 size exactly,
removing geometric reallocation and transient old/new decoded arrays. Snapshot
semantics for overlapping input/output remain. A 257-unit regression allowing
exactly one allocation fails on v0.410 and passes after this change.
Копирование резервирует точный размер снимка одним выделением памяти; перекрытие
буферов поддерживается. Все девять стадий остаются открытыми.

Validation v0.411 / Проверка: minimal Release 822/822; AGG Release 4/4;
heap/global ASan+UBSan 4/4 string tests. Strict C89 public-header syntax passed.
Native test launchers restore executable modes; stack ASan/LSan are disabled.
Other platforms and complete Flash compatibility remain unverified.

### v0.412 — loaded parseInt / Загруженный parseInt

Separate SWF4–8 parsing now uses radix-before-text coercion, explicit-base
validation, raw hex/octal and counted-prefix rules; unloaded host behavior stays.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All stages remain open.
The scope at v0.412 was SWF ≤8. The SWF 9 and AVM2 work is tracked above.

Validation v0.412 / Проверка: Linux minimal Release 823/823 CTests; AGG Release
and heap/global ASan+UBSan each passed all three global-parsing executables.
Native launchers restore workspace executable modes; stack ASan/LSan disabled.
Other-platform runtime and all nine stage acceptance remain open.

### v0.413 — loaded parseFloat / Загруженный parseFloat

Separate SWF4–8 decimal accumulation now preserves pinned decimal rounding,
multiple-dot, missing-argument and wrapped-exponent behavior with counted scans.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All stages remain open.

Validation v0.413 / Проверка: minimal Release 824/824; AGG Release and
heap/global ASan+UBSan each passed all four global-parsing executables.
Native mode-restoring launchers used; stack ASan/LSan disabled.
Other-platform runtime acceptance and all nine stages remain open.

### v0.414 — parsing work/GC/JIT / Бюджет, GC и JIT разбора

Loaded numeric scans share nested AVM1 work and saturated counters. Exact quota,
allocation-failure cleanup and real interpreted/attached/automatic native call
regressions added. [EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md).
All nine stages remain open; no complete decoder/coercion budget is claimed.

Validation v0.414 / Проверка: minimal Release 827/827; AGG Release 7/7 and
heap/global ASan+UBSan 7/7 parsing/JIT tests. Native mode-restoring launchers
used; stack ASan/LSan disabled. All nine stage acceptances remain open.

### v0.415 — numeric leading whitespace / Ведущие пробелы чисел

Loaded Number/ToNumber and parseFloat now share Flash's four-unit leading-space
policy; host rules stay. SWF4 invalid-zero vs SWF5–8 NaN, counted surrogate/NUL,
traced GC and actual native entry regressions added.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All nine stages remain open.

Validation v0.415 / Проверка: minimal Release 829/829; AGG Release 9/9 and
heap/global ASan+UBSan 9/9 parsing/whitespace/JIT tests. Native mode-restoring
launchers used; stack ASan/LSan disabled. Other-platform acceptance remains open.

### v0.416 — shared decimal coercion / Общее десятичное преобразование

Loaded Number/ToNumber/numeric operands share reference-ordered decimal
accumulation with parseFloat; strict SWF5–8, relaxed SWF4 and raw integer radix
policies retained. Primitive decimal conversion removes temporary allocations.
[EN](GLOBAL_PARSING.md) / [RU](GLOBAL_PARSING.ru.md). All nine stages remain open.

Validation v0.416 / Проверка: minimal Release 832/832; AGG Release 12/12 and
heap/global ASan+UBSan 12/12 parsing/decimal/whitespace/JIT tests. Native launchers
restore workspace executable modes; stack ASan/LSan disabled. No other-platform
runtime acceptance or complete stage closure is claimed.

### v0.417 — apply preparation roots / Корни подготовки apply

Boxed receiver and partially captured arguments survive real script-getter GC.
Counted strings, cycles, errors/exceptions and retry covered in host/SWF4–8.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.417 / Проверка: minimal Release 833/833; AGG Release 2/2 and
heap/global ASan+UBSan 2/2 apply/function tests. Generated native launchers restore
workspace executable modes; stack ASan/LSan disabled. Foreign runtime acceptance
and all nine stages remain open.

### v0.418 — loaded apply length / Длина загруженного apply

Primitive lists supply zero arguments; own raw length uses version casing and
AVM1 Int32 conversion, with rooted collecting callbacks. Loaded negative/large
lengths remain explicitly bounded. [EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md).
All nine stages remain open.

Validation v0.418 / Проверка: minimal Release 834/834; AGG Release 3/3 and
heap/global ASan+UBSan 3/3 apply/function tests. Native launchers restore workspace
executable modes; stack ASan/LSan disabled. Other-platform acceptance remains open.

### v0.419 — apply property capture / Чтение свойств apply

Loaded native Number/Boolean/String/Date lists use ordinary named properties,
original getter receiver and retained snapshots across mutation/GC/failure.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.419 / Проверка: minimal Release 835/835; AGG Release 4/4 and
heap/global ASan+UBSan 4/4 apply/function tests. Native mode-restoring launchers
used; stack ASan/LSan disabled. Other-platform runtime acceptance remains open.

### v0.420 — incremental apply work / Постепенный apply с бюджетом

Loaded positive Int32 lists grow rooted capture under shared work; the former
65536 cap is removed. C/script 65537 slots, huge bounded allocation, OOM/unwind
and real native CallMethod checks added. Host/negative-length policy retained.
[EN](FUNCTION_APPLY.md) / [RU](FUNCTION_APPLY.ru.md). All stages remain open.

Validation v0.420: Linux minimal 838/838; AGG 7/7; heap/global ASan+UBSan 7/7.
Generated native-mode launchers compensate for workspace executable-mode resets.
Stack ASan and LeakSanitizer are disabled in this environment. Other platforms
and completion of all nine stages remain unverified/open.

## v0.421 — заимствованные адаптеры и невызываемые цели

В загруженных SWF4–8 заимствованные Function.call/apply возвращают undefined,
если у цели нет callback вызова. Упаковка this и подготовка длины/индексов apply
выполняются раньше: ошибки getter, исключения со встроенным NUL и исчерпание
квоты продолжают передаваться вызывающему. Host API сохраняет UNSUPPORTED;
прямой публичный вызов и C/script/удалённые вызываемые интерфейсы не меняются.
Основание — закреплённая версия Ruffle function.rs по ссылке выше.

function_borrowed_adapters воспроизводит прежний сбой и проверяет версии SWF4–8,
host, настоящую сборку GC внутри script getter, исключения, повторный вызов,
вызываемую цель и порядок проверки бюджета. jit_function_apply дополнен обоими
адаптерами через интерпретатор и два режима JIT с входом в машинный код.
Полная семантика super и Function, как и все девять стадий, остаётся открытой.

Проверено v0.421: Linux minimal 839/839; AGG 9/9; heap/global ASan+UBSan
9/9, включая регрессию удалённых функций. Использованы генерируемые средства
восстановления права запуска; stack ASan/LeakSanitizer отключены. Другие ОС
не проверены; все стадии остаются открытыми.

## v0.422 — super требует прямой диспетчеризации

Загруженные Function.call/apply считают сохранённый объект super не функцией,
несмотря на внутренний callback для прямого вызова родителя. Подготовка аргументов
выполняется до undefined: script getter индекса запускается, может собирать GC,
передаёт ошибки и исключения со встроенным NUL. Заимствованный host-вызов и прямой
публичный вызов объекта super сохраняют прежнюю диспетчеризацию родителя.
Основание — явное разделение as_function и прямого super в закреплённом
function.rs Ruffle. Полная семантика super/Function не заявляется.

function_super_adapters воспроизвёл сбой на v0.421; проверены SWF5–8 и host,
оба адаптера, побочные эффекты родителя, GC в getter, ошибки/исключения, повторный
и прямой вызовы, восстановление корней и бюджета. Отрицательная signed длина
apply остаётся UNSUPPORTED: эталон переводит её в размер выделения, поэтому
считать её нулём по этому источнику нельзя. Все стадии остаются открытыми.

Проверено v0.422: Linux minimal 840/840; AGG 13/13; heap/global ASan+UBSan
13/13, включая прямой super, владельца/прототип и удалённые функции. Применены
генерируемые средства восстановления права запуска. Stack ASan/LeakSanitizer
отключены; дополнительные ОС и завершение стадий не подтверждены.

## v0.423

В v0.423 общий поиск сохранённого имени использует существующее сравнение UTF-16
по закреплённой таблице нижнего регистра Flash без дополнительных выделений.
В SWF4–6 hasOwnProperty, чтение флагов и обычное чтение по цепочке прототипов
принимают эквивалентный регистр. Host и SWF7–8 сохраняют точное сравнение.
Проверены таблицы данных, аксессоров и нативных методов; запрос наличия не
запускает getter. Обёртки методов используют сохранённое имя и сохраняют
идентичность Function. Запись существующего собственного свойства выбирает его
сохранённое имя; вариант стандартного __proto__ — каноническое имя, без дубликата.

object_property_case_queries воспроизвёл ошибку v0.422. Проверены SWF4–8/host,
ASCII, U+00C4/U+00E4, NUL и одиночный суррогат в имени, наследуемое чтение,
собственное наличие, скрытые флаги, отсутствие вызова getter/метода, идентичность
Function, изменение значения и GC. Основание — script_object.rs Ruffle
2372a4e148a67d68efd796f4477b3cddd4f880cd; ссылка в PROPERTY_CASE.md.

Полная совместимость не заявляется. Для дубликатов, созданных raw/internal API,
приоритет точного имени и порядка map ещё не сверен с Flash. Изменение флагов,
удаление, наследуемые setter, watcher, API определения, метатаблицы расширений и
наличие свойств super требуют согласованных правок. Линейный поиск ещё не полностью
учитывается бюджетом. Исходный бинарный SWF не удалось восстановить через reader
для текста, поэтому число прошедших исходных SWF не повышается. Все стадии открыты.

В SWF5+ убрана искусственная обычная запись this: поиск через ячейку активации
сохраняет особое правило локального this в SWF5 (function.rs load_this задаёт
только регистры). Прежние this/interpreter/JIT тесты не изменены. Тест координат
теперь ожидает регистронезависимое публичное чтение SWF4–6, сохраняя проверки
преобразования. GC-тест классов использует ParentClass вместо Super: последнее
имя теперь корректно совпадает с локальным неявным super.

Проверено v0.423: Linux minimal 841/841; AGG 8/8; heap/global ASan+UBSan
8/8. Применены генерируемые средства восстановления права запуска; stack ASan
и LeakSanitizer отключены. Другие платформы и все стадии остаются открытыми.

## v0.424 — изменение выбранного собственного имени

Изменение флагов и удаление выбирают сохранённое собственное имя до изменения
таблиц. В SWF4–6 вариант регистра теперь изменяет/удаляет то же данное, аксессор
или метод, которое находят чтение и hasOwnProperty. DONT_DELETE проверяется до
удаления; успешное удаление очищает соответствующие флаги. Наследуемые свойства
не удаляются. Имя копируется до очистки таблиц внутри границы обработки отказов
памяти C API; запись использует тот же общий selector. Host/SWF7–8 сохраняют
точный регистр и прежнюю политику API флагов без соответствующего свойства.

object_property_case_mutation воспроизвёл ошибку v0.423. Проверены SWF4–8/host,
данные/аксессоры/методы, NUL/Unicode, DONT_DELETE, снятие флага/повторное удаление,
оставшиеся флаги, наследуемое владение, отсутствие callback и GC. Setter/watch,
определение имён, коллизии, бюджет и полный super ещё открыты; стадия не закрыта.

Проверено v0.424: все 842 случая Linux minimal прошли: сначала 840; два
процессных теста получили PermissionError запуска дочернего файла, после
восстановления права запуска повтор прошёл 2/2. AGG 6/6; heap/global ASan+UBSan
6/6. Stack ASan/LeakSanitizer отключены. Другие ОС и все стадии открыты.

## v0.425 — наследуемый setter и нативное исполнение

Поиск setter теперь выбирает данные и аксессоры с теми же правилами регистра,
что чтение. Собственные данные сохраняют приоритет над наследуемым setter;
host/SWF7–8 остаются точными. Активация setter сохраняет имя фактического аксессора,
а не вариант запроса: повторный поиск script-дескриптора и корни относятся к
выбранному владельцу даже при удалении аксессора и отсоединении прототипа.

object_property_case_setter воспроизвёл ошибку v0.424. Проверены SWF4–8/host,
имена и значения с NUL, this/владелец/имя, реальный GC, отсоединение владельца и
удаление дескриптора, ошибки, исключения и очистка состояния. jit_property_case_setter
проверяет те же случаи через SetMember в интерпретаторе и двух режимах JIT с
фактическими входами в машинный код. object_property_case_allocation перебирает
отказы выделения при флагах/удалении/записи до успешного выполнения и проверяет
неизменность данных/флагов при OOM, восстановление корней и metadata setter.
Watcher, определение свойств, порядок дубликатов, полная семантика областей/имён
и учёт поиска бюджетом ещё требуют работы. Все девять стадий остаются открытыми.

Проверено v0.425: Linux minimal 845/845; AGG, NO_OS_PORTS и heap/global
ASan+UBSan — по 7/7. Входы JIT проверены на Linux x64; NO_OS_PORTS собирался
и исполнялся на Linux, это не запуск другой ОС. Использованы средства
восстановления права запуска; stack ASan/LeakSanitizer отключены. Стадии открыты.

## v0.426 — собственные свойства через super

В загруженном режиме запрос собственных свойств super обращается к сохранённому
исходному объекту, как has_own_property в закреплённом script_object.rs. Запрос
не читает приватные данные фасада и свойства родителя, сохраняет правила
регистра версии SWF. Host-поведение прежнее. Цепочки вложенных/повреждённых
фасадов обходятся итеративно с пределом; цикл возвращает [FVM_ERROR](../include/flashvm/flashvm.h#L45).

object_super_membership воспроизвёл сбой v0.425. Проверены SWF5–8 и host, C API и
заимствованный Object.hasOwnProperty.call, NUL в имени, регистр, наследуемые и
отсутствующие свойства. Getter AVM1 действительно бросает исключение при чтении,
но запрос наличия его не запускает. Проверены GC, отказ на повреждённом цикле,
восстановление и перенос через очередь в другой контекст с повторным GC/запросом.
Полные перечисление/флаги/удаление/определение super, независимая сверка Flash,
другие транспорты/платформы и все стадии остаются открытыми. Изменён только запрос.

Проверено v0.426: Linux minimal 846/846; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Применены средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Независимый Flash и другие ОС не проверены.

## v0.427 — выбор имени watcher

В SWF4–6 замена watch, вызов, получение старого значения без getter и unwatch
используют эквивалентность имён Flash. Callback получает запрошенное написание
полного имени, а не сохранённый регистр свойства. Собственное имя для записи
выбирается после callback по текущей таблице. Host/SWF7–8 сохраняют точный регистр.
Старые virtual-данные, числовые слоты и ленивые методы читаются без getter.

object_property_case_watch воспроизвёл ошибку v0.426. Проверены SWF4–8/host,
NUL, аргументы old/new/userData, замена без второго watcher, unwatch с другим
регистром, самоудаление перед настоящим GC, ошибки/исключения и очистка состояния.
Основание — закреплённые script_object.rs watch/unwatch/call_watcher, передающие
имя запроса в Watcher.call. Запись при исключении, идентичность при рекурсии,
коллизии, полный MovieClip watch и бюджет поиска остаются открытыми. Прежняя
политика записи при исключении здесь сохранена; все стадии остаются открытыми.

Проверено v0.427: Linux minimal 847/847; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Применены средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка стадий открыты.

## v0.428 — замена virtual-свойства с учётом регистра

В SWF4–6 addProperty выбирает сохранённое собственное имя до проверки флагов и
замены дескриптора. Данные и флаги сохраняются; вариант имени не создаёт второе
virtual-свойство рядом с прежним данным. Host/SWF7–8 сохраняют разные имена.
Прежние правила null-setter и отката сохранены. Основание — закреплённый
script_object.rs add_property_with_case.

object_property_case_definition воспроизвёл ошибку v0.427. Проверены SWF4–8/host,
NUL, флаги/данные, GC в getter, отсутствие преждевременного getter и запись данных
с null-setter. Перебор отказов памяти проверяет откат и последующее успешное
определение. jit_property_case_watch проверяет имена watcher, самоудаление/GC и
ошибки через интерпретатор и два режима JIT с реальными нативными входами.
Нативные C-определения, коллизии, запись при исключении watcher, полные свойства
и все стадии ещё открыты.

Проверено v0.428: Linux minimal 850/850; AGG, NO_OS_PORTS на Linux и heap/global
ASan+UBSan — по 8/8. Использованы средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Другие ОС и завершение стадий не подтверждены.

## v0.429 — C-определения с корнями и сохранённые имена

Определение нативного метода/аксессора с корнем выбирает существующее собственное
имя SWF4–6 перед прежней проверкой конфликтов. Замена больше не создаёт скрытый
дубликат регистра; конфликт с данными/аксессором отклоняется так же, как при
точном имени. Host/SWF7–8 сохраняют разные имена. C89-сигнатуры и ABI прежние.

object_property_case_native воспроизвёл дубликат v0.428. Проверены SWF4–8/host,
NUL, замена callback/корней, идентичность записей метода/аксессора, отказы при
конфликте с данными, настоящий GC и вызов прежней закреплённой Function с её
старым callback/корнем. Это контракт C-расширений FlashVM, согласованный с
загруженным поиском, а не заявление о C API Adobe. Устаревший внутренний кеш
методов, полное время жизни callbacks/коллизии, исключения watcher и стадии открыты.

Проверено v0.429: Linux minimal 851/851; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.430 — корни кеша методов

В v0.430 устаревшая ленивая обёртка Function удаляется из кеша после успешной
замены нативного метода, удаления, перезаписи обычным значением или замены нативным
аксессором. Затенённая данными/аксессором запись метода тоже удаляется. Очистка
идёт после выделений и публикации: OOM сохраняет прежние запись и обёртку.
Одинаковые callback/userdata/root сохраняют идентичность Function.

[GC:] Сохранённая или закреплённая Function владеет собственным корнем callback.
Очистка кеша владельца не меняет её поведение. Невостребованная обёртка больше
не удерживает старый корень только через закреплённый объект-владелец. Правило
действует в host и загруженных контекстах после прежних проверок флагов/удаления.
Публичный ABI не меняется.

gc_method_cache воспроизвёл сбой v0.429. Проверены host/SWF4–8, четыре операции,
старая Function с pin и без pin, одинаковое повторное определение, настоящий GC,
проверка реестра живых объектов до разыменования, вызов старого callback и
освобождение после unpin. gc_method_cache_allocation перебирает отказы до успеха
в host/SWF6/SWF8, проверяет прежние данные/Function/корень при OOM и освобождение
после успеха.

Полные GC/callback не заявляются: кеши глобальной регистрации, остальные ресурсы,
воскрешение finalizer и конкурентные RPC требуют своей приёмки. Все стадии открыты.

Проверено v0.430: Linux minimal 853/853; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 6/6. Использованы средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.431 — длина Array в watcher с другим регистром

Чтение старого значения без getter распознаёт ресурсную длину Array по правилам
полного имени Flash. В SWF4–6 запись LENGTH при watch length получает старую длину
3, имя LENGTH и новое значение 5; возврат 4 меняет длину массива на 4. SWF7–8
сохраняют разные имена; host-политика watch нативной длины прежняя. Суффикс с NUL
не становится length и не запускает watcher.

array_case_watch_length воспроизвёл ошибку v0.430. Проверены host/SWF4–8,
аргументы, ресурсная длина без getter, настоящий GC, изменение длины и NUL.
jit_array_case_watch_length повторяет SetMember в интерпретаторе и двух режимах
JIT с проверкой настоящих нативных входов. Полные переопределения length,
запись при исключениях, бюджет и все стадии остаются открытыми.

Проверено v0.431: Linux minimal 855/855; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Использованы средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.432 — исключения watcher

В v0.432 присваивание загруженных Object/Array продолжается после исключения
script-watcher со значением undefined. Собственная запись возвращает исходное
исключение; readonly-данные не меняются, но исключение передаётся. Собственный
virtual-setter получает undefined, и исходное исключение watcher имеет приоритет
над последующим исключением setter. Наследуемый virtual-setter возвращает свой
результат: успех поглощает исключение watcher, собственное исключение передаётся.
Host-политика ошибок watcher прежняя.

Основание — закреплённые object.rs set_internal и script_object.rs call_watcher
Ruffle 2372a4e148a67d68efd796f4477b3cddd4f880cd; ссылки в WATCH_THROW.md.
Первый продолжает присваивание и отдельно обрабатывает наследуемый setter;
второй заменяет присваиваемое значение на undefined при script-исключении.

[GC:] [FVM_WatchWriteScope](../src/core/watch_write_scope.hpp#L9) сохраняет граф исключения до очистки pending-состояния.
Явный корень защищает строки, объекты и циклы во время setter/GC. Деструктор
восстанавливает владение pending-значением до снятия корня и выполняется раньше
окружающего корня владельца поиска. Отказ выделения до приостановки сохраняет
исходное pending-исключение. При обычной записи вектор сохранения не выделяется.

object_watch_throw воспроизвёл ошибку v0.431. Проверены host/SWF4–8, именованные
данные, числовые слоты Object/Array, readonly, собственный/наследуемый setter,
успех/исключение setter и приоритет ошибок. Самоцикличный объект исключения
переживает настоящий GC внутри setter, где pending-состояние приостановлено.
Прежние тесты строк с NUL и JIT теперь ожидают запись undefined при loaded throw.
[FVM_ERROR](../include/flashvm/flashvm.h#L45) и OOM по-прежнему останавливают операцию; их эквивалентность ошибкам
эталона не заявляется. Нативная длина/ресурсы, метатаблицы, пределы рекурсии и
полная совместимость требуют проверок. Все девять стадий остаются открытыми.

Проверено v0.432: Linux minimal 856/856; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 6/6. Использованы средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и все стадии открыты.

## v0.433 — рост Array не выполняется для наследуемого virtual-setter

Перед увеличением длины индексная запись загруженного Array теперь определяет,
принадлежит ли virtual-свойство прототипу. Наследуемые setter, включая virtual
только с getter, не переходят в Array.set_local и не увеличивают массив.
Собственные записи сохраняют рост до readonly-проверки и собственного setter.
Это уточняет прежнее общее правило роста до setter. В закреплённом object.rs
наследуемый setter вызывается раньше native-роста script_object.rs set_local.

array_inherited_setter_length воспроизвёл сбой v0.432: наследуемый setter индекса
5 видел длину 6 вместо 0. Проверены host/SWF4–8, собственный/наследуемый setter,
настоящий GC, исключения setter/watcher и их приоритет; собственный слот при
наследуемом вызове не создаётся. Нативный тест повторяет loaded-случаи в
интерпретаторе и двух режимах JIT, проверяя реальные входы и длину внутри setter.
Полные эффекты Array, ресурсные ошибки, повреждённые графы и бюджет ещё открыты.
Завершение стадии и другие платформы не заявляются.

Проверено v0.433: Linux minimal 858/858; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Использованы средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и все стадии открыты.

## v0.434 — virtual только с getter и проверка отложенной ошибки

Именованная запись через наследуемое нативное virtual-свойство только с getter
теперь поглощает исключение watcher, как наследуемый call_setter без setter.
Собственное данное не создаётся, getter не выполняется. Собственное getter-only
свойство возвращает исключение watcher. Числовой путь уже работал по этому правилу.
object_watch_getter_only воспроизвёл расхождение v0.433: проверены SWF4–8,
собственные/наследуемые, числовые/именованные случаи, NUL-исключение и GC watcher.

jit_object_watch_throw исполняет матрицу данных/readonly/собственного/наследуемого
setter с цикличными объектами исключений и GC в интерпретаторе и двух режимах JIT,
проверяя реальные нативные входы. object_watch_throw_allocation перебирает отказы
до первого завершённого присваивания с исключением: host/SWF4–8 сохраняют старые
данные при OOM, уже pending-исключение при отказе сохранения или подготовки,
очищают состояние и повторяют вызов. Проверяются payload и корни/watch/setter
после каждой границы. Это проверки собственных raw-записей, не всех отказов
памяти внутри setter. Остальные ошибки, ресурсы, рекурсия/коллизии и все стадии
открыты; правила нативного аксессора относятся к контракту C-расширений.

Проверено v0.434: Linux minimal 861/861; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 6/6. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.435 — заимствованное определение свойств super

В загруженном режиме Object.addProperty и Object.watch с явно переданным this =
super принимают корректные аргументы, но не сохраняют дескриптор/watcher на фасаде.
Object.unwatch возвращает false. Преобразование имени и проверки выполняются,
включая ошибки callback преобразования. Watch не принимает super как callback:
внутренний прямой вызов родителя не делает его обычной Function. Host-поведение
сохранено. Прямой super.method по-прежнему привязывает исходный объект; здесь
исправлены явно заимствованные методы с this = super.

object_super_definitions воспроизвёл запись аксессора v0.434. Проверены SWF5–8,
host, NUL, допустимые/ошибочные аргументы, число преобразований, исключения
преобразования, отсутствие дескрипторов/watcher, отказ callback и GC. Основание —
закреплённые globals/object.rs add_property/watch/unwatch и script_object.rs
add_property_with_case/watch/unwatch, отказывающиеся менять NativeObject::Super.
Полная рефлексия фасада, native API, callback аксессора и стадии остаются открытыми.

Проверено v0.435: Linux minimal 862/862; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Использованы средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.436 — super не является Function callback virtual-свойства

В загруженных script-свойствах getter/setter больше не вызывают фасад super как
обычную Function. Нефункциональный getter возвращает сохранённые данные;
нефункциональный setter не имеет исполняемого эффекта, но writable-данные
обновляются. Super остаётся допустимым Object-аргументом addProperty. Host и
явный прямой вызов родителя прежние. Закреплённые script_object.rs
call_getter/call_setter требуют as_function; Property хранит данные отдельно.

object_super_accessors воспроизвёл сбой v0.435. В host/SWF5–8 побочный эффект
конструктора обнаруживает ошибочный вызов родителя при get/set. Проверены GC
дескриптора с фасадом, сохранение прямого super, перенос через очередь в другой
контекст с повторным GC и проверкой данных/побочных эффектов. jit_object_super_accessors
повторяет GetMember/SetMember в интерпретаторе и двух режимах JIT с настоящими
нативными входами. Полные super/рефлексия, RPC, эквивалентность всех ресурсов и
все девять стадий остаются открытыми.

Проверено v0.436: Linux minimal 864/864; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 6/6. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Другие ОС и общая приёмка открыты.

## v0.437 — написание свойства после замены setter

После собственного script-setter загруженные SWF4–6 повторно выбирают текущее
написание свойства перед проверкой readonly и сохранением данных. Callback
может удалить `Slot` и создать `sLOT` как обычные данные или virtual-свойство:
исходное значение сохраняется в замену без повторного вызова setter. Readonly
сохраняет прежние данные. Host и SWF7–8 используют точное написание. Основание —
закреплённый script_object.rs set_local: поиск property entry после setter
учитывает регистр по версии SWF.

object_setter_case_replacement воспроизвёл прежнюю запись дублирующего слота,
затем проверяет три замены, host/SWF4–8, строку с NUL, GC внутри setter и
последующий GC traced-строк. jit_object_setter_case_replacement повторяет
загруженные варианты в интерпретаторе и двух режимах JIT с настоящими нативными
входами SetMember. Замена нативным аксессором, общие коллизии и все девять стадий
остаются открытыми.

Validation v0.437: Linux minimal 866/866; AGG, Linux-hosted NO_OS_PORTS and
heap/global ASan+UBSan 4/4 each. Executable-mode launchers applied; stack
ASan/LeakSanitizer disabled. All nine stages and foreign OS execution remain open.

## v0.438 — регистр raw length заимствованных Array-методов

В загруженных SWF4–6 заимствованные Array-методы находят собственные raw-данные
`LENGTH` как `length`, включая сохранённые данные virtual-свойства. Raw-запись
выбирает существующее написание перед проверкой readonly и обновлением данных
дескриптора. Getter/setter не вызываются. SWF7–8 различают регистр. Основание —
закреплённые script_object.rs length/get_data/set_length/set_data и
globals/array.rs push/splice.

array_borrowed_length_case воспроизвёл пустой slice при `LENGTH=2`, затем
проверяет slice/push/splice, обычные/virtual/readonly данные, SWF4–8, отсутствие
дублирующего имени, отдельное имя с NUL и счётчики callback.
jit_array_borrowed_length_case повторяет матрицу с настоящими нативными входами
CallMethod. Общая совместимость Array, остальных ресурсов и все стадии открыты.

Проверено v0.438: Linux minimal 868/868; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.439 — заимствованные Array-методы на super

Загруженный мост raw-записи собственных данных не меняет фасад super.
Array.push/unshift/splice, заимствованные через Function.call, больше не
создают на escaped super индексы или length. Возвращаемые значения и прямые
вызовы родителя сохраняют контракт; host-запись прежняя. В закреплённом
script_object.rs set_element/set_length явно ничего не сохраняют на
NativeObject::Super. Исправление относится к raw-записи Array, а не ко всем
обычным присваиваниям super и операциям C-расширений.

array_borrowed_super воспроизвёл изменение фасада, затем выполняет подряд
push/unshift/splice/slice/pop/shift/reverse в SWF5–8. Проверены результаты,
неизменность raw-хранилища и исходного экземпляра, настоящий GC после каждого
метода и очистка состояния. jit_array_borrowed_super повторяет все вызовы в
интерпретаторе и двух нативных режимах с проверкой настоящих входов. Полные
super/Array, транспорт и все девять стадий остаются открытыми.

Проверено v0.439: Linux minimal 870/870; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.440 — registerClass не принимает super-конструктор

Загруженный Object.registerClass отказывает фасаду super как конструктору до
преобразования linkage-имени. Вызываемый интерфейс родителя не является Function
конструктором. Некорректная регистрация сохраняет прежний конструктор. Host и
снятие регистрации через null/undefined прежние. Основание — закреплённый
globals/object.rs register_class, проверяющий as_function до преобразования.

object_register_class_super воспроизвёл прежнее принятие/вызов преобразования,
затем проверяет SWF5–8 и host, NUL в имени, число callback, подавление ошибки
преобразования при неверном конструкторе и её передачу при верном, сохранение
регистрации, успешный повтор, снятие через null и GC.
jit_object_register_class_super повторяет регистрацию через CallMethod в
интерпретаторе и двух режимах JIT с настоящими нативными входами. Общая семантика
конструкторов и все стадии остаются открытыми.

Проверено v0.440: Linux minimal 872/872; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.441 — TypeOf загруженного super

Общий TypeOf возвращает `object` для загруженного фасада super, сохраняя прямой
вызов родителя. Настоящие Function по-прежнему дают `function`, обычные экземпляры
— `object`. Host-поведение сохранено. Классификация не выделяет память;
закреплённый avm1/value.rs type_of проверяет as_function, а не общую вызываемость.

object_super_typeof воспроизвёл прежний результат `function`, затем проверяет
host/SWF5–8, запись C-helper в исходный [FVM_Value](../include/flashvm/value.h#L26), Function, экземпляры, GC и
повтор, отсутствие вызова конструктора и сохранение прямого super.
jit_object_super_typeof повторяет TypeOf в интерпретаторе и двух режимах JIT с
настоящими нативными входами. Остальные рефлексия/преобразования super и все
девять стадий остаются открытыми.

Проверено v0.441: Linux minimal 874/874; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.442 — строковый fallback super

Загруженный ToString возвращает `[type Object]` для super, если доступный через
родителя toString вернул не строку. Общая вызываемость не делает фасад Function;
настоящие Function сохраняют `[type Function]`. Строки с NUL и исключения
передаются без изменения. Host прежний. Закреплённый avm1/value.rs
coerce_to_string проверяет as_function после специального вызова toString.
Привязка receiver/owner остаётся отдельным вопросом; здесь исправлена только
классификация fallback.

object_super_string воспроизвёл прежний Function fallback. Проверены SWF5–8,
number/undefined/null/string/exception, число callback, C-helper с совпадением
входа/выхода, Function/экземпляр, GC и прямой вызов родителя.
jit_object_super_string повторяет ToString в трёх режимах с настоящими
нативными входами. Полные преобразования и все стадии остаются открытыми.

Проверено v0.442: Linux minimal 876/876; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.443 — receiver и owner специальных преобразований super

Загруженные числовое/default/строковое преобразования super используют вызов
родительского метода с исходным экземпляром и выбранным владельцем. Отсутствие
или невызываемое значение дают undefined; ошибки вызываемого метода передаются.
Поиск владельца учитывает регистр по версии SWF, а корень удерживает его до
getter, который может отсоединить предка. Ошибки явных вызовов и host-преобразования
прежние. Основание — закреплённые object.rs/super_object.rs call_method: Special
вызов использует super.this() и глубину родительского поиска.

object_super_coercion_receiver воспроизвёл передачу фасада вместо экземпляра.
Проверены ToNumber/ToString/default primitive в SWF5–8, регистр SWF5–6,
примитивные и невызываемые Object-методы, числа/строки с NUL, исключения/обычные
ошибки, GC в callback и удаление метода с отсоединением прототипа. Проверяются
receiver/owner и очистка состояния. jit_object_super_coercion_receiver повторяет
ToNumber/ToString/Add2 в трёх режимах с настоящими нативными входами. Общие
разрешение/мутации владельцев, отказы памяти и все стадии остаются открытыми.

Проверено v0.443: Linux minimal 878/878; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.444 — корни идентичности вызова без выделения памяти

[FVM_CallScope](../src/core/call_scope.hpp#L9) удерживает сохранённые/активные constructor, function и owner
через шесть встроенных root-frame. Публикация полной цепочки и восстановление
прежней идентичности больше не выделяют временный вектор. Вложенные вызовы и
раскрутка исключения сохраняют начало корней вызывающей стороны. Это изменение
GC/реализации, а не расширение заявленной совместимости SWF.

super_conversion_allocation воспроизвёл невозможность войти в call-scope при
полном запрете new/new[]. Теперь вход/выход и вложенная раскрутка работают при
этом запрете; GC удерживает шесть объектов и освобождает после отсоединения.
Также перебираются границы new/new[] до первого завершённого ToNumber/ToString/
Add2 или исключения в SWF5–8, с новым контекстом на каждой границе. Отказы
сохраняют совмещённый выход, очищают рекурсию/корни, удерживают имеющийся payload
исключения и позволяют GC/повтор. Это границы C++ allocation, не все C/OS
allocator и не доказательство полноты конкурентного GC. Все стадии открыты.

Проверено v0.444: Linux minimal 879/879; целевые minimal/AGG/NO_OS_PORTS на Linux/
heap-global ASan+UBSan — по 5/5 после восстановления dependency-cache. Первый
ASan-прогон обнаружил старый function.cpp.o с прежней раскладкой CallScope;
перегенерация зависимостей пересобрала его, повтор прошёл. Применены средства
восстановления права запуска; stack ASan/LeakSanitizer отключены. Все стадии открыты.

## v0.445 — регистр super.__proto__ в старых SWF

В загруженных SWF5–6 варианты регистра super.__proto__ возвращают прототип
выбранного предка, как каноническое имя. Поиск переопределения тоже учитывает
версию: собственный getter с другим регистром находится до intrinsic-проекции.
SWF7–8 сохраняют точный регистр, NUL-суффикс отличает имя. Основание —
закреплённые super_object.rs proto/base_proto и регистрозависимая property map
script_object.rs. Обычная raw-модель __proto__ и все мутации ещё не завершены.

object_super_prototype_case воспроизвёл прежнюю выдачу прототипа receiver для
uppercase. Проверены canonical/upper/mixed/NUL в SWF5–8, перенос через очередь с
GC и топологией скопированного receiver, canonical/upper getter, исходный this
и число callback. jit_object_super_prototype_case повторяет GetMember в трёх
режимах с настоящими нативными входами. Полная рефлексия/прототипы и все стадии
остаются открытыми.

Проверено v0.445: Linux minimal 881/881; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.446 — регистр raw-полей sortOn

Загруженный Array.sortOn учитывает Flash-регистр SWF4–6 для собственных данных,
данных virtual-дескриптора и нативных методов. LENGTH у Array выбирает native
length по тому же правилу. Обёртка метода использует сохранённое имя для
идентичности кэша. SWF7–8 различают регистр; унаследованные поля исключены,
getter/setter не вызываются. Host-сортировка прежняя. Основание — закреплённые
globals/array.rs sort_on_compare с get_local_stored и регистрозависимая
property map script_object.rs.

array_sort_on_case воспроизвёл отсутствие сортировки поля с другим регистром.
Проверены SWF4–8, обычные/virtual/унаследованные/Array-length/native-method поля,
NUL и Unicode, числовое/строковое сравнение, обычный/unique/indexed результат,
неизменность входа при indexed, отсутствие callback, сохранённое имя кэша
метода и GC. jit_array_sort_on_case повторяет матрицу с настоящими входами
CallMethod в трёх режимах. Полная сортировка, коллизии/бюджеты и все стадии открыты.

Проверено v0.446: полный Linux minimal 883/883 и AGG 902/902; целевые
AGG/NO_OS_PORTS на Linux/heap-global ASan+UBSan — по 4/4. Полный AGG-профиль
включает шрифты/image codecs/SQLite/render jobs; это не отдельный Cairo-профиль
и не запуск на другой ОС. Применены средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Все стадии остаются открытыми.

## v0.447 — регистр C-вызова метода и корни владельца getter

C-мост вызова метода с counted-именем использует общий поиск SWF4–6 для
data/accessor и границы нативного метода. Собственная Function затеняет
наследуемый native-метод при эквивалентном старом регистре. Host и SWF7–8
остаются точными. Receiver/owner удерживаются, пока getter удаляет свойство/
отсоединяет прототип, а возвращённый метод запускает GC. Использован именованный
предел глубины. Прежний C-ответ для неподдерживаемого имени сохранён.

object_call_case воспроизвёл прежний отказ folded-вызова. Проверены host/SWF4–8,
exact/folded имена с NUL, собственные/наследуемые Function, virtual getter,
native-методы/затенение, исключения и счётчики. Script-методы запускают GC и
проверяют исходные receiver/owner; getter может удалить себя и отсоединить цепь.
Правило регистра следует закреплённым object.rs call_method/search_prototype и
script_object.rs property lookup; C-ошибки — контракт расширений. Полные входы
вызова, resolver и все стадии остаются открытыми.

Проверено v0.447: полный Linux minimal 884/884; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии и другие ОС открыты.

## v0.448 — снимок C-аргументов до getter

C-мост вызова метода копирует значения аргументов в traced-вектор и удерживает
receiver до разрешения getter и очистки выхода. Getter с GC может менять
исходный массив аргументов, сохраняя подготовленный вызов; выход может совпадать
с аргументом. Управляемые string/Object/metatable удерживаются, внешние байты
строк принадлежат вызывающему коду. Общий снимок покрывает super и trusted
native, заменяя дублирующее копирование/корни последнего. Обычные native-barrier
сохранены.

object_call_argument_snapshot воспроизвёл сборку циклического аргумента внутри
getter. Проверены host/SWF4–8, traced-строка с NUL, циклический Object, изменение
исходных аргументов, общий вход/выход, исключения getter/метода, счётчики, очистка
и освобождение после возврата. Это контракт времени жизни C API; клонирование/
внешние буферы, native capture, отказы памяти и все стадии остаются открытыми.

Проверено v0.448: полный Linux minimal 885/885; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии и другие ОС открыты.

## v0.449 — корень capture активного native-вызова

C-мост вызова метода удерживает capture выбранной native-записи на всё время
callback. Trusted callback с GC может удалить/заменить свой метод либо
глобальную fallback-регистрацию, сохраняя активный граф userdata. Корень
снимается после вызова; замена не откатывается. Обычные публичные native-callback
сохраняют GC-barrier. collector_entry — внутренний признак trusted-моста, а не
публичное разрешение C-расширениям обходить защиту.

object_call_native_capture воспроизвёл сборку capture после самоудаления.
Проверены host/SWF4–8, собственное удаление/наследуемая замена/global fallback,
циклические capture и аргумент, traced NUL-строка, изменение исходных аргументов,
OK/исключение/обычная ошибка, GC в callback, удержание pin/pending exception и
освобождение после возврата/clear/unpin. Другие entry/finalizer/конкуренция и
все стадии остаются открытыми.

Проверено v0.449: полный Linux minimal 886/886; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 4/4. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии и другие ОС открыты.

## v0.450 — Object.__resolve

Добавлен raw-поиск resolver отсутствующего загруженного свойства с регистром
по SWF, исходным this/counted-именем, пропуском примитивов и остановкой на Object.
Getter resolver не вызывается, virtual даёт данные. Проверены именованные/
числовые/родительские чтения, GC, ошибки, special-преобразования без resolver,
ограниченная native-рекурсия и настоящие JIT-входы.
[EN](OBJECT_RESOLVE.md) / [RU](OBJECT_RESOLVE.ru.md). Прямые C/super-вызовы, scope,
перенос/OOM и все стадии открыты.

Проверено v0.450: полный Linux minimal 890/890; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 6/6. Затем добавленные случаи приоритета метатаблицы
повторены во всех четырёх профилях. Обновлены dependency-index для новой private
раскладки контекста. Применены средства восстановления права запуска;
stack ASan/LeakSanitizer отключены. Все стадии и другие ОС открыты.

## v0.451 — вызов метода, возвращённого resolver

Загруженные direct C missing-method и явные super-методы используют raw-поиск
resolver. Возвращённая Function исполняется с исходным this, снимком исходных
аргументов и без владельца свойства. C для отсутствующего/нефункционального
значения сохраняет UNSUPPORTED; AVM1 parent-call даёт undefined. Настоящие ошибки
resolver/метода, включая UNSUPPORTED, передаются и не маскируются как отсутствие.
Special-преобразования по-прежнему пропускают resolver; host и global native
fallback без resolver сохранены. Lua-style callable Object не является AVM1 Function.

object_resolve_call воспроизвёл отказ direct C-вызова; отдельный контроль
выявил различие super/nonfunction callable. Host/SWF4–8 проверяют обычный/
родительский receiver, C/AVM1 API, Function/scalar/Object/Lua callable/отсутствие/
исключение/UNSUPPORTED, counted-имя, циклический/NUL аргумент, самоудаление,
отсоединение прототипа, изменение исходных аргументов, GC и очистку состояния.
jit_object_resolve_call повторяет CallMethod в трёх режимах с настоящими
native-входами, проверяя отсутствие повторного callback при ошибке. Scope,
перенос/OOM и все стадии остаются открытыми.

Проверено v0.451: полный Linux minimal 892/892; AGG, NO_OS_PORTS на Linux и
heap/global ASan+UBSan — по 5/5. Применены средства восстановления права
запуска; stack ASan/LeakSanitizer отключены. Все стадии и другие ОС открыты.

## v0.452 — публикация результата resolver при OOM

Resolver вызывается с частным результатом; наружу он публикуется только при OK.
Отказ копирования возвращённого view временного counted-имени оставляет выход
undefined, а не висячую строку. Исключение хранится в контексте; error-значения
не публикуются как успешный результат. Побочные эффекты регистрации/callback
не откатываются.

object_resolve_allocation воспроизвёл небезопасный выход при отказе new/new[].
Новые контексты перебирают границы до первого завершённого OK/исключения в
SWF4–8: named NUL/indexed, native Function/script body/native method resolver,
циклический capture как payload, очистка корней/рекурсии/script depth, pending
payload, GC/повтор и удержание успешной строки. Это границы C++ allocation, не
все C/OS allocator и не доказательство конкурентности. Scope, перенос графов и
все стадии остаются открытыми.

Проверено v0.452: полный Linux minimal 893/893 и AGG 912/912; целевые
AGG/NO_OS_PORTS на Linux/heap-global ASan+UBSan — по 6/6. Первый полный AGG-прогон
обнаружил один старый jit_array_sort_on_case.o, созданный до private-изменения
контекста. Он пересобран, полный повтор 912 случаев прошёл. Применены средства
восстановления права запуска; stack ASan/LeakSanitizer отключены. Все стадии открыты.

## v0.453 — статусы resolver и исходные нативные интерфейсы

Наличие resolver отделено от статуса callback. Реальный [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) от
обработчика, возвращённого метода или отозванного RPC-интерфейса передаётся
без маскировки под отсутствие hook и без повторного вызова через fallback.
Проверки интерпретатора/JIT включают эти ошибки, super и счётчики вызовов.
object_resolve_rpc проверяет SWF6/8 в двух независимых runtime: исходный контекст
обслуживает исключительно поток брокера, callback и userdata остаются исходными;
проверяются циклический получатель, NUL/Unicode, исключения, ошибки, восстановление
и отзыв через один порт. В NO_OS_PORTS сетевой тест пропускается.

Пример C89 property_resolve возвращает исходную C-функцию для отсутствующего
sum, проверяет удержание захвата GC и печатает sum = 42. README на двух языках
описывают сборку/запуск и ссылаются на примеры RPC между процессами, потоками и
компьютерами LAN. Полная распределённая семантика графов и разрешение переменных
не заявлены. Все девять стадий и приёмка на других ОС остаются открытыми.

Проверка v0.453: Linux minimal 895/895; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 7/7 целевых проверок. Сетевой сценарий
пропущен в NO_OS_PORTS. Применены launchers для прав исполнения; stack ASan
и LeakSanitizer отключены. Другие ОС и все стадии остаются открытыми.

## v0.454 — обычные глобальные имена не вызывают resolver отсутствующего свойства

В загруженном SWF поиск обычной переменной проверяет наличие глобального
свойства до чтения. Отсутствующее имя не запускает __resolve; явное чтение
глобального члена сохраняет обработчик. Нативный fallback сохранён, наследуемый
undefined считается существующей привязкой и подавляет его. Host-путь сохранён.
Эталон: Ruffle scope.rs resolve, commit 2372a4e148a67d68efd796f4477b3cddd4f880cd.
object_resolve_global_scope сначала воспроизвёл лишний callback; проверяет SWF4–8,
lookup/GetVariable/CallFunction, явное чтение, нативный fallback, наследуемый
undefined и три режима исполнения с реальными native entries. Полная
совместимость областей видимости и завершение стадий не заявлены.

Проверка v0.454: Linux minimal 896/896; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.455 — глобальный undefined сохраняет идентичность привязки

C API чтения глобального имени запоминает наличие свойства до вызова getter.
Собственный/наследуемый undefined и удаление свойства внутри getter подавляют
подмену зарегистрированной C-функцией в этом чтении. Следующее чтение после
удаления уже может вернуть нативную функцию. Учитывается версионный регистр
имён вместо точной проверки только собственной таблицы данных. Явный C API
сохраняет __resolve. global_undefined_binding воспроизвёл ошибку и проверяет
host/SWF4–8, данные, getters, наследование, удаление и регистр. Полная
совместимость глобальных имён и завершение стадий не заявлены.

Проверка v0.455: Linux minimal 897/897; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 3/3. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.456 — версионный регистр нативных глобальных имён

Чтение зарегистрированных нативных функций, fallback обычных переменных
и прямые C-вызовы используют общий выбор имени: SWF4–6 учитывают UTF-16-регистр,
host/SWF7–8 требуют точного совпадения. Обёртки используют сохранённое имя;
варианты написания возвращают один Function. global_native_case воспроизвёл
ошибку и проверяет ASCII, Unicode/NUL, host/SWF4–8, lookup/call, счётчики и
CallFunction в трёх режимах JIT/интерпретатора. Политика коллизий при регистрации
остаётся отдельной задачей; стадии не закрыты.

Проверка v0.456: Linux minimal 898/898; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 3/3. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.457 — снимок аргументов прямого глобального вызова

[fvm_call_bytes](../include/flashvm/value.h#L148) копирует аргументы в вектор с GC-корнем до очистки результата
и поиска Function. Результат может совпадать с аргументом; изменение исходного
массива callback не меняет активный вызов. Внешние строковые буферы по-прежнему
должны жить до конца вызова. Обычный GC-барьер нативных callbacks сохранён.
global_call_arguments сначала воспроизвёл порчу аргумента; проверяет host/SWF4–8,
C/script/getter/resolver, имена и строки с NUL, незакреплённые циклические объекты,
совпадение результата с аргументом, изменение массива, GC, ошибки/исключения,
очистку корней и освобождение. Host пропускает __resolve. Полная безопасность
C embedding и одновременного доступа к контексту не заявлена.

Проверка v0.457: Linux minimal 899/899; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 3/3. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.458 — замена нативной регистрации без лишнего корня захвата

Обновление нативной функции сохраняет выбранное имя в SWF4–6. Кеш обёртки
сбрасывается при изменении callback, userdata, захвата или collector-entry;
повторная идентичная регистрация сохраняет Function. Явно сохранённая старая
Function удерживает исходный callback и захват, ненужный кеш больше не удерживает
старый граф. Копирование имени выполняется до публикации: OOM сохраняет старую
регистрацию и кеш. В host/SWF7–8 варианты регистра остаются разными именами.
global_native_replacement воспроизвёл лишний корень; проверяет циклы, реальный GC,
версии, сохранённые Function и повторную регистрацию. Дополнительный allocation
тест перебирает new/new[] до первого успеха, проверяет неизменность при OOM,
повторную попытку и освобождение. Полная проверка аллокаторов и конкурентной
регистрации не заявлена; все стадии открыты.

Проверка v0.458: Linux minimal 901/901; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.459 — политика collector-entry входит в идентичность обёртки

При повторном использовании кеша Function сравнивается и collector_entry.
Новые чтения после внутреннего изменения политики получают актуальную обёртку;
сохранённые Function сохраняют исходную политику. Обычный барьер публичных
нативных callbacks остаётся. native_wrapper_policy воспроизвёл ошибку и проверяет
host/SWF4–8, глобальные и методные обёртки, изменение политики в обе стороны,
сохранённые функции, реальный GC из доверенного тестового callback и очистку
корней. Публичного отключения барьера и полной конкурентной проверки не добавлено.

Проверка v0.459: Linux minimal 902/902; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.460 — корни аргументов конструктора до поиска глобального имени

[fvm_construct_bytes](../include/flashvm/value.h#L227) создаёт снимок аргументов с GC-корнем до поиска конструктора.
Getter/resolver может изменить исходный массив или вызвать GC до начала
построения Function; зарегистрированная C-фабрика также получает стабильный
снимок. Обычный нативный барьер сохранён. Выход остаётся указателем на Object;
контракт наложения выходного указателя на вход не добавлен.
global_construct_arguments воспроизвёл порчу после изменения массива фабрикой.
Проверены host/SWF4–8, C/script/getter/resolver, NUL в именах/строках, циклические
аргументы, изменение массива, GC, объектный результат, ошибки/исключения и
освобождение корней. Host пропускает __resolve. Полная совместимость
конструкторов, аллокаторов и конкуренции остаётся открытой.

Проверка v0.460: полные Linux minimal 903/903 и AGG 922/922; Linux-hosted
NO_OS_PORTS и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer
отключены; все стадии и приёмка на других ОС остаются открытыми.

## v0.461 — версионный выбор имени нативного конструктора

Поиск и замена нативной фабрики используют тот же выбор регистра, что свойства
и глобальные C-функции. В SWF4–6 другое написание обновляет прежнюю регистрацию;
host/SWF7–8 остаются точными. Копирование сохранённого имени выполняется до
публикации: OOM сохраняет старую фабрику и захват. native_constructor_case
воспроизвёл неподдерживаемый alias; проверяет ASCII/Unicode/NUL, host/SWF4–8,
число регистраций, результат и освобождение циклического захвата. Allocation
тест перебирает new/new[] до успеха, проверяет старую фабрику/корень при отказе,
повторную попытку и GC. Это реестр C embedding; завершение ActionNewObject,
registerClass, аллокаторов и конкурентного доступа не заявлено.

Проверка v0.461: Linux minimal 905/905. Полный AGG дал 923/924: timezone
не запустил бинарник из-за сброса права исполнения (PermissionError). После
восстановления права отдельный повтор дал 1/1; все 924 проверки прошли
в этих запусках. Linux-hosted NO_OS_PORTS и heap/global ASan+UBSan — по 4/4.
Stack ASan/LeakSanitizer отключены; все стадии и другие ОС остаются открытыми.

## v0.462 — снимок аргументов прямого конструктора Function

[fvm_function_construct](../include/flashvm/function.h#L85) удерживает незакреплённую Function и копирует аргументы
с GC-корнями до нативной фабрики или чтения prototype. Getter может собрать
мусор и изменить исходный массив до вызова конструктора. Внешние строковые
буферы остаются ответственностью вызывающего; нативный GC-барьер сохранён.
Контракт наложения выходного указателя на вход не добавлен.
function_construct_arguments воспроизвёл порчу и проверяет host/SWF4–8,
script/native, prototype getter с GC, NUL-строки, циклы, изменение массива,
объектный результат, ошибки/исключения и очистку корней. Нативная constructable
запись задаётся внутренним тестом по модели встроенных фабрик. Полная
совместимость конструкторов, аллокаторов, конкуренции и все стадии открыты.

Проверка v0.462: Linux minimal 906/906; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.463 — проверка результата прямой нативной фабрики

Результат фабрики инициализируется undefined. Прямой конструктор Function
публикует только непустой Object своего контекста. Нетронутый результат, скаляр,
пустой Object и объект чужого контекста дают ERROR с пустым выходом; реальные
ошибки/исключения сохраняются. Это согласовано с именованными фабриками.
function_construct_native_result воспроизвёл ошибку и проверяет host/SWF4–8,
формы результата, payload исключения, GC и очистку корней. Произвольные
некорректные адреса хоста не входят в эту проверку; стадии остаются открытыми.

Проверка v0.463: Linux minimal 907/907; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 3/3. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.464 — прямой Function-вызов использует удерживаемый снимок

[fvm_function_invoke](../include/flashvm/function.h#L79) передаёт callback копию аргументов вместо изменяемого
массива хоста. Результат очищается после копирования и может совпадать с любым
аргументом. Ошибки проверки/OOM очищают выход; внешние строки остаются
ответственностью вызывающего. Раскладка корневого кадра и GC-барьер сохранены.
function_invoke_arguments воспроизвёл порчу; проверяет host/SWF4–8, native/script
и внутренний доверенный callback, обоих получателей, оба наложения результата,
циклы/NUL, GC, удержание строк, ошибки/циклические исключения и освобождение.
Полная приёмка C embedding, аллокаторов, конкуренции и стадий остаётся открытой.

Проверка v0.464: Linux minimal 908/908; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. После удаления повторной очистки выхода
тест вызова выполнен ещё раз. Stack ASan/LeakSanitizer отключены; стадии открыты.

## v0.465 — скриптовый конструктор AVM1 игнорирует return

Загруженный скриптовый конструктор возвращает созданный this независимо от
возвращённого значения скрипта. Нативная фабрика сохраняет собственный Object;
host сохраняет прежнюю подстановку возвращённого объекта. Эталон —
FunctionObject::construct в Ruffle function.rs, commit
2372a4e148a67d68efd796f4477b3cddd4f880cd.
function_constructor_return воспроизвёл подмену this. Реальный байткод host/SWF4–8
возвращает undefined/Number/Object/Function/Array/this; проверены побочные эффекты,
прямой и именованный C API, NewObject/NewMethod в трёх режимах с native entries,
GC. Два ранних теста аргументов ожидают правильный this, сохраняя проверки
аргументов/мутаций/GC. Полная классовая семантика, свойства идентичности
конструктора, нативные callable-конструкторы и все стадии остаются открытыми.

Первый полный прогон нашёл два старых boxing-теста с неверной подстановкой
return. Ожидания исправлены: TargetPath сохраняет положительную проверку реального
MovieClip, instanceof связывает prototype с созданным this. GC, исключения и
счётчики сохранены. Итог v0.465: Linux minimal 909/909; AGG, Linux-hosted
NO_OS_PORTS и heap/global ASan+UBSan — по 8/8. Stack ASan/LeakSanitizer
отключены; все стадии и приёмка на других ОС остаются открытыми.

## v0.466 — собственные свойства идентичности скриптового конструктора

До входа в тело созданный this получает __constructor__, а до SWF7 также
constructor со ссылкой на callee. Флаг только DONT_ENUM: свойства доступны
для записи/удаления. Принудительные stored-свойства обходят наследуемые setters
и watchers. Общий helper подготавливает карты свойств/флагов до публикации,
затем удаляет точные старые virtual-слоты; OOM сохраняет прежние метаданные.
Host сохранён. Эталон — define_constructor_props в закреплённом Ruffle function.rs.
function_constructor_identity воспроизвёл отсутствие own-свойств; проверяет
host/SWF4–8, видимость в теле, accessor traps, флаги, перечисление, запись/удаление,
GC, сериализацию графа без установки стандартной библиотеки в приёмнике,
NewObject в трёх режимах с native entries. MovieClip, нативные фабрики и стадии
остаются открытыми.

Проверка v0.466: Linux minimal 910/910; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 6/6. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.467 — идентичность зарегистрированного класса MovieClip

Attach, duplicate и размещение спрайта из SWF определяют метаданные конструктора
после initObject, до вызова класса. Версия исходного movie выбирает собственный
constructor до SWF7 независимо от текущего SWF/контекста приёмника. Старые
библиотеки используют текущую версию. В SWF7+ поле constructor из initObject
сохраняется; __constructor__ и legacy constructor принудительно скрываются.
Исключение сохраняет опубликованный клип с метаданными. Default/unregistered
классы не изменены. Эталон — post_instantiation/construct_on_existing в Ruffle.
Тест проверяет source5–8/ambient6,8, оба реестра, коллизии initObject, три пути
построения, исключения, GC и перенос без установки библиотеки в приёмнике.
Allocation-тест проверяет SWF4–8, data/accessor/native-method, OOM-сохранность
значений/флагов/кеша/захватов, повтор, отсутствие callbacks, NUL и освобождение
циклических корней. Полный lifecycle, все аллокаторы и конкуренция не заявлены.

Проверка v0.467: Linux minimal 912/912, AGG 931/931; Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 6/6. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.468 — сохранённый prototype скриптового конструктора

Загруженный конструктор читает собственное сохранённое значение prototype,
обходя getter, наследование и __resolve. Общий reader для instanceof/Implements
теперь учитывает сохранённые данные script-accessor. Нативный accessor без
таких данных даёт undefined. Host сохраняет обычный поиск; явное fn.prototype
продолжает вызывать getter. Эталон — prototype/get_data в Ruffle script_object.rs.
Новый тест воспроизвёл ошибочный прототип; проверяет host/SWF4–8, Object/primitive
данные accessor, throwing getters, native accessor, наследование, регистр,
resolver, GC, instanceof и NewObject в трёх режимах. Старый NewObject-тест
отличает явное чтение от построения, сохраняя аргументы/GC/исключения. Это
уточняет прежние предположения о prototype getter; снимки аргументов необходимы.
Prototype как native method, зарегистрированные клипы и полная совместимость
остаются открытыми.

Проверка v0.468: Linux minimal 913/913; AGG, Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 8/8. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.469 — сохранённый prototype зарегистрированного клипа по версии source movie

Для библиотеки SWF prototype класса читается как собственное сохранённое
значение, без getter, наследования или resolver. Object из данных accessor
сохраняет прототип; отсутствующие/примитивные данные дают пустую Object-цепочку
вместо отказа attach. Явная версия movie обеспечивает регистр source6/8 независимо
от текущего SWF. Host-библиотеки без версии сохраняют обычное чтение.
Новый тест воспроизвёл неверную цепочку. Source6/8 × ambient6/8 проверяют
Object/Number в accessor, native accessor, наследуемые/смешанные/отсутствующие
поля, прямой примитив, throwing traps, attach/duplicate/размещение, счётчики и GC.
Перенос в контекст противоположной версии без установки библиотеки сравнивает
новый клип с независимо клонированным существующим; C-native accessor исключён
из переноса. Script body attachment снимается по существующему контракту графа.
Отражение примитивного __proto__, native-method prototype, полный lifecycle
классов и другие ОС не сертифицированы; стадии остаются открытыми.

Проверка v0.469: Linux minimal 914/914, AGG 933/933; Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 6/6. Stack ASan/LeakSanitizer отключены;
все стадии и приёмка на других ОС остаются открытыми.

## v0.470 — собственный prototype в виде C-метода

Внутреннее чтение prototype теперь получает кэшированную Function-обёртку
собственного native method, не вызывая callback. Сохраняются source-version
регистр, приоритет data/accessor и отсутствие поиска по наследованию.
Общий helper возвращает [FVM_Result](../include/flashvm/flashvm.h#L42): ошибки создания обёртки передаются через
конструкторы, instanceof, ImplementsOp и регистрацию MovieClip.
Расширены function_constructor_stored_prototype (холодный и тёплый кэш,
SWF4–8/host, GC, instanceof, три режима NewObject) и
movieclip_constructor_stored_prototype (source6/8 × ambient6/8,
attach/duplicate/размещение, отсутствие callback). C-метод исключён из
переноса графа этим тестом; сетевые функции имеют отдельный контракт.
Extends сохраняет обычное чтение superclass.prototype согласно pinned Ruffle
activation.rs action_extends; это отличается от сырых чтений при construction.
Все стадии, примитивный __proto__ и приёмка на других ОС остаются открытыми.

Проверка v0.470: Linux minimal 914/914, AGG 933/933; Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены.

## v0.471 — создание loaded Number до преобразования аргумента

Loaded Number сначала выделяет receiver с собственным сохранённым prototype
и скрытыми constructor identities; только затем выполняет ToNumber. Getter
класса не запускается, primitive/отсутствующий prototype даёт пустую Object-цепь,
изменение класса из valueOf не меняет уже выбранную цепь. Host-путь сохраняет
прежнее обычное чтение после coercion. Общий внутренний allocator удерживает
класс и receiver и публикует только полностью подготовленный объект.
Основание: pinned Ruffle FunctionObject::construct/define_constructor_props и
number.rs constructor, который заполняет заранее созданный this.
number_constructor_stored_prototype проверяет SWF4–8, direct/named C API,
NewObject в трёх режимах, mutation из valueOf, native getter/method, primitive,
missing и mixed spelling. GC внутри factory блокируется native barrier;
реальный сборщик проверяется после возврата. native_instance_allocation
перебирает отказы new/new[] от холодной обёртки до metadata, проверяя null output,
чистые кадры, GC и повторную попытку. Это не сертификат всех native constructors.
String/Boolean и другие фабрики требуют отдельной сверки; все стадии открыты.

Проверка v0.471: Linux minimal 916/916, AGG 935/935; Linux-hosted NO_OS_PORTS
и heap/global ASan+UBSan — по 4/4. Stack ASan/LeakSanitizer отключены.

## v0.472 — loaded String and Boolean receiver preparation

Loaded String and Boolean now use the same prepared-receiver allocator as Number:
select own stored prototype data and define hidden constructor identities before
conversion. Primitive/missing prototype data yields an empty Object chain;
accessor callbacks and inherited lookup do not select the prototype. A String
argument's toString mutation cannot change the already selected receiver chain.
String keeps counted text and its own nonenumerable/nondelete length. Boolean
keeps versioned truth conversion without invoking object coercion callbacks.
Unloaded host constructor lookup order remains unchanged.

Reference: Ruffle 2372a4e148a67d68efd796f4477b3cddd4f880cd,
FunctionObject::construct/define_constructor_props and globals/string.rs and
boolean.rs constructors, which populate the preallocated receiver.
string_constructor_stored_prototype and boolean_constructor_stored_prototype
cover SWF4–8, direct/named C construction and NewObject/NewMethod in interpreter,
explicit native and automatic JIT modes, native accessor/method, stored script-accessor
data, inherited/missing/primitive/mixed-case prototype, skipped __resolve,
identities and post-return GC. String additionally checks
mutation during coercion, embedded NUL text/length, errors and exceptions.
native_instance_allocation now sweeps new/new[] failure boundaries through actual
Number/String/Boolean factories, including length publication, cold method
wrappers, null failure output, clean root/native scopes, collection and retry.
The native barrier still rejects collection inside native factories. Both new
regressions fail against the original v0.471 implementation (missing constructor
identity), and pass after the fix. This does not close constructor
compatibility or any roadmap stage.

### Русский

Загруженные String/Boolean выбирают собственный сохранённый prototype и получают
скрытые свойства конструктора до преобразования аргумента. Getter не вызывается;
примитивное/отсутствующее значение даёт пустую Object-цепочку. Изменение prototype
из toString не меняет выбранную цепь String; сохраняются NUL и собственный length.
Boolean сохраняет правила truth по версии SWF и не вызывает методы объекта.
Проверяются SWF4–8, C API, три режима NewObject/NewMethod, GC после возврата, ошибки и
исключения String и отказы выделения памяти трёх фабрик. Полная совместимость
конструкторов, другие ОС/CPU и все стадии остаются открытыми.

Validation / Проверка v0.472: complete Linux minimal 918/918 and AGG 937/937;
selected heap/global ASan+UBSan 4/4 (stack ASan and LeakSanitizer disabled).
Unicorn 2.1.4: all 26 synthetic encoder success/error checks passed for x86,
ARM/Thumb, ARM64, RV32 and RV64, including far branches and high helper addresses.
These are synthetic ABI checks, not full VM execution on foreign CPUs/OSes.

The final Boolean callback-trap refinement was rerun in minimal, AGG and sanitizer
profiles. Interrupted build outputs/executable permissions were repaired before
the final complete native runs; no behavior failures remain in those runs.

## v0.473 — loaded builtin construction and function-call semantics

Date/Error/Object/Array prepare stored prototypes and hidden constructor identities
before coercion/setters. Date snapshots its receiver before numeric projection;
Error setters see complete metadata. Loaded Object() is bare for nullish inputs;
Array() uses its retained builtin prototype; Error() initializes its caller and
returns undefined, and Error.toString returns raw message data. Appended callback
IDs preserve invocation distinctions across graph transfer. Internal Function
metadata arrays no longer execute public Array.prototype getters.

Nine targeted regressions reproduce failures on v0.472 and pass after the fixes;
seven factories now have cold-wrapper allocation-failure sweeps. See
[BUILTIN_CONSTRUCTION.md](BUILTIN_CONSTRUCTION.md) for tests, reference sources,
callback/GC policy, transfer fallback and remaining numeric-length/boxing limits.
Все стадии остаются открытыми: Date/Error/Object/Array получают prototype и
метаданные до callbacks; разделены обычные вызовы, исправлен raw message Error
и исключён getter Array.prototype из метаданных Function. Полная совместимость,
другие фабрики и реальные запуски других CPU/ОС не заявлены.

Validation v0.473: complete Linux minimal 926/926 and AGG 945/945; nine
selected heap/global ASan+UBSan checks passed (eight together, then the new
Function2 metadata check). Stack ASan and LeakSanitizer remain disabled.
Three scoped constant headers passed a strict C89 syntax probe. Executable
permissions were repaired before final native runs. A one-record malformed-wire
fixture explicitly strips new constructor edges; normal roundtrip tests keep them.
Foreign CPU/OS acceptance and all nine roadmap stages remain open.

Проверка v0.473: полные Linux minimal 926/926, AGG 945/945; девять выбранных
проверок heap/global ASan+UBSan прошли. Stack ASan/LeakSanitizer отключены.
Три новых заголовка констант прошли C89. Приёмка других CPU/ОС и все стадии открыты.

## v0.474 — primitive boxing uses current global constructors

Loaded Object(value), Function.call/apply share AVM1 current-global boxing instead
of stale native-registry/captured constructors. Missing/unusable bindings return
a bare Object for Object conversion and the global receiver for call/apply.
Inherited/case-selected bindings work; resolver lookup stays excluded; getter and
constructor errors/GC obey existing native/trusted barriers. Host behavior and
wire IDs stay unchanged, including transferred host adapters in loaded contexts
without destination standard installation. See [PRIMITIVE_GLOBAL_BOXING.md](PRIMITIVE_GLOBAL_BOXING.md).
Four drivers reproduce failures on v0.473: host/SWF4–8 matrices, three primitive
types/fourteen binding forms, all Action routes, real native entries, GC/exception
lifetime, transfer and new/new[] allocation sweeps. Full compatibility remains open.

Object(value) и call/apply в SWF используют текущие глобальные классы примитивов.
Fallback — новый bare Object либо глобальный this; __resolve пропускается.
Проверены подмены, getters, исключения, GC, перенос и OOM. Другие CPU/ОС и все
девять стадий остаются открытыми.

Validation v0.474: complete Linux minimal 930/930. AGG passed 935/949 in
the full run; 14 binaries could not launch after executable-mode resets.
After restoring their modes, the selected rerun passed 14/14: all 949 checks
have passing evidence across these runs. Four selected heap/global ASan+UBSan
checks passed, including the full allocation sweep. Stack ASan and LeakSanitizer
remain disabled. Generated logs and baseline binaries stay outside committed
source. No new foreign-OS/device or full foreign-CPU run is claimed.

Проверка v0.474: Linux minimal 930/930; все 949 AGG-проверок прошли в полном
прогоне и повторе 14 запусков после восстановления прав исполнения. Выбранные
heap/global ASan+UBSan — 4/4. Stack ASan/LeakSanitizer отключены; все стадии открыты.

### v0.475: Function class calls / вызовы класса Function

Loaded SWF 4–8 `Function()` returns a bare object without arguments and preserves
its first argument without coercion otherwise. Empty `new Function()` allocates
an ordinary object with the stored prototype and hidden constructor identities;
an object argument is returned unchanged. Unloaded host behavior is retained.
The separate call callback has stable graph identity 809. AVM1 NewObject/NewMethod retain native primitive results through an internal
value-returning boundary; the public object-only C API retains its strict contract. This does not close stages 1, 2, 5, 8 or 9.

В SWF 4–8 `Function()` возвращает объект без прототипа при отсутствии аргументов,
иначе первый аргумент без преобразований. `new Function()` без аргументов создаёт
обычный объект с сохранённым прототипом и скрытыми идентификаторами конструктора;
объект в первом аргументе возвращается неизменным. Поведение host API без SWF
сохранено. NewObject/NewMethod сохраняют примитивные результаты через внутренний путь
создания значений; публичный object-only C API сохраняет строгий контракт. Этапы остаются открытыми.

### v0.476: Function/Error property attributes / атрибуты свойств

SWF 4–8 Function.prototype.call/apply are nonenumerable and nondeletable but
writable. Error.prototype.toString has ordinary script-assignment flags and is
enumerable/deletable/writable. Installing before loading stages both flag tables
before any publication, preserving modified slots and rolling back on allocation
failure. Serialized prototypes retain their flags. Host defaults remain unchanged.
These focused checks do not close any roadmap stage.

В SWF 4–8 call/apply скрыты от перечисления и защищены от удаления, но доступны
для записи. Error.prototype.toString имеет обычные атрибуты присваивания скрипта.
При загрузке в host-контекст таблицы флагов сначала подготавливаются целиком;
пользовательские изменения сохраняются, отказ памяти ничего не публикует.
Перенос графа сохраняет атрибуты. Все этапы остаются открытыми.

Evidence / Проверки v0.476: minimal 935 and AGG 954 tests passed across full runs
and permission-repair retries (18/26 executable files respectively). Two focused
heap/global ASan+UBSan checks passed. Native platform and full compatibility
acceptance requirements remain unchanged.

### v0.477: prototype argument boxing / преобразование аргумента isPrototypeOf

Loaded isPrototypeOf now applies current-global primitive boxing before walking
the chain; nullish/unavailable results get a bare fallback. ToObject collapses
native constructor primitive results to undefined without changing NewObject's
value-returning contract. Host behavior and bounded cycle traversal remain.
Tests cover versioned globals, getters/errors, three execution modes and OOM.

В isPrototypeOf загруженного SWF добавлено преобразование примитивного аргумента
через текущий глобальный конструктор. ToObject принимает только объектный
результат; NewObject по-прежнему сохраняет примитив нативного конструктора.
Проверки затрагивают этапы 1/2/7/8, не закрывая их и не заменяя приёмку этапа 9.

### v0.478: watch callback boxing / преобразование callback в watch

Loaded watch converts its callback through current global boxing constructors,
after name conversion. A native factory may produce the actual installed
Function; unsuccessful conversion preserves an existing watcher. Handler roots,
GC after clearing the boxing global, graph transfer without standard installation,
name/factory ordering, exceptions and OOM replacement retries are checked.

В watch добавлено преобразование callback после преобразования имени.
Проверены обычные и ошибочные глобалы, сохранение прежнего наблюдателя,
GC/перенос обработчика и отказы памяти. Нативный GC-барьер при регистрации и
поведение host без SWF сохранены. Это работа этапов 1/2/6/7/8; этап 9 и остальные
стадии остаются открытыми до полной приёмки.

### v0.479: ASSetPropFlags conversion / преобразования ASSetPropFlags

Loaded target boxing and AVM1 set/clear conversion now precede property-list
conversion. Saturating UInt16 narrowing handles fractional/negative/NaN values;
only supported attribute bits 0–7 are accepted. Extended version flags remain
open. Target roots, conversion order/failures, atomic attribute publication and
OOM retries are tested. Host behavior and ABI/callback identities are unchanged.

В ASSetPropFlags исправлены преобразования объекта и числовых флагов, порядок
побочных эффектов и случаи дробных/отрицательных/NaN значений. Дополнительные
version-флаги ещё не реализованы. Проверки не закрывают ни один этап роадмапа.

### v0.480: ASSetPropFlags stored names / сохранённые имена атрибутов

Loaded ASSetPropFlags now resolves property-list names case-insensitively even
for SWF7–8, preserving the selected own slot's stored spelling in the staged
attribute map. Ordinary lookup and unloaded matching remain unchanged. Tests
cover data/method/accessor slots, NUL/Unicode/long names, repeated aliases,
enumeration, transfer into SWF8, three execution modes and OOM retries.

Исправлены сравнение имён и сохранение написания ключа в ASSetPropFlags.
Унаследованные свойства не изменяются; getters не вызываются. При переносе
в SWF8 атрибуты сохраняются. Конфликтующие собственные имена, version-флаги и
приёмка всех стадий остаются открытыми.

### v0.481: Math namespace metadata / атрибуты Math

Loaded methods/constants are readonly, nonenumerable and nondeletable. First-load
activation stages only unchanged canonical host fields, retaining custom state.
Already loaded contexts preserve explicit flag clearing on reload. Tests cover
26 fields, C/three AVM1/JIT write modes, enumeration/deletion, graph transport,
GC and first-load OOM retries. Existing numeric values/operations are unchanged.

Исправлены атрибуты Math и атомарная первая загрузка при предварительной установке
библиотеки. Пользовательские изменения и снятая после загрузки защита сохраняются.
Числовая точность и полная приёмка всех стадий остаются открытыми.

### v0.482 — сохранение встроенного состояния при reload / builtin reload state

Переход host → loaded теперь выполняется один раз: повторная загрузка SWF4–8
сохраняет изменённые флаги встроенных прототипов. Проверены все пары версий,
C/interpreter/explicit/auto JIT, GC и отказ выделения памяти с повтором.
See [BUILTIN_RELOAD.md](BUILTIN_RELOAD.md). This closes the repeated attribute
activation regression only; all nine stages and full movie lifecycle semantics
remain open.

### v0.483 — фиксированные Math constants / fixed Math constants

Loaded Math uses canonical binary64 constants, correcting LOG10E's libm-derived
one-bit rounding discrepancy. Host values and custom state remain preserved;
first-load updates are transactional under OOM. Проверены побайтовые значения,
C/AVM1/JIT, перенос графа, GC и повтор после отказа памяти.
See [MATH_ATTRIBUTES.md](MATH_ATTRIBUTES.md). Exact Math functions, cross-platform
runtime acceptance and all nine roadmap stages remain open.

### v0.484 — class attributes independent of prototypes

Number constants and Date.UTC now activate independently of customized public
prototypes. Сохраняются изменённые поля/флаги, primitive metatable и прототипы;
проверяются OOM, GC, перенос и C/AVM1/JIT. See
[STATIC_CLASS_ACTIVATION.md](STATIC_CLASS_ACTIVATION.md). This is a first-load
metadata fix, not completion of stage 1 or any other roadmap stage.

### v0.485 — independent String/Object class activation

First-load String.fromCharCode and Object.registerClass attributes now activate
independently of public prototype state. Подготовка атомарна при OOM, getter
prototype не вызывается, изменённые поля/флаги и reload сохраняются.
See [STATIC_CLASS_ACTIVATION.md](STATIC_CLASS_ACTIVATION.md). All nine stages
remain open; full customized prototype and platform acceptance is not claimed.

### v0.486 — independent prototype method attributes

Number/Date/String/Array now prepare each canonical native method's default
SWF attributes independently of optional prototype payload conversion.
Изменённый anchor-метод не мешает остальным: проверяются пользовательские
флаги/data/accessor, OOM, GC, перенос и C/AVM1/JIT. See
[PROTOTYPE_METHOD_ACTIVATION.md](PROTOTYPE_METHOD_ACTIVATION.md). Customized
payload/layout policy is preserved; all nine roadmap stages remain open.

### v0.487 — UInt16 ASSetPropFlags and version visibility

Реализованы UInt16-атрибуты и маски видимости SWF4–8 для обычных свойств,
getter, нативных методов, __resolve и super; запись снимает версионные биты,
перенос сохраняет их. Membership/enumeration и raw Array имеют отдельные правила.
See [PROPERTY_VERSION_FLAGS.md](PROPERTY_VERSION_FLAGS.md) for tests, embedding
contracts and old-reader limitations. The builtin version-annotation audit,
intrinsic field interactions and all nine roadmap stages remain open.


### v0.488 — exhaustive property attribute regression coverage

Добавлены полный перебор 65 536 UInt16-наборов атрибутов для SWF4–8,
проверки записи/readonly/удаления и повторных вызовов интерпретатора,
явного и автоматического JIT. See [PROPERTY_VERSION_FLAGS.md](PROPERTY_VERSION_FLAGS.md).
This strengthens regression evidence for stages 1/7/8; it adds no new player
feature and closes none of the nine stages. Foreign OS/architecture runtime
acceptance and the builtin version-annotation audit remain open.


### v0.489 — signed Array constructor length

Загруженные Array(number)/new Array(number) используют clamped Int32,
включая дробные/отрицательные значения, NaN и бесконечности. Знаковая длина
сохраняется в native storage и графовом переносе, читается без unsigned-cast;
проверены readonly, рост индексов, GC и OOM/retry. See
[ARRAY_SIGNED_LENGTH.md](ARRAY_SIGNED_LENGTH.md) for RU/EN contracts and limits.
Raw unsigned length assignment remains distinct. Negative native end/splice
operations, virtual length and all nine roadmap stages remain open.


### v0.490 — native Array operations on negative length

Native push/pop/shift/unshift теперь используют знаковую длину, raw данные,
рост до записи и последующее сокращение length с отдельными readonly/nondelete
правилами. Проверяются virtual data, отсутствие getter/setter/watch вызовов,
версионные флаги, GC/перенос, C/AVM1/JIT, OOM и бюджет. See the v0.490 section
of [ARRAY_NEGATIVE_ENDS.md](ARRAY_NEGATIVE_ENDS.md). Negative native splice,
signed overflow and all nine roadmap stages remain open.


### v0.491 — native negative splice and captured-bound routing

Native splice поддерживает отрицательную длину и знаковые ключи. Captured
negative bounds принудительно выбирают generic путь даже после coercion,
изменившего живую длину, или при unsigned raw storage. Проверяются readonly/
nondelete, virtual data, version bits, C/AVM1/JIT, GC/перенос, OOM и бюджет.
See [ARRAY_NEGATIVE_SPLICE.md](ARRAY_NEGATIVE_SPLICE.md). Signed overflow,
arbitrary/virtual native length and all nine roadmap stages remain open.


### v0.492 — retained numeric Array length

Loaded numeric length assignment retains fractional, signed, nonfinite and
out-of-Uint32 Numbers, with separate wrapping Int32 traversal/truncation bounds.
Сохраняются primitive metatable/GC-циклы и графовый перенос; readonly/nondelete,
version flags и методы, записывающие/не записывающие length, проверены отдельно.
See [ARRAY_NUMERIC_LENGTH.md](ARRAY_NUMERIC_LENGTH.md) for RU/EN contracts,
coverage and wire-reader compatibility. Nonnumeric/virtual length and all nine
roadmap stages remain open.


### v0.493 — budgeted fast native splice staging

Fast loaded splice now charges stored-index copying and inserted arguments,
sharing the AVM1 budget and worker cancellation scope. Проверены C/direct invoke/
интерпретатор/JIT, sparse/ignored tails, real worker stop, staged-source preservation,
GC и OOM/retry. See [ARRAY_SPLICE_BUDGET.md](ARRAY_SPLICE_BUDGET.md).
Argument-coercion side effects remain visible after a staging error. Generic
mutations retain their existing partial-write policy; all nine stages remain open.

### v0.512 — Undefined this for anonymous CallMethod

Implemented / реализовано: anonymous loaded CallMethod supplies an Undefined
script this cell, separates Function2 preloads from inherited caller cells,
and creates no super facade for an Undefined actual receiver. Named nested
calls restore their own receiver, then the suspended caller metadata.
Tests / проверки: anonymous_undefined_this, its roots/allocation/transport
variants, and corrected anonymous_call_super regressions; interpreter and native
JIT body bridges share the policy. See [RU/EN contract](ANONYMOUS_UNDEFINED_THIS.md).
Qualified string paths, native receiver coercion, complete AVM1 compatibility
and all nine roadmap stages remain open / остаются открытыми.

### v0.513 — qualified Undefined this paths

Implemented / реализовано: GetVariable, SetVariable and qualified Delete2 use
Undefined this instead of the embedding receiver when selecting a path target.
Tests / проверки: anonymous_this_paths (including transport and native JIT),
its roots and allocation variants. See [RU/EN contract](ANONYMOUS_THIS_PATHS.md).
Arbitrary this-cell assignment, native receiver coercion and all nine stages
remain open / остаются открытыми.

### v0.514 — NanoSVG static-dependency audit

Implemented / реализовано: ELF audit rejects upstream libnanosvg.so sonames as
well as the existing fvm_* aliases. Regression fixtures demonstrate the former
false pass and stale-evidence replacement. See [EN](PLATFORM_VALIDATION.md) /
[RU](PLATFORM_VALIDATION.ru.md). Foreign OS execution, transitive/dlopen audits
and all nine roadmap stages remain open / остаются открытыми.

### v0.515 — mutable typed this cells

Implemented / реализовано: exact SetVariable this in SWF5–8 replaces the active
typed cell; typed Function2 inheritance, GC roots for suspended values, owned
borrowed strings, With/Catch copies and shared Try/Finally state. Tests / проверки:
this_cell_assignment, roots/allocation/transport variants and this_cell_blocks.
See [RU/EN contract](THIS_CELL_ASSIGNMENT.md). Native receiver coercion, complete
scope/SWF semantics and all nine roadmap stages remain open / остаются открытыми.

### v0.516 — SWF5 With this keyword case

Implemented / реализовано: the innermost With scope overrides the local frame
hint for this keyword folding; local functions with With closures retain local
recognition. Tests / проверки: with_this_case (including transport and native JIT),
its roots and allocation variants. See [RU/EN contract](WITH_THIS_CASE.md).
Complete scope/SWF semantics and all nine stages remain open / остаются открытыми.

### v0.517 — exact Array index whitespace

Implemented / реализовано: vertical tab no longer classifies a literal Array
property as an index or triggers overflow truncation. Tests / проверки:
array_index_whitespace, array_index_whitespace_effects and corrected
array_named_index expectation. See [RU/EN contract](ARRAY_NAMED_INDEX.md).
Nonnumeric Array length and all nine stages remain open / остаются открытыми.

### v0.518 — exact root path keyword

Implemented / реализовано: only exact first-token _root bypasses ordinary
property lookup in loaded paths; mixed-case spellings retain shadowing,
getters and qualified call receivers. Tests / проверки: path_root_case and
its roots/allocation variants. See [RU/EN contract](PATH_ROOT_CASE.md).
General path compatibility and all nine stages remain open / остаются открытыми.

### v0.519 — fail on missing CTest command artifacts

Implemented / реализовано: native ELF discovery rejects missing/directory
command files inside the build tree even alongside valid artifacts; output
arguments remain optional. Tests / проверки: test_elf_dependencies includes
false-pass and stale-status regressions. See PLATFORM_VALIDATION.md and
PLATFORM_VALIDATION.ru.md. All nine stages remain open / остаются открытыми.

### v0.520 — apply respects deleted Array length

Implemented / реализовано: loaded Function.apply uses zero arguments when an
Array list lacks own length data, instead of reviving cached native length.
Tests / проверки: function_apply_deleted_length and roots/allocation variants.
See FUNCTION_APPLY.md and FUNCTION_APPLY.ru.md. Other native Array deletion
semantics and all nine stages remain open / остаются открытыми.

### v0.521 — live own Array length in native methods

Implemented / реализовано: deleted/recreated length is read as live own data;
native writes recreate ordinary length, preserve readonly policy and truncate
only old numeric data. Incoming moves are rooted across coercion. Tests /
проверки: array_deleted_length plus roots, flags and allocation variants.
See [RU/EN contract](ARRAY_LENGTH_STORAGE.md). Indexed assignments, sortOn
argument-list lengths and all nine stages remain open / остаются открытыми.

### v0.522 — live sortOn field and option list lengths

Implemented / реализовано: sortOn captures own signed field-list length once,
converts names before option-list length, and ignores mismatching options.
Tests / проверки: array_sort_on_live_lengths plus roots/allocation variants.
See [RU/EN contract](SORT_ON_LIVE_LENGTHS.md). General indexed writes and all
nine stages remain open / остаются открытыми.

### v0.523 — loaded sortOn beyond 64 fields

Implemented / реализовано: loaded sortOn grows dynamic field/option preparation
instead of rejecting counts above 64; each compared field charges shared work.
Tests / проверки: array_sort_on_many_fields plus roots/allocation variants.
See [RU/EN contract](SORT_ON_MANY_FIELDS.md). General Array/SWF compatibility
and all nine stages remain open / остаются открытыми.

### v0.524 — live length before general Array indexed writes

Implemented / реализовано: general indexed writes convert live own length once,
apply raw growth before own flags/setters and preserve setter length mutations.
Detached input graphs stay rooted across coercion. Tests / проверки:
array_index_live_length plus roots/allocation variants.
See [RU/EN contract](ARRAY_INDEX_LIVE_LENGTH.md). Remaining Array/SWF semantics,
real foreign-platform acceptance and all nine stages remain open / остаются открытыми.

### v0.525 — native method-valued own Array length

Implemented / реализовано: raw own native method slots resolve to stable Function
data for length coercion, preserving case policy, GC roots and wrapper errors.
Tests / проверки: array_method_length plus roots/allocation variants, including
graph roundtrips and C/interpreter/JIT routes.
See [RU/EN contract](ARRAY_METHOD_LENGTH.md). General Array/SWF compatibility,
real foreign-platform acceptance and all nine stages remain open / остаются открытыми.

### v0.526 — parallel Android executable staging

Android CTest/ADB invocations upload unique binaries while retaining shared
fixture working directories; cleanup preserves primary failures and removes only
the invocation's binary. Девять host transport tests включают одновременные
запуски одного target, ошибки загрузки/очистки и timeout. See PLATFORM_VALIDATION.md
and PLATFORM_VALIDATION.ru.md. This is stage 9 tooling evidence; real Android
execution and all nine roadmap stages remain open / остаются открытыми.

### v0.527 — typed native Array length

Loaded native length retains all valid value types; AVM1 conversion controls
truncation independently of stored data. GC and graph transport retain typed
cycles/metadata with malformed-reference validation. Tests: array_typed_length,
roots, allocation and wire variants. См. [RU/EN contract](ARRAY_TYPED_LENGTH.md).
Deleted/recreated/virtual length assignment, real foreign OS acceptance and all
nine roadmap stages remain open / остаются открытыми.

### v0.528 — recreated/virtual Array length assignment

Exact loaded length writes prepare coercion/truncation before descriptor flags
and virtual dispatch. Loaded addProperty permits length and preserves its typed
data; descriptor re-resolution avoids double coercion after native reinstatement.
Tests: array_length_reassignment, roots/allocation variants. См.
[RU/EN contract](ARRAY_LENGTH_REASSIGNMENT.md). Original native-descriptor
mutation, complete compatibility and all nine stages remain open.

### v0.529 — native length reentry and obsolete GC edges

Exact native writes select the descriptor after conversion; deleting length
releases obsolete cached Object/String/metatable edges. Tests: native reentry,
cache GC/alias/shared-edge controls, existing typed/recreated suites. Linux
minimal: 1095 cases; nine targeted ASan/UBSan cases. См.
[RU/EN contract](ARRAY_LENGTH_CACHE_GC.md). Full compatibility and real foreign
OS acceptance remain open; no roadmap stage is closed.

### v0.530 — Linux validation checkpoint (documentation only)

Recorded v0.529 implementation evidence: minimal 1095; AGG/Cairo 1115 each;
26 fresh Unicorn cases per profile; direct ELF audits 1084/1104/1104 artifacts.
Nine targeted ASan/UBSan cases and 26 build-definition checks passed. См.
[RU/EN checkpoint and limits](LINUX_CHECKPOINT_V529.md). No executable feature
change. All nine completion stages remain open / остаются открытыми.

### v0.531 — build-selected automatic JIT

Implemented / реализовано: DEFS JIT seeds new contexts with automatic native
compilation and interpreter fallback; INTERPRETER retains the manual default.
Explicit options, independent contexts and destination graph policy remain
available. Tests / проверки: execution_build_default and execution_modes;
30 definition configurations. Native receiver frame metadata also fixes
BitmapData.loadBitmap resource selection; its GC/transport scenarios run in
three modes. See [RU/EN contract](JIT_BUILD_DEFAULT.md).
Full backend/platform acceptance and all nine stages remain open.


### v0.532 — automatic-JIT Linux validation checkpoint

Recorded / зафиксировано: clean v0.531 minimal-jit release-runner validation,
1097 CTest cases, 26 fresh Unicorn cases and 1086 direct ELF artifacts;
precommit minimal/JIT 1096 each, 30 definition cases and three ASan/UBSan cases.
See [RU/EN evidence and limits](LINUX_JIT_CHECKPOINT_V531.md). Documentation
only; real foreign OS/CPU acceptance and all nine stages remain open.


### v0.533 — VM fault diagnostics and preservation policies

Implemented / реализовано: independent NONE/BACKTRACE/ZIP/ZIP_CODE/DEBUGGER
fault actions and NATURAL/FORCE detail. Copied source/body reports, synchronous
live argument/local/register inspection, raw heap/class snapshots, CRC ZIPs,
active structured JIT bytes and original-report preservation across replay.
Tests: crash_c_api, crash_diagnostics, crash_allocation, crash_archive_host and
execution_mode_frame_replay; targeted ASan/UBSan. See
[RU/EN contracts and limits](CRASH_DIAGNOSTICS.md). First-chance VM statuses
are supported; asynchronous OS signals/SEH and native-PC unwinding remain open.
SWF/SWD source import is the next user-requested debugger work. No roadmap stage
is closed / все этапы остаются открытыми.


### v0.534 — source-aware debugger API and runnable tutorials

Implemented / реализовано: bounded matching SWF/SWD source import, copied
executing source lines and ZIP source modules, interpreter/JIT/native frame
classification, live frame/argument/local/register inspection at ordinary
breakpoints with fault action NONE. Added six C89 tutorials under
[examples/debugger](../examples/debugger/README.md), with every code line
commented, explicit errors and no assertions. Each tutorial documents purpose,
implementation, ownership and linked functions. The complete
[EN](DEBUG_API.md)/[RU](DEBUG_API.ru.md) reference describes all debugger APIs.
See [SWD contracts and limits](SWD_DEBUGGING.md). Tests include malformed/truncated
symbols, CWS, ambiguous bodies, atomic OOM retries, independent ZIP/source reads
and a tutorial/documentation contract check. All nine stages remain open;
OS signals/SEH, native-PC unwinding and foreign-platform acceptance remain open.

Validation / проверки v0.534: Linux x86-64 strict C90/C++98 Release minimal
and minimal-jit each passed 1110 CTest cases, including all six tutorials,
independent ZIP CRC/JSON/source reading and API/documentation coverage.
Five targeted ASan/UBSan tests passed: crash_diagnostics, crash_allocation,
execution_mode_frame_replay, swd_sources and swd_allocation (stack-use-after-return
on; LeakSanitizer off). Stale incremental objects were rebuilt and generated
ELF execute permissions repaired before the final complete passing runs.


### v0.535 — complete example catalog and API navigation

Documentation / документация: examples/README.md covers all 78 example folders,
base programs and standalone AS sources, with alphabetically sorted thematic
subgroups, linked contents and a flat alphabetic glossary. Each example links
to its own README, source files and demonstrated API guides/declarations.
Added missing README files and corrected obsolete example target names.
Executable C/C++, external-compiler AS and conceptual notes are distinguished.
Existing source paths and build targets are preserved. All nine stages remain open.

Validation / проверки: all 78 entries occur in the linked contents, descriptions
and glossary; subgroup/entry/glossary sorting checked. All 1870 relative file
and Markdown-anchor links resolve; every directly called public C API appears
in its example README. Existing debugger tutorial/API checker passed. No runtime
or build-target behavior changed.

### v0.536 — source-linked manuals and standing documentation rules

Documentation / документация: manuals and tutorial READMEs link referenced
functions, types, macros/defines and constants to actual source declarations
with current line anchors. A reusable refresh/check command maintains these
links after code movement. Standing API/example documentation and alphabetic
catalog requirements are recorded in AGENTS.md and the
[RU/EN maintenance guide](DOCUMENTATION_GUIDELINES.md). No runtime behavior
changed; all nine completion stages remain open.

Validation / проверки v0.536: 6170 relative Markdown/file links resolve,
including 3530 source-line links; symbol-labelled source links match the named
symbol on that line. The 78-entry catalog and debugger tutorial/API checks pass.
Repeated refresh is stable; simulated source-line movement updates links while
preserving headings and fenced examples. The existing isolated version-refresh
check passed. Runtime code was unchanged and runtime suites were not rerun.


### v0.537 — concise example descriptions in the catalog contents

Documentation / документация: all 78 example links in the structured contents
now have a short, smaller italic description on the same line. Alphabetical
groups, description anchors and the final flat glossary are preserved. The
format is recorded in the standing documentation rules. No runtime change;
all nine stages remain open.


### v0.538 — stage quality, ToggleQuality and explicit vector coverage

Implemented / реализовано: context-local quality API, BEST preference across
ToggleQuality, interpreter dispatch without operand changes and automatic-JIT
fallback. LOW controls solid/stroke/gradient/bitmap MovieClip edge coverage on
AGG/Cairo without global renderer state; standalone path APIs retain AA.
Added a line-commented C89 tutorial with full README/API links and catalog entry.
Tests: stage_quality and stage_quality_render; source dispatch is now 99/100.
Validation: minimal and minimal-JIT 1113/1113 each; AGG and Cairo 1132/1132
each; eight affected AGG+JIT tests passed ASAN/UBSAN. Generated ELF execute
bits lost by workspace synchronization were repaired before successful reruns.
See [RU/EN API contract](STAGE_QUALITY.md). Historic sampling grids, bitmap
quality differences, script quality properties, StopSounds and foreign-platform
acceptance remain open. No completion stage is closed.

### v0.539 — replaceable multimedia/device bridges and real FFmpeg backend

Implemented / реализовано: src/multimedia audio/video/camera/input/common,
C89 callback/session ABI, borrowed S16/RGBA buffers, explicit capture formats,
real FFmpeg demux/decode/drain/seek/convert/cleanup and pinned explicit static SDK.
Custom bridges remain available with NO_MEDIA. Native input adapters call Linux
evdev, Win32, Core Graphics and Android NDK functions behind target guards.
Added four annotated executable tutorials, source-linked guide and catalog.
Validation: MEDIA full suite 1120/1120; NO_MEDIA bridge tests 3/3; three
affected tests passed ASAN/UBSAN (upstream SDK not instrumented, LeakSanitizer
unavailable under the runner). Real-file tutorial fixture checks passed with
and without FFmpeg; static SDK recipe and source/catalog/API links verified.
Speech/TTS/STT is the next related bridge increment. Physical audio output,
SWF/AS multimedia integration, camera hardware and foreign OS runs remain open.
No roadmap stage is closed.

### v0.540 — explicit native TTS/STT providers and prepared-host tutorials

Implemented / реализовано: speech/tts and speech/stt; replaceable C89 voice and
recognition sessions with strict UTF-8, explicit microphone opening and retained
transcript query/copy. Real Windows SAPI TTS/dictation, Linux SSIP TTS and optional
static ALSA/Vosk capture/inference, macOS Speech Synthesis and optional
Speech/AVFoundation STT, Android JNI plus actual Java speech service helpers.
Explicit filesystem/abstract SSIP endpoints preserve binary names, embedded NULs
and exact native connect lengths on Linux/Android. Four documented tutorials cover executable TTS/STT and Android/macOS native app
preparation, real permissions, system services, ownership and cleanup.
Validation: MEDIA full suite 1128 passed, one explicitly skipped named Unix
endpoint test (1129 total; runner denies socket(AF_UNIX) before namespace choice).
NO_MEDIA speech checks: seven passed, same one skip. Five affected speech tests
passed ASAN/UBSAN; LeakSanitizer is unavailable in this runner. Real socketpair
I/O, binary names/lengths and intercepted connect arguments are tested separately
from an actual endpoint/daemon or audible-output run. Twenty Android JNI/Unix
adapter/example units passed C++98 source compilation with the official JNI
header; four Java sources compiled against Android API 35. Four optional Linux
ALSA/Vosk units compiled against ALSA 1.2.12/Vosk 0.3.45 headers; no complete Vosk
model/microphone run is claimed. Tutorial comments/API coverage, all 87 catalog
entries, source links and version metadata passed. Native Windows/macOS/Android
hardware acceptance remains open. No roadmap stage is closed.

### v0.541 — named and indexed AVM1 stage quality

Implemented / реализовано: MovieClip `_quality` and `_highquality` accessors,
GetProperty/SetProperty indices 16/19, case-insensitive counted labels and the
legacy numeric threshold policy. Named null/undefined handling remains distinct
from versioned action conversion (SWF4–6 zero, SWF7–8 NaN). Stable callback IDs
preserve accessors through graph transport; quality remains destination-context
state. Conversion errors leave stage state unchanged. Named native coercion
retains the existing prohibition on explicit GC; intrinsic action coercion is
protected by execution roots through real collection.

Validation: minimal full suite 1129 passed, one existing explicitly skipped Unix
endpoint test (1130 total). Three focused tests passed in the JIT profile and
three under ASAN/UBSAN with leak detection disabled for this runner. Tests cover
SWF4–8 in both requested execution modes, case/count boundaries, signed zero,
NaN/infinities/thresholds, coercion errors, GC and serialized native accessors.
The existing line-commented stage-quality example now demonstrates both named
properties; RU/EN contracts and compatibility inventory are updated. Pinned
Ruffle source is a semantic cross-check, not original Flash Player acceptance.
Historic quality sampling grids, StopSounds, native platform runs and the other
roadmap acceptance requirements remain open. No stage is closed.

### v0.544 — browser documentation viewer

Implemented / реализовано: root `view_docs.py`, engine in `doku_viewer/`,
loopback HTTP server, searchable Markdown navigation for project/docs/examples,
tables/fences/Unicode heading anchors, sanitized HTML, Pygments source lines,
`#L<number>` selection and scrolling, local CSS/JS and raw text views.
Pinned dependencies run on Python 2.7.9 and Python 3; no VM build is needed.
Validation: five actual HTTP/render/confinement tests pass separately on exact
CPython 2.7.9 and CPython 3.12. All 676 documentation/example/entry Markdown pages
render on 3.12. Links and all 87 example catalog entries pass. Chromium was
unavailable and its download failed, so browser screenshot/layout acceptance
and native Windows/macOS execution are not claimed. No roadmap stage is closed.

### v0.546 — context audio outputs, StopSounds and global stopping

Implemented / реализовано: six C89 channel APIs with copied host output tables,
active state, retryable failures, all-output stop attempts, native callback/GC
barriers and terminal context cleanup. AVM1 StopSounds and global stopAllSounds
use the same real host stop callbacks; stable global callback transport affects
only destination-context outputs. Added a fully commented PCM file-sink tutorial,
RU/EN detailed contracts and source links. Dispatch inventory now has 100/100
source references; this is not a sound/AVM1 completion certificate.

Validation: minimal full suite 1133 passed plus one existing explicitly skipped
named Unix endpoint test (1134 total). Three focused JIT and three ASAN/UBSAN
checks passed (LeakSanitizer disabled for this runner); four targeted MEDIA
checks passed, including real FFmpeg WAV decoding into registered PCM output
and StopSounds. Actual tutorial fwrite/fclose appended four bytes and reported
inactive/one stop. Atomic registration OOM, allocation-free stop/close, failed
output retry, callback reentry, teardown, function stack preservation and actual
serialized global callback isolation are tested. All 88 catalog entries and
109 multimedia/tutorial source files pass documentation checks. Full SWF sound
resources, streaming/mixing/envelopes and audible/native device acceptance remain
open. No roadmap stage is closed.

### v0.547 — optional native Linux ALSA playback output

Implemented / реализовано: explicit static ALSA SDK import, C89 open/close
factories, separate native open/write/start/drop/reprepare/close source adapters,
nonblocking complete-frame/error policy and independently host-owned provider
lifetime. Added an explicit-device, fully line-commented tone tutorial and RU/EN
API/preparation contracts. Default/foreign builds retain UNSUPPORTED factories.

Validation: five actual native tests passed on static ALSA 1.2.12, and the same
five passed ASAN/UBSAN on FlashVM (external SDK not instrumented, LSAN disabled).
Real built-in null PCM validates library operations; linker-wrapped short write,
EAGAIN, zero progress and start failures validate discard/retry state. The null
endpoint tutorial completed with EOF input, ELF has no dynamic libasound and
missing static SDK configuration is rejected. Default full suite 1136 passed,
one existing named Unix endpoint test explicitly skipped (1137 total). All 89
catalog entries and 115 bridge/tutorial files pass documentation checks.
Physical audible output, desktop server/plugin configurations, other OS playback
and full SWF sound integration remain open. No roadmap stage is closed.

### v0.548 — root SWF sound resource views and explicit PCM submission

Implemented / реализовано: five C89 APIs count/enumerate/find DefineSound root
resources in canonical loaded FWS/CWS, expose borrowed nominal metadata, decode
bounded native/little-endian 16-bit PCM ranges and submit callback-independent
copies to context audio channels. Exact PCM lengths, selected duplicate IDs,
version-3-format gating, sample/channel units, lifetime and temporary memory
limits are documented. This is explicit host resource output, not automatic
StartSound/SWF timeline playback. Added a full line-commented export tutorial.

Validation: minimal full suite 1141 passed and one existing named Unix endpoint
skip (1142 total). Four targeted native ALSA null-PCM pipeline tests and four
ASAN/UBSAN tests passed (external SDK/zlib not instrumented, LSAN disabled);
three targeted JIT-profile tests passed. Independent SWF1–8 mono/stereo fixtures,
CWS ownership, long headers, signed limits, capacity/range validation, malformed
PCM/duplicate IDs, allocation-free lookup/read, atomic OOM and successful reload
inside output callback are covered. Actual tutorial FWS/CWS raw export matched
expected bytes; unsupported/empty sounds created no output. All 90 catalog
entries and 117 bridge/tutorial files pass documentation checks.
Automatic StartSound, streaming, loops/envelopes/mixing, AS Sound, compressed and
eight-bit decoding, original player equivalence and foreign native platform
acceptance remain open. No roadmap stage is closed.
### v0.549 — SWF ADPCM resource decoding

Read/submit now decode format 1 with 2–5-bit codes, independent mono/stereo
state, 4096-frame blocks and signed saturation. Full declared-stream validation
precedes publication; no allocation or decoder cache is added. Metadata remains
nominal. Other compressed codecs, eight-bit PCM, automatic timeline playback,
mixing and native-platform acceptance remain open. No stage is closed.

ADPCM format 1 реализован для явного чтения/отправки ресурса. Проверяется весь
заявленный поток до записи; этапы роудмапа остаются открытыми.
Validation v0.549: minimal suite 1142 passed plus one existing named-Unix-socket
skip (1143 total). Three affected tests passed ASAN/UBSAN (LSAN disabled;
external SDK/zlib uninstrumented). Eight independently packed FLV/SWF fixtures
matched system FFmpeg byte-for-byte across widths 2–5 and mono/stereo, including
saturation, adaptive indices and block transitions. Truncation leaves output
unchanged; zero-length requests still reject truncated data. Catalog 90 entries
and source/anchor links checked. This is not original Flash Player acceptance.

### v0.550 — complete raw eight-bit sound conversion

Implemented / реализовано: DefineSound PCM formats 0/3 now accept eight-bit
unsigned input and expand it to native S16 using (byte - 128) * 256. Metadata
retains its original width; range, memory and callback contracts are unchanged.
All 256 values, mono/stereo, SWF1–8 (format 3 from SWF4), slices, invalid capacity,
empty ranges and actual channel submission are covered by swf_sound_u8.cpp.
Four independent raw-U8 FFmpeg oracle comparisons are byte-exact. Three affected
tests pass ASAN/UBSAN (external SDK not instrumented; LSAN disabled). Original
Flash amplitude matching, other codecs and timeline sound playback remain open.
Minimal full suite: 1143 passed plus one existing Unix-endpoint skip (1144 total).
No roadmap stage is closed. Восьмибитный PCM реализован, стадии остаются открытыми.

### v0.551 — copied root StartSound/SOUNDINFO inspection

Implemented / реализовано: C89 event count/ordinal/envelope APIs; copied
one-based frame, flags, in/out positions, loop count and independent 44100 Hz
envelope points. All controls, reserved bits, gain bounds, exact record endings
and root frame structure validate before publication. Selected events resolve
unique DefineSound IDs; count deliberately performs syntax-only reference
inspection. No allocation, borrowed output pointers, playback or scheduling.
The line-commented exporter now prints controls before explicit PCM output.

Validation covers all 64 flags in SWF1–8, every truncated prefix, absent/duplicate
IDs, forward references, multiple frames, CWS, 255-point/long-tag envelopes,
wrong gain/ABI sizes and unchanged outputs. Allocation denial verifies all three
queries are allocation-free. Four focused tests passed ASAN/UBSAN (LSAN disabled,
external SDK not instrumented) and the JIT build profile. The actual C89 tutorial
prints independent event/envelope bytes, exports expected U8 PCM and rejects
truncated controls before creating output. Twelve ADPCM/U8 FFmpeg oracle cases
still match exactly. These are metadata APIs, not automatic timeline playback.
Minimal full suite: 1144 passed and one existing Unix-endpoint skip (1145 total).
StartSound2/buttons/streaming, applying loops/envelopes, mixing and final native
platform acceptance remain open. No roadmap stage is closed.

API StartSound/SOUNDINFO копирует метаданные без проигрывания: кадры, флаги,
границы, повторы, огибающие. Повреждение не меняет назначения; каждый запрос
проверяет текущий файл целиком, без кеша/выделения памяти. Полнота стадий не заявлена.

### v0.552 — explicit styled StartSound voice output

Implemented / реализовано: [fvm_swf_sound_event_submit](../include/flashvm/swf_sound.h#L195) renders PCM/ADPCM in/out
ranges, repetitions and linear mono/stereo envelopes before one guarded output
callback. Fixed-clock 44100 Hz positions convert without integer overflow;
explicit zero loops produce no voice. Source/output/envelope storage share a
checked temporary budget. Successful voices bind a dedicated channel resource;
failed preparation/output cannot commit binding. SyncStop/no-multiple currently
apply to that dedicated channel only. The C89 exporter has explicit --event mode.

Validation: minimal full suite 1147 passed plus one existing named Unix endpoint
skip (1148 total). Five focused checks passed in the native static ALSA null-PCM
profile, five in JIT profile and five under ASAN/UBSAN (external SDK uninstrumented,
LSAN disabled). SWF1–8 requested interpreter/JIT, gain/loop/range samples, 11025 Hz
control positions, zero loops, OOM boundaries, failed native write/stop, reentry,
GC barriers and callback reload are covered. The real tutorial exports expected
styled bytes and rejects bad styles before file creation. Twelve raw PCM/ADPCM
FFmpeg oracles remain byte-exact; source/tutorial/catalog links pass.

Явный вывод одного StartSound реализован через реальный host callback с полной
подготовкой до вывода; метаданные и данные не заимствуются через callback reload.
Автоматический MovieClip clock, несколько голосов/смешивание, streaming, остальные
кодеки, оригинальный Flash Player и foreign native acceptance ещё открыты.
No roadmap stage is closed. См. SWF_SOUND_PLAYBACK.md.

### v0.553 — synchronize every bound voice of a resource

Implemented / реализовано: StartSound no-multiple checks all active bound
same-ID voices in the context before allocation/output. A suppressed unbound
target remains reusable. SyncStop attempts every matching voice in registration
order, returns the first error after all attempts and retains only failed voices
as active. Other IDs, unbound host output and other contexts are preserved.
A single native barrier keeps registrations stable across callback reload and
rejects nested audio mutation/GC. Ordinary starts use separate inactive channels
for overlapping instances; source binding remains until close.

Validation: minimal full suite 1149 passed and one existing Unix-endpoint skip
(1150 total). Six focused checks passed in native static ALSA null output,
ASAN/UBSAN and JIT profiles (external SDK uninstrumented, LSAN disabled). Tests
cover overlap, suppression without binding, first-error/retry, independent IDs/
contexts, reload before a later matching stop, callback barriers and allocation-
free synchronization. The new fully annotated C89 swf_polyphony tutorial writes
three real four-byte PCM files and reports expected write/stop/active counts;
its no-argument/identical-path gates create no files. Both actual exporter
scripts and all twelve raw PCM/ADPCM FFmpeg oracle cases pass. Catalog now has
91 documented examples; source/anchor/line-comment checks pass.

Глобальная синхронизация относится к связанным StartSound voices текущего context;
смешивание PCM и автоматический MovieClip clock ещё не реализованы. Стриминг,
прочие кодеки, original-player equivalence и native foreign-platform acceptance
остаются открытыми. No roadmap stage is closed.

### v0.554 — prepared incremental sound voice snapshots

Implemented / реализовано: four C89 snapshot APIs capture one decoded source
interval/envelope, read bounded styled S16 chunks, inspect progress and explicitly
close native storage. Snapshots contain no VM/managed references and survive
GC/reload/context/runtime destruction. Read/info/close allocate nothing; play
counts do not expand source storage. Shared style arithmetic preserves full-render
output. The existing exporter adds --stream-event and explicit native cleanup.

Validation: recovered the exact v0.553 mirror after workspace cleanup and rebuilt
from source. Minimal full suite 1152 passed plus one existing named Unix endpoint
skip (1153 total). Six focused checks passed in JIT profile and six ASAN/UBSAN
(LSAN disabled). Five chunk partitions match full rendering for SWF1–8 U8/S16 and
all ADPCM widths, including block transitions. Allocation-denied reads drain
65535 plays after VM destruction with six source-PCM bytes. OOM publication,
fixed-clock cropped ranges, EOF/empty/zero plays, malformed controls/points, C89
calls, copied geometry and unchanged state on argument failure are covered.
Actual chunked tutorial output equals complete styled output across 257 repeats;
stop/zero-play/file failure gates behave as documented. All twelve FFmpeg raw
PCM/ADPCM oracles and source/tutorial/catalog links pass (91 examples).

Подготовленный голос читается без повторных аллокаций/разбора SWF; полный source
всё ещё должен поместиться в native budget. Snapshot не исполняет stop/no-multiple
и не является SoundStreamBlock decoder. Автоматический MovieClip clock, mixer,
прочие кодеки и foreign native acceptance остаются открытыми. No stage is closed.

### v0.555 — allocation-free native S16 block mixing

Implemented / реализовано: [fvm_audio_mix_s16](../include/flashvm/multimedia.h#L179) validates every input before output,
sums equal-rate/channel interleaved S16 exactly in a bounded signed-long
accumulator and saturates once. Short/exhausted inputs become silence; a caller
chooses output duration. No allocation, context, device, callbacks, resampling or
implicit clock is involved. Exact-start in-place and unaligned source byte views
are supported. The new swf_mix C89 tutorial reads two independent prepared voices
in small blocks and writes one actual mixed FILE output. Multimedia examples now
have an alphabetic mixing subgroup containing mix and polyphony tutorials.

Validation: full minimal suite 1156 passed plus one existing named Unix endpoint
skip (1157 total). Six focused checks passed in Release, JIT and ASAN/UBSAN profiles
(LSAN disabled). C89 cases cover final-only clipping, input-order cancellation,
stereo, empty/short tails, zero-input silence, byte/capacity overflow, unchanged
output on malformed later inputs, exact-start aliasing, unaligned bytes and all
1024 inputs. Allocation denial confirms no mixer allocation. The actual example
passes in all three profiles, creates the exact six-frame mixed file and handles
native output failure. An independent installed FFmpeg amix oracle is byte-exact;
all twelve raw PCM/ADPCM oracles and chunked exporter checks still pass. A
source-link sorting tie between uppercase macros and lowercase functions is fixed
with a deterministic secondary key; a six-hash-seed idempotence regression test
passes and demonstrably rejects the previous ordering. Catalog
has 92 entries; source/anchor and line-comment/API checks pass.

Mixing реализован как явный caller-driven block helper. Он не меняет snapshot
positions/bindings и не включает автоматический MovieClip scheduler. Разные
частоты/layouts требуют отдельной конверсии; прочие кодеки и foreign native
platform acceptance остаются открытыми. No roadmap stage is closed.

### v0.556 — native StopSounds and observable tutorial execution modes

Implemented / реализовано: StopSounds now emits a fixed semantic helper call
through [fvm_jit_stop_sounds](../src/jit/effects.cpp#L9) and the same [fvm_audio_stop_all](../include/flashvm/multimedia.h#L120) service used by the
interpreter. The action consumes no operands, preserves lower stack values and
attempts every active context output in registration order, returning the first
failure. Successful channels become inactive; failures remain retryable. The
shared native barrier keeps registry/GC/lifecycle behavior identical. No new
public ABI is introduced. See [JIT_SOUND.md](JIT_SOUND.md).

The line-commented C89 swf_mix tutorial now stops its actual FILE through a
normal AVM1 function, with optional --interpreter/--jit selection and observed
native-entry counters. It rejects invalid/unavailable modes before VM or file
creation. Compiler availability is queried independently of initial build policy;
an INTERPRETER profile does not necessarily disable the explicit compiler API.
RU/EN contracts, source links, API index, catalog and compatibility inventory
are updated.

Validation: full Linux minimal and automatic-JIT suites each pass 1158 checks
plus one existing speech SSIP Unix-endpoint skip (1159 total). Both final full
runs pass after generated-ELF permission repair; the first JIT run had one
permission-denied BAD_COMMAND, whose focused retry passed before the final run.
Eight focused ASAN/UBSAN checks pass with LeakSanitizer disabled. New cases cover
host/SWF1–8 execution in all three modes, actual native entries, ordered multiple
errors, retries, context isolation, callback GC/lifecycle barriers, script
exception unwind, source-budget gating before/after delivery, and allocation
failure restoration. Direct stopping succeeds with allocation denied. The actual
C89 mixed FILE tutorial passes both explicit modes in minimal, JIT and sanitizer
builds, plus invalid-mode/no-argument/file-failure cleanup; PCM is byte-exact
against installed FFmpeg amix. Documentation/source/comment checks pass; the
catalog remains at 92 examples.

StopSounds no longer forces whole-body fallback, but other unsupported records
still can. This does not schedule MovieClip sound controls, stop independent
unregistered snapshots, add codecs or certify physical/foreign-OS playback.
Автоматический audio timeline, полная семантика SWF/AS, оставшиеся JIT/platform
проверки и все девять этапов остаются открытыми. No roadmap stage is closed.

### v0.557 — native ToggleQuality with shared stage policy

Implemented / реализовано: ToggleQuality lowers through [fvm_jit_toggle_quality](../src/jit/display.cpp#L9)
to the existing allocation-free [fvm_stage_toggle_quality](../include/flashvm/stage.h#L82) service. It preserves
stack operands, context isolation and the remembered BEST/reset policy. Normal
source checkpoints still gate delivery and later failures do not roll back the
scalar transition. Unknown-record rejection and independent nested fallback
fixtures now use unreachable byte 0x16, absent from the bounded opcode catalog;
this byte is not introduced as a supported Flash instruction. RU/EN contracts
and the compatibility inventory distinguish current behavior from old fallback
checkpoint notes. See [STAGE_QUALITY.md](STAGE_QUALITY.md).

Validation: 14 focused checks pass in each Linux minimal, automatic-JIT and
ASAN/UBSAN build (LeakSanitizer disabled). Host/SWF1–8 three-mode cases cover
actual native entries, all starting qualities across repeated toggles, remembered
BEST/reset, context isolation, skipped branches, lower operands and source-budget
ordering. Allocation-denied helper calls and lifecycle rejection preserve the
correct scalar state. Existing C89 stage checks observe native entries; unknown
record, nested With/Try, nested-function and frame/mode fallback fixtures pass.
A combined ToggleQuality/StopSounds body delivers actual registered output
callbacks while preserving its lower operand. The real mixed FILE tutorial again
passes both explicit modes in all three builds, including error cleanup and the
independent installed FFmpeg amix oracle. Full-suite evidence remains the separate
v0.556 run above; this checkpoint validates the affected paths, not a new full
renderer/foreign-platform acceptance. Catalog/source/comment checks pass with
92 examples.

No new renderer sampling grid, bitmap downsampling or foreign-platform run is
claimed. Полнота SWF/AS, звуковой MovieClip timeline, оставшаяся JIT семантика,
GC/debugger/concurrency acceptance и все девять этапов остаются открытыми.

### v0.558 — root streaming PCM segments and frame-addressed blocks

Implemented / реализовано: the new C89 swf_stream_sound API inspects root
SoundStreamHead/Head2 segments and SoundStreamBlock records in canonical FWS/CWS.
It preserves actual movie frames, source/advisory playback geometry, signed MP3
latency and explicit empty blocks. PCM lengths are inferred from actual payload
bytes, independently of average samples. Range reads allocate nothing and use
the same native-S16 decoder as DefineSound. Full relevant root validation precedes
publication, including malformed later controls, block ordering, per-frame
uniqueness, ShowFrame/End and PCM alignment. Compressed stream bytes remain opaque.
See [SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md).

The annotated C89 swf_stream tutorial exports variable stereo blocks through
real stdio callbacks using a one-frame caller buffer. It shows a frame gap,
explicit empty block and differing playback advice without creating hidden
silence or clock state. Its actual output/error-cleanup harness is registered
in native CTest and omitted for cross builds. Documentation/source links,
API index, compatibility inventory and the alphabetic 93-example catalog are
updated. No new external SDK dependency is introduced.

Validation: recovered the exact v0.557 mirror after workspace maintenance.
The full Linux minimal-JIT suite passes 1166 checks plus one existing speech
SSIP Unix-endpoint skip (1167 total). Four new API/C89/allocation/bounds tests
cover SWF1–8 header subsets, PCM widths/layouts, variable/empty blocks, header
changes, gaps, opaque codecs/latency, late malformed records, every truncated
canonical span, extended lengths, overflow/capacity and failed-load preservation.
All five APIs succeed with allocation denied and reject terminal GC phases.
Fourteen focused checks pass in Release minimal and ASAN/UBSAN (LeakSanitizer
disabled), including previous PCM/ADPCM/voice/mixer paths after decoder factoring.
The actual tutorial passes in all three builds, with byte-exact independent
installed FFmpeg raw PCM conversion and native file failure cleanup. Eight
existing FFmpeg ADPCM comparisons and actual raw/styled/chunked exporters also
pass after shared-decoder factoring. Source/comment/
API/link checks pass, including 93 catalog entries and local Markdown anchors.

This is bounded loaded-file streaming PCM inspection/output plumbing, not
progressive loading, compressed stream decoding, nested sprite/MovieClip clock
integration, automatic seek/gap synchronization or native sound-card acceptance.
Полнота SWF/AS, оставшиеся JIT/GC/отладка/потоки и реальные foreign-platform
запуски остаются открытыми. No roadmap stage is closed.

### v0.559 — independent indexed streaming PCM snapshots

Implemented / реализовано: optional C89 native PCM snapshots validate the entire
root stream, copy the selected segment's original wire bytes and build an exact
block index in two linear passes. Subsequent metadata lookup is constant-time;
bounded decoding visits requested sample values only. No context/runtime pointer
or managed root is retained. GC, successful source reload and original VM teardown
do not invalidate the snapshot. Queries/reads/close allocate nothing. Preparation
limits payload plus index bytes using the configured/default SWF budget, with
explicit per-handle accounting and excluded wrapper/allocator overhead. Existing
allocation-free live APIs remain available. Full contracts in
[SWF_STREAM_SOUND.md](SWF_STREAM_SOUND.md).

The annotated swf_stream tutorial adds --prepared: it destroys both source owners
and uses a new unloaded VM only for real file-output callbacks. The host harness
compares both modes' stdout and native PCM bytes and exercises actual file-error
cleanup. API indexes, compatibility inventory and the 93-example catalog retain
source/document links and lifetime/unsupported-codec limits.

Validation: full Linux Release minimal-JIT CTest passes 1168 tests with the existing
speech SSIP endpoint check skipped (1169 total). Five focused ASAN/UBSAN checks
pass with LeakSanitizer disabled: snapshot lifecycle/geometry, native allocation
failures/budget boundary, C89 FWS/CWS ABI and the actual tutorial/smoke checks.
SWF3–8 PCM width/channel/endian combinations match live range decoding; tests also
cover empty blocks/segments, late malformed controls, missing ordinals, invalid
ranges and byte-for-byte owned payloads. Every preparation allocation is denied
in turn; all prepared queries/read/close succeed with allocation denied after
VM destruction. The installed FFmpeg raw-U8 conversion oracle matches both tutorial
modes. Source-link determinism, source-line bounds, catalog completeness and
per-line tutorial comments pass. No foreign-platform or hardware run is claimed.

Это развитие этапа 4 и проверок времени жизни этапа 7. Compressed stream codecs,
MovieClip audio clocks, resampling and full SWF/platform conformance remain open.
Ни один из девяти этапов этим checkpoint не закрывается.

### v0.560 — Microsoft x64 call-plan encoder

Implemented / реализовано: a separate offline Windows x64 target shares decoded
call-plan lowering and checked rel32 relocations. Its fixed frame preserves r12,
passes state/operand in RCX/EDX and reserves 32 bytes of mandatory shadow space.
It does not reuse the incompatible System V register contract or select Windows
runtime execution before memory/unwind publication is available.

Validation: Linux x86-64 GCC executes the emitted bytes with real ms_abi helpers.
Checks cover full-width addresses, unsigned high operands, volatile-register
clobbers, entry alignment, writes to all four home slots, conditional/backward
branches, error exits and a forward jump over 1 MiB. Invalid branch targets leave
output unchanged. Existing five offline architecture encoder fixtures also pass.
This is actual instruction/ABI execution on Linux, not Windows OS/SEH acceptance.
Documentation and example guide identify that boundary. Stages 8/9 remain open.

### v0.561 — Windows x64 W^X publication and unwind registration

Implemented / реализовано: ordinary Windows x64 builds select the new Microsoft
ABI backend and report windows-x64. The Windows code adapter validates the fixed
frame, reserves/commits RW storage, copies code and DWORD-aligned native unwind
records, seals RX, flushes instructions and registers one RUNTIME_FUNCTION before
publishing output. UNWIND_INFO covers the saved r12 and 32-byte shadow area;
release unregisters before VirtualFree. Failed publication cleans up without
changing outputs. The private release cookie is distinct from public code size.
ARM64EC and other unimplemented Windows ABIs remain excluded. Nested mappings each
register their own frame; original code/source lifetime and GC contracts remain.

Validation: full Linux Release minimal-JIT suite passes 1171 checks with the
existing speech SSIP endpoint test skipped (1172 total). Three focused ASAN/UBSAN
checks pass, with LeakSanitizer disabled: real Linux Microsoft-ABI code execution,
actual Windows adapter against controlled SDK functions and the previous five
foreign architecture encoder fixtures. ABI checks explicitly preserve r12 on
normal/error exits. The SDK fixture checks publication order, all four metadata
alignment cases with actual encoder output, exact unwind bytes/RVAs, failures
at allocation/protection/cache/registration, unchanged outputs and unregister
rejection safety. Production Windows C code compiles as strict C89 with controlled
SDK declarations; backend Windows selection also compiles in C++98. These are not
real Windows SDK/link/runtime evidence.

A separate native Windows-only RtlLookupFunctionEntry/RtlVirtualUnwind fixture
checks table registration/removal and synthetic stack recovery at offsets
0/4/6/10/13, including partially executed prologues. Its test body does not run
on Linux; the Linux suite does not certify native Windows unwinding. Guides,
source links, API indexes, compatibility inventory and the existing JIT example
catalog entry describe both the new behavior and this outstanding acceptance.
Stages 8/9 and the other roadmap stages remain open. / Нативная приёмка Windows,
macOS/Android и полнота SWF/AS ещё не завершены.

### v0.562 — correct Windows ABI availability

Fixed / исправлено: the width switch added before v0.561 did not actually include
WINDOWS_X64, so the public availability gate would return false on that target.
The backend now explicitly reports its eight-byte LLP64 pointer width. This
corrects the earlier claim of usable Windows activation; native Windows execution
has still not been performed. Regression coverage checks all target widths and
compiles the actual selector with Windows macros, checking both the selected
name and the linked production width needed by availability. The existing
Microsoft-ABI instruction and SDK publication fixtures remain part of focused
validation. Stages 8/9 remain open.

### v0.563 — Darwin x64 linked-frame encoder

Implemented / реализовано: separate offline macOS Intel integer-call lowering,
with explicit eight-byte pointer width, linked RBP parent frame, preserved r12
invocation, aligned C helpers and shared rel32 branches. No Swift/variadic ABI,
DWARF/compact-unwind registration or native macOS activation is claimed.

Validation: four focused Release checks pass: actual generated Darwin integer
calls on Linux x64, all target widths, production Windows selector macros and
existing offline architecture fixtures. The new execution check covers argument
clobbers, stack alignment, r12 preservation, frame-chain/return addresses,
conditional/backward flow, errors and a forward span above 1 MiB. Documentation,
source links and the existing JIT tutorial catalog entry distinguish this from
Apple SDK/macOS/Apple Silicon acceptance. Stages 8/9 remain open.

### v0.564 — classic macOS Intel code publication and honest OS acceptance

Implemented / реализовано: desktop macOS x64 selects the Darwin linked-frame
encoder, with explicit process-ISA/LP64 width gating. A separate ports/mac code
adapter rounds pages with overflow checks, creates private anonymous RW mappings,
seals RX, synchronizes instruction cache and publishes only on success. Reported
allocation/protection failures preserve outputs and clean acquired mappings.
Classic unsigned-code signing preparation is explicit in the JIT tutorial/plist;
the library does not change host policy or signatures. Apple Silicon, MAP_JIT,
shared arenas/write callbacks and native signing/Rosetta acceptance remain open.

The C89 tutorial now explicitly selects MANUAL: its unbound first call really
interprets even in a JIT-default profile, and native-entry counters prove the
later attached native invocation. It reports the compiled backend separately
from actual execution, keeps ordinary error handling and explains every source
line. Source/ABI documentation and the existing alphabetical catalog entry are
updated. OS-only macOS/Windows unwind tests now return explicit CTest skip status
on another host rather than counting an empty test body as foreign OS execution.

Validation: recovered exact v0.561 from the mirror after workspace cleanup.
The full Linux Release minimal-JIT suite passes 1176 checks with three skips
(macOS native, Windows OS unwind and the existing speech SSIP endpoint), 1179
total. Seven focused ASAN/UBSAN checks pass with LeakSanitizer disabled, covering
real Darwin-framed instruction execution, actual adapter/SDK failure protocol,
production selector/width checks, prior offline encoders and a real Linux
mmap/mprotect AVM1 pipeline. That pipeline runs host/SWF4–8 collecting conversion
callbacks, exceptions/recovery, active-code destruction rejection and activation/
root cleanup. The final manual-mode tutorial separately passes Release and
ASAN/UBSAN with exact backend/interpreter/native output checked. Controlled
Darwin headers verify strict C89 adapter compilation, C++98 selection and exclusion
of other Apple targets/arm64; the optional entitlement plist parses correctly.
Source-link determinism/bounds, 93-entry catalog and annotated tutorial checks
pass. None of these checks is a real Apple SDK/native macOS run. All roadmap
stages remain open; native Windows/macOS/Android and full SWF conformance are
still outstanding.
### v0.566 — preserve documentation HTML anchors

Source linking now protects raw HTML tags/comments, including multiline quoted
attributes, while linking prose inside elements. Six-seed/idempotence regressions
cover anchors, quoted greater-than signs, comments and fenced HTML. The repository
source-link check passes. Исправлена инфраструктура навигации документации этапа
9; это не завершение этапа и не новая проверка чужих платформ.
### v0.567 — unique documentation viewer heading anchors

Implemented and tested on Python 3: generated heading suffixes skip IDs already
used by earlier headings, including literal suffixed names. Independent document
renders restart their ID state. The viewer HTTP/render suite passes six tests.
Ручные HTML-якоря сохраняются; их уникальность остаётся обязанностью автора.
Python 2.7.9 and foreign native OS acceptance were not rerun here. Stage 9 and
all other roadmap stages remain open.
### v0.568 — offline Darwin ARM64 linked-frame encoding

Implemented / реализовано: separate private Darwin ARM64 target with a 32-byte
aligned linked X29/LR frame, preserved X19/X20, untouched X18 and shared fixed
integer helper calls/checked AArch64 relocation. Pointer width is explicitly eight
bytes. Host selection deliberately remains disabled on Apple Silicon: no MAP_JIT,
arm64e pointer authentication, signing entitlement or native OS run is claimed.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md).

Validation: fresh synthetic fixtures execute under Unicorn for six offline targets,
including Darwin ARM64 normal/error exits, forward/backward/far branches, high
helper/invocation pointers, unsigned operands, frame-record chain, X18/X19/X20/X29
preservation and stack restoration. Invalid branch targets preserve output.
Full Linux Release minimal-JIT CTest: 1176 passed, three explicit skips out of
1179 (macOS native, Windows unwind, speech SSIP endpoint). Two focused encoder/
width checks also pass under ASAN/UBSAN with LeakSanitizer disabled. The viewer's
six Python 3 tests and source-link HTML/determinism checks pass separately.
Это развитие этапов 8/9, а не нативная Apple-приёмка. Все этапы остаются открытыми.
### v0.569 — opt-in macOS ARM64 callback-protected code arena

Implemented / реализовано: a private C89 boundary and C++98 macOS 11.4+ port use
one 64-MiB MAP_JIT region, reusable aligned slots, external metadata and a pthread
mutex. The statically allowlisted system callback copies instructions; cache
synchronization and output publication follow restoration of executable thread
protection. Release coalesces inactive slots without unmapping the shared region.
Opt-in defaults OFF. Desktop/LP64/deployment checks exclude arm64e and iOS; the
native backend name is macos-arm64 only when selected. Host signing/startup policy
and pool/process-memory limits are documented with native build/sign commands.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md).

Validation: full Linux Release minimal-JIT CTest passes 1179 checks with three
explicit skips (1182 total). Four focused ASAN/UBSAN checks pass with LeakSanitizer
disabled. Actual production arena/selector code is exercised against controlled
SDK calls, including metadata/mapping/callback failures, output preservation,
full-pool exhaustion, split/coalesce/reuse, cache order and four pthread workers
with 800 allocations/releases. Ten preprocessor policy combinations pass.
These are not Apple SDK/code-signing/native ARM64 execution results. Нативная
Apple-приёмка, остальные платформы и полнота VM по-прежнему необходимы; ни один
из девяти этапов этим изменением не закрыт.
### v0.570 — explicit native multi-VM and ARM64 frame acceptance

The shared native acceptance scenario verifies simultaneous code owners, two
independent runtimes, actual native-entry counters, survivor calls after owner
teardown, source retention and replacement-code execution. It passes Release and
ASAN/UBSAN on Linux (LeakSanitizer disabled). The macOS-specific wrapper reuses
that contract and verifies its backend name. A new Apple Silicon-only acceptance
fixture checks linked frames, preserved registers, error/branch exits and live
slot reuse through actual published instructions when run on a signed native host.

The two macOS acceptance tests explicitly skip on this Linux host. The ARM64
fixture's guarded C++98 body was syntax-checked with controlled platform macros;
no Apple SDK, Apple assembler, code-signing or native ARM64 run is claimed.
See [JIT_MACOS_ARM64.md](JIT_MACOS_ARM64.md). Это расширение проверок этапов 8/9;
все этапы и нативная приёмка остаются открытыми.
### v0.571 — strict two-VM JIT tutorial and survivor execution

The annotated C89 jit_instances example now accepts --both-jit, requires actual
native entries for both VM owners, destroys the first VM and invokes the survivor
again. Default interpreter/JIT comparison still allows ordinary fallback. Unknown
arguments are rejected before resource acquisition and partially destroyed owners
are nulled for cleanup. Its README/API table and alphabetic catalog explain the
modes, ownership, signing prerequisites and native-evidence limits.

The registered host harness runs actual default/strict/invalid-option processes,
checks counters rather than backend labels and does not skip a failure after the
first successful native VM. Release and ASAN/UBSAN tutorial runs pass on Linux,
with LeakSanitizer disabled. Нативные foreign-OS проверки и полнота всех девяти
этапов остаются открытыми.
Final v0.571 validation: full Linux minimal-JIT Release CTest reports 1181 passed
and four explicit skips (1185 total). The native ARM64/macOS and Windows unwind
skips remain foreign-OS acceptance gaps; the speech SSIP endpoint is also skipped.
Both actual tutorial modes and invalid CLI pass in Release and ASAN/UBSAN.
Source-link, debugger tutorial and strict C89/C++98 port checks pass separately.
### v0.576 — detached encoded sound streams and MP3 prefixes

Encoded snapshots now preserve compressed/opaque payloads after source-VM teardown.
Live/indexed MP3 prefix views expose declared UI16 sample frames and signed SI16
seek independently of header latency, with atomic failure and no inspection
allocations. PCM decoders still reject compressed formats. Annotated C89 tutorial,
C89 ABI checks, prefix boundaries, lifecycle and OOM tests accompany the change.
See [SWF_STREAM_MP3.md](SWF_STREAM_MP3.md) and the bounded stage summary
[ROADMAP_STATUS.md](ROADMAP_STATUS.md). No MPEG decoder, audio clock, original-player
or foreign native acceptance is claimed; all stages remain open.

Validation v0.576: the complete current Linux C89/C++98 build and CTest run
passes 1204 checks with four explicit skips (1208 registered). Three skips require
Windows/macOS native runtimes and one requires the speech SSIP endpoint. New
MP3/live/snapshot/OOM/strict-C89 tests and the actual --demo tutorial pass; source
links and the existing multimedia tutorial contract pass. No sanitizer or foreign
OS run is claimed for this checkpoint.
## v0.577: desktop frontend / Десктопный запуск

Добавлен необязательный SDL2 host в [frontend](../frontend/README.ru.md):
точки входа Linux/Windows/macOS, SWF через argv, JIT/interpreter, качество,
FPS/проценты скорости, playlist и справка. Контракты и ограничения:
[руководство](DESKTOP_FRONTEND.ru.md) / [English](DESKTOP_FRONTEND.md).
Размер и начало stage читаются через новый API; viewport не изменяет
ActionScript-матрицы. Это развитие стадий 3/4/8/9, не их завершение.
Нативная проверка Windows/macOS/Android, полноценный input и автоматическая
синхронизация звука/видео остаются открыты. Результаты Linux приведены в
[сводке](ROADMAP_STATUS.md).
## v0.578 — incremental event audio / порционное смешивание событий

Независимый StartSound-микшер хранит до 64 голосов, применяет stop/no-multiple
по ID, читает циклы/огибающие порциями и насыщает только полную сумму.
Подготовленные PCM/ADPCM голоса переживают исходную VM; read не выделяет память.
[Контракты EN](SWF_SOUND_MIXER.md) / [RU](SWF_SOUND_MIXER.ru.md).
Это развитие стадий 3/4/7: автоматический timeline/device clock, разные
частоты/каналы, compressed streams и нативная приёмка остальных ОС ещё открыты.
Все девять этапов остаются незавершёнными. Результаты текущих прогонов:
[ROADMAP_STATUS.md](ROADMAP_STATUS.md).
## v0.579 — root timeline sound notifications

Root DefineSound/StartSound import and synchronous host callback now deliver
actual frame-entry events before DoAction. Pause/goto/loop routing, source
identity, GC/graph transport, OOM and exception/reentry guards are covered.
[English contracts](MOVIECLIP_SOUND.md) / [RU](MOVIECLIP_SOUND.ru.md).
Sprite sound, streams, resampling, device clocks and foreign native acceptance
remain open; no roadmap stage is closed by this change.
## v0.580 — explicit rational output conversion

Configured StartSound mixing now accepts different source rates/channels into
one output clock, including 48000 Hz stereo. Integer phase preserves block/loop
duration; channel mapping, linear interpolation and rounding are specified.
[EN](SWF_SOUND_CONVERSION.md) / [RU](SWF_SOUND_CONVERSION.ru.md). Legacy strict
creation/info ABI is unchanged. Source-time envelopes, ADPCM, buffered EOF,
stop/no-multiple, teardown and actual timeline/JIT integration are exercised.
No band-limited filter, device clock, sprite sound or foreign native acceptance
is supplied; all roadmap stages remain open.

## v0.581 — replaceable playback FIFO and dequeue clock

Explicit one-block pumping connects the converted mixer to a copied native queue
ABI and optional real SDL2 playback adapter. Rejected writes retain exact PCM;
clock observation measures software FIFO consumption, not DAC position. Stop,
partial backend failure, source teardown and interpreter/JIT delivery are covered.
[EN](SWF_SOUND_OUTPUT.md) / [RU](SWF_SOUND_OUTPUT.ru.md).
Automatic desktop A/V scheduling, latency/underrun policy, compressed streams,
sprite sound and native foreign-OS/device acceptance remain open. No stage closes.

## v0.582 — player test packages and host input/audio

Linux x64/Windows x64 player and Android ARM64 SDLActivity test APK, two ready SWF8
movies, pinned HostInput snapshots and real root event audio through SDL2.
Linux X11 input/pixel and disk-PCM evidence is distinct from cross builds.
[EN](PLAYER_TEST_BUILDS.md) / [RU](PLAYER_TEST_BUILDS.ru.md).
Full Flash input/broadcaster/button API, drift-corrected A/V clocks and actual
foreign-platform device/endurance acceptance remain open; no stage is closed.

## v0.583 — independent native audio worker and prepared StopSounds

Move player PCM production off the render thread, size buffering from the obtained
SDL quantum and serialize native producer operations. Add context-owned stop
bindings for prepared output and a third runnable SWF. Native worker pause/resume,
350 ms main-thread stalls and enlarged-quantum policy have Linux SDL tests.
Android crackling remains pending listening acceptance on the reporting device.
[EN](AUDIO_STOP_BINDINGS.md) / [RU](AUDIO_STOP_BINDINGS.ru.md). No stage closes.

## v0.584 — Android PCM evidence and explicit export

Opt-in RAM capture of accepted SDL-bound PCM, timestamped operation report and
private Android ZIP sharing distinguish source/host corruption from native output.
[EN](PLAYER_AUDIO_DIAGNOSTICS.md) / [RU](PLAYER_AUDIO_DIAGNOSTICS.ru.md).
The reported Android crackling is not declared fixed; phone evidence remains needed.
No roadmap stage closes.

## v0.585 — Android AudioTrack workaround

User device traces show AAudio draining twenty seconds of submitted PCM in
825–1035 ms. Select SDL's blocking android/AudioTrack driver through the app
manifest. Native VM/player PCM code and upstream SDL are unchanged. Diagnosis,
package validation and phone recheck: [EN](PLAYER_AUDIO_DIAGNOSTICS.md) /
[RU](PLAYER_AUDIO_DIAGNOSTICS.ru.md). No roadmap stage closes.

## v0.586 — expose real SDL callback quantum

Allow sample-count negotiation while preserving exact PCM input. The second
Android trace reveals underfilled AudioTrack consumption; enlarge reserve from
the negotiated device block and report software starvation edges. Real SDL SDK
acquisition regression and fresh ARM64 APK build; phone confirmation pending.
[EN](PLAYER_AUDIO_DIAGNOSTICS.md) / [RU](PLAYER_AUDIO_DIAGNOSTICS.ru.md).
No stage closes.

## v0.587 — opt-in stop release

Bound stop-by-resource endings and context queue stops with explicit host release
policies. Existing immediate APIs remain available and default. [EN](PLAYER_AUDIO_RELEASE.md) /
[RU](PLAYER_AUDIO_RELEASE.ru.md). Source waveform discontinuities are localized;
physical phone listening and generic backend consumer races remain limitations.
No roadmap stage closes.

## v0.588 phone confirmation / Подтверждение на телефоне

The user reports all three sound tests are now audibly correct on Samsung
SM-S931B/Android16 in interpreter/JIT. The latest six-run archive contains the
corrected ADPCM waveform: maximum adjacent output sample step in each 880 Hz
burst is 688 rather than the previous 1902. No software-starvation markers,
truncation or dropped diagnostic events appear. This is bounded acceptance of
these test movies, not general codec/device/endurance certification.
The archive's device.txt still says 0.587 because the Android menu/export label
was hard-coded; v0.589 reads the packaged version dynamically instead.

Пользователь подтвердил отсутствие щелчков в трёх звуковых тестах обоих режимов.
Это приёмка конкретных SWF на конкретном телефоне; она не закрывает ни одну
стадию. Старый номер в device.txt был ошибкой подписи отчёта, не основанием
выдавать его за повторный прогон старого звука.

## v0.589 keyboard polling / Опрос клавиатуры

Native per-context snapshot ABI, explicit transactional Key polling installation,
SDL virtual-key/English-ASCII translation and focus/background reset. Test 02 now
calls Key.isDown for arrows/Space and Key.getCode for its indicator. The C89
[example](../examples/embedding/keyboard_polling/README.md) demonstrates simultaneous
keys and reset. [EN contracts](KEYBOARD.md) / [RU](KEYBOARD.ru.md).
Listeners, clip/button key events, security origins, IME/text composition and
full reference/platform keyboard acceptance remain open. All nine stages remain
open; this advances input support in stages 3/5 and accompanies GC/JIT/platform
verification rather than claiming completion of the plan.

## v0.590 Key listeners / Слушатели клавиатуры

Implemented explicit add/remove/dispatch APIs, strong registration roots, rooted
recipient snapshots, optional inherited/getter/script/native method dispatch and
ordered SDL transition buffering. Added Key.addListener/removeListener and a
read-only `_listeners` Array snapshot. Repeated SWF 02 loops keep one observer;
short taps reach both handlers before a movie tick.
[EN contracts](KEYBOARD_LISTENERS.md) / [RU](KEYBOARD_LISTENERS.ru.md),
[C89 tutorial](../examples/embedding/keyboard_listeners/README.md).

Реализованы регистрация/удаление/рассылка, GC-корни и снимок получателей;
изменения подписок действуют на следующее событие. Ошибки настоящих обработчиков
распространяются без отката уже выполненных действий. Это продвижение ввода,
GC и JIT, а не завершение стадий. Полные clip/button key events, security/IME,
точное поведение мутаций/идентичности Array оригинального Flash и аппаратная
приёмка платформ остаются открытыми. Все девять стадий открыты.

## v0.593 — synchronous MovieClip focus transitions

Selection.setFocus now notifies the old/new MovieClip after publishing focus,
with rooted endpoint snapshots, inherited/getter dispatch, nested-change
preservation and committed error semantics. Native host focus setters remain
silent. The C89 tutorial and SWF6–8 interpreter/manual/automatic-JIT fixtures
exercise notification delivery. [EN](SELECTION.md#focus-notifications) /
[RU](SELECTION.ru.md#уведомления-фокуса). Это развитие стадий 3/5/7/8;
полная совместимость и нативная платформенная приёмка остаются открытыми.

## v0.594 — context-owned Selection observers

Explicit addListener/removeListener and read-only _listeners inspection snapshots
extend the SWF6–8 MovieClip Selection namespace. Rooted recipients are prepared
before focus publication and notified after clip callbacks with old/new objects.
Mutation affects later transitions; handler errors preserve committed effects.
[EN](SELECTION.md#selection-listeners) / [RU](SELECTION.ru.md#слушатели-selection).
Это развитие стадий 3/5/7/8; TextField/Button, автоматический выбор, точная
совместимость broadcaster-массива и нативная приёмка ОС остаются открытыми.

## v0.595 — explicit primary-pointer Mouse listeners

Added C89 Mouse registration and down/move/up delivery, SWF6–8 namespace and
independent inspection snapshots. Host-supplied primary touch/stylus/mouse
coordinates update drag state before rooted receiver callbacks. Mutation, OOM,
GC, recursion guards and real AVM1/JIT exception paths are covered.
[EN](MOUSE.md) / [RU](MOUSE.ru.md). Это продвижение стадий 3/5/7/8;
полная сцена, курсор/колесо, native-device и эталонная приёмка остаются открытыми.

## v0.596 — player primary contact and shared input ordering

SDL finger down/move/up now maps one primary contact to standard Mouse events,
without generated mouse duplicates. Supported keys and pointer events share a
bounded copied FIFO with event-time coordinates and authored origin restoration.
Focus/background reset cancels old batches; callback appends wait for a later pump.
[EN](PLAYER_POINTER.md) / [RU](PLAYER_POINTER.ru.md). Это продвижение стадий
3/5/9, не нативная приёмка Android/Windows/macOS и не завершение плана.

## v0.597 — explicit muted root sound notifications

The player --mute route now acknowledges validated root StartSound events without
opening audio, instead of failing its timeline with an absent host callback.
Cleanup detaches userdata before release; muted events remain visible in stats.
All three delivered sound movies have real 120-frame interpreter/JIT CLI checks
with an invalid audio driver. [EN](PLAYER_POINTER.md#muted-movie-playback) /
[RU](PLAYER_POINTER.ru.md#ролики-без-звука). Это исправление плеера стадий 4/9,
не прослушивание, новый декодер или завершение платформенной приёмки.


## v0.612 evdev snapshot recovery / Восстановление evdev

The direct Linux tutorial now cancels an old primary contact on SYN_DROPPED,
discards pending wheel/unpublished relative motion, ignores damaged input through
the next SYN_REPORT, then queries current key state and both calibrated absolute
axes where applicable. A held snapshot starts a new contact; a released snapshot
publishes the recovered position. Lost relative/wheel displacement is not guessed.
Native ioctl retries EINTR; failed queries and invalid calibration fail closed.
Sequential snapshots are not an atomic hardware transaction.

Two current Linux C89 decoder tests pass: linux_device_layout and evdev_recovery.
The recovery fixture also passes adapter ASan/UBSan (LeakSanitizer disabled in the
traced environment); that run links the ordinary VM library and does not claim
a newly instrumented whole VM. Fixtures cover ignored stale/repeated-loss records,
relative position preservation, held absolute recovery, per-query disconnects,
invalid ranges and coordinate clamping. Physical fbdev/evdev devices and other OS
acceptance remain open. All nine roadmap stages remain open.

Русский: это восстановление существующего Linux-адаптера после переполнения
очереди, без повторения потерянных нажатий/прокрутки. Проверен реальный декодер
с контролируемыми ioctl-снимками, не физическое устройство.
[Contract / Контракт](../examples/frontends/linux_fb/README.md#v0612-evdev-loss-recovery--восстановление-evdev).


## v0.613 Clutter wheel and stage cursor / Колесо и курсор Clutter

The requested fork's public Clutter/Cogl API now drives vertical discrete/smooth
wheel through inverse actor projection and the existing VM line-delta boundary.
Touch-only/active-touch, horizontal and zero-event policies remain explicit.
Cursor requests are applied to the owned stage before upload, with a cached
stage-local show/hide request and --hide-cursor startup option. The library and
excluded inferno-os client are unchanged; no additional library patch is required.

A real Linux Clutter 1.26 auxiliary SDK fixture verifies deltas, coordinates,
contact ownership and cursor properties, plus three 120-frame runs (ordinary,
hidden cursor, touch-only). The full existing fractional projection fixture on
the unpatched system library still reproduces the already documented precision
bug; it is retained as a strict patched-fork regression, not weakened or claimed
passing. Public declarations were checked in the user's fork. Fork-specific
Android/GLES/device and hardware cursor acceptance remain open. All stages remain
open; no auxiliary SDK result substitutes for native platform acceptance.

Русский: новые привязки проверены на настоящем Linux SDK; это не свежая сборка
пользовательского Android-форка и не проверка телефона. Строгая проверка дробной
3D-проекции сохранена; системная библиотека без прежнего патча её не проходит.
[API, parameters and ownership](../examples/frontends/clutter3d/README.md#v0613-wheel-and-cursor--колесо-и-курсор).


## v0.614 coherent evdev primary state / Общее удержание evdev

BTN_LEFT and BTN_TOUCH now retain independent copied native state. Mouse down/up
is delivered only when their combined OR changes, preventing duplicate presses
and premature release while the other source remains held. Recovery snapshots
populate the same bits; autorepeat and unrelated keys/buttons remain ignored.

The C89 evdev_buttons fixture checks real public Mouse listener counts for both
source orders, duplicates, autorepeat and unrelated records; evdev_recovery adds
release after a restored touch. Linux adapter ASan/UBSan uses disabled leak
detection and the ordinary VM library, not whole-VM instrumentation. This is a
single-primary host policy, not full multitouch or physical-device acceptance.
All nine stages remain open.

Русский: исправлено объединение двух нативных источников в один указатель VM;
контракты ядра/ABI не изменены. Аппаратная и межплатформенная приёмка остаётся
открытой. [Details / Подробности](../examples/frontends/linux_fb/README.md#v0614-primary-source-reconciliation--согласование-кнопок).

## v0.617 bounded broadcaster registration / Бюджет регистрации

AsBroadcaster add/remove now charge identity searches, stored-index staging and
new insertions to the shared AVM1 execution budget. Budget failure leaves the live
registration list unchanged; nested calls retain the outer budget. No complete
native callback, real-time cancellation or foreign-platform acceptance is claimed.
[EN](AS_BROADCASTER.md#registration-work-limits-v0617) /
[RU](AS_BROADCASTER.ru.md#ограничение-работы-регистрации-v0617).
Все девять этапов остаются открытыми. Проверки: [status](ROADMAP_STATUS.md).

## v0.618 input event work and cancellation / Бюджет событий и остановка

Key/Mouse/Selection registration, detached listener inspection and event delivery
share nested AVM1 work. Precharged mutation is transactional; committed input and
completed callbacks survive later errors. Ten actual OS workers exercise stops
before and between native recipients. [EN](INPUT_EVENT_BUDGET.md) /
[RU](INPUT_EVENT_BUDGET.ru.md), [verification](ROADMAP_STATUS.md).
Все девять стадий открыты; полная приёмка пункта 9 не заявляется.

## v0.619 URL functions and trusted native globals / URL-функции и GC

Adds bounded SWF5–8 escape/unescape with counted Unicode/NUL/surrogate handling,
GC-safe coercion, work limits, stable graph callbacks and a runnable C89 tutorial.
Direct global C calls retain self-replaced captures and honor trusted entry;
standard installation preserves case-folded own conflicts, including native methods.
[EN](URL_FUNCTIONS.md) / [RU](URL_FUNCTIONS.ru.md), [evidence](ROADMAP_STATUS.md).
Malformed escape recovery/codepages, full original-player and foreign-platform
acceptance remain open. Ни один из девяти этапов не закрывается.

## v0.630 raster child identity and depth / Глубины и идентичности при рисовании

Bounded local child snapshots, O(n log n) heap sorting without new instruction charges,
mutation-safe replacement deferral and effective detachment checks. Ошибки сохраняют
прежние пиксели и эффекты getters. [EN](RASTER_DEPTH_ORDER.md) /
[RU](RASTER_DEPTH_ORDER.ru.md). All nine stages remain open.


## v0.631 frame block preparation / Подготовка блоков кадра

Tick/ActionCall capture a bounded dense zero-based action list by ordinal, share
native work limits and preserve selected code through source mutation. Public native
frame calls include operand coercion; labels choose the lowest stored exact match.
[EN](FRAME_BLOCKS.md) / [RU](FRAME_BLOCKS.ru.md). Это не закрывает стадии 1–9.


## v0.632 pending initializer snapshots / Оставшаяся инициализация

Completed initializer tables contribute zero copy/entry units to later ticks;
only pending ordinals are captured under the shared work limit. Bound/owner checks,
monotonic failure progress and transferred-library reset remain explicit.
[EN](INITIALIZER_PROGRESS.md) / [RU](INITIALIZER_PROGRESS.ru.md). Все стадии открыты.


Coherent mixed stream/category observation and desktop worker integration: [EN](MIXED_SNAPSHOT.md) / [RU](MIXED_SNAPSHOT.ru.md). Source/DAC mapping and automatic A/V remain open. / Единый снимок не закрывает A/V и стадии 1–9.


Explicit inferred partial preparation and automatic desktop integration: [EN](INFERRED_ADPCM.md) / [RU](INFERRED_ADPCM.ru.md). Existing whole-only/count-authoritative APIs keep their policy. / Неоднозначные блоки по-прежнему требуют внешних длин; все стадии открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_advance` | function | [include/flashvm/flashvm.h:97](../include/flashvm/flashvm.h#L97) |
| `fvm_audio_mix_s16` | function | [include/flashvm/multimedia.h:179](../include/flashvm/multimedia.h#L179) |
| `fvm_audio_stop_all` | function | [include/flashvm/multimedia.h:120](../include/flashvm/multimedia.h#L120) |
| `fvm_call_bytes` | function | [include/flashvm/value.h:148](../include/flashvm/value.h#L148) |
| `FVM_CallScope` | class | [src/core/call_scope.hpp:9](../src/core/call_scope.hpp#L9) |
| `fvm_channel_recv` | function | [include/flashvm/channel.h:110](../include/flashvm/channel.h#L110) |
| `fvm_construct_bytes` | function | [include/flashvm/value.h:227](../include/flashvm/value.h#L227) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_function_construct` | function | [include/flashvm/function.h:85](../include/flashvm/function.h#L85) |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `fvm_jit_stop_sounds` | function | [src/jit/effects.cpp:9](../src/jit/effects.cpp#L9) |
| `fvm_jit_toggle_quality` | function | [src/jit/display.cpp:9](../src/jit/display.cpp#L9) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_toggle_quality` | function | [include/flashvm/stage.h:82](../include/flashvm/stage.h#L82) |
| `fvm_swf_sound_event_submit` | function | [include/flashvm/swf_sound.h:195](../include/flashvm/swf_sound.h#L195) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `FVM_WatchWriteScope` | class | [src/core/watch_write_scope.hpp:9](../src/core/watch_write_scope.hpp#L9) |
<!-- source-links:end -->
