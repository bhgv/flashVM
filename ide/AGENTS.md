# IDE development rules

- Application/document/broker coordination lives in Limbo/Dis. Complex visual
  composition and widget behavior may run in AS inside FlashVM; C supplies native
  extensions and rendering/OS primitives. Preserve the direct typed-channel route
  from DisVM to Flash content; AS is not a mandatory relay for every operation.
  Separate context/heap owners from parallel immutable raster jobs. Python is
  host development tooling.
- All application UI control uses typed channels, including local operations.
  Add missing channel capabilities instead of adding a direct UI access shortcut.
- Keep Dis and its required dependencies isolated under root disVM/;
  preserve upstream licenses and keep source provenance explicit. Do not import
  Inferno Draw/Tk/Prefab or crypto/Keyring. Do not mix Dis core with AVM1 core.
- Required runtime outcomes include x86-64, arm64 and riscv64 JITs and
  debugger parity with the interpreter. Keep the existing x86/i386 JIT as a
  reference/reuse baseline; no new i386 port is requested. Do not advertise an untested backend or
  interpreter fallback as native JIT execution. MIPS/SPARC/PowerPC remain outside
  the current integration scope.
- Write code for people: use consistent indentation, descriptive names and one
  logical statement per line. Expand branches and cleanup paths; split long
  conditions/expressions into readable groups. Avoid compressed one-line code.
- Put a useful comment before each function and type. Describe its purpose,
  ownership, blocking behavior and errors when relevant. Document each channel
  message/type/field, units, identifiers and ordering/response semantics.
- Explain non-obvious algorithmic decisions and invariants, not syntax already
  visible from the code. Keep Limbo source and native bridges equally readable.
- Start comments about GC roots, heap ownership transitions and finalization
  with [GC:]. Explain queue ownership, cancellation, stale handles, shutdown and
  JIT/debug safe points at the code that implements them.
- Apply readable layout/comments to handwritten tests too. Literal fixture data
  and generated/upstream code are not silently reformatted; preserve provenance
  and comment changed interfaces/adapters using the surrounding project style.
- Keep public native bridge APIs compatible with their owning component's C ABI;
  FlashVM retains its C89 public/C++98 implementation rules. Do not expose native
  struct layouts, pointers or heap addresses as a channel wire format.
- Maintain English/Russian contracts and explicit implemented/planned status.
  The architecture and acceptance documents are requirements, not runtime proof.
- Remain independently buildable/testable with explicit external tools. No hidden
  dependency on sibling source directories or mandatory deployed Python runtime.
- Prepare/test work branches and retain backup patches. The user's 2026-10-25
  instruction authorizes publication and bidirectional Inferno synchronization;
  see repository AGENTS.md. Author and committer must be bhgv.

- AS1/AS2 and Dis need bidirectional typed module adapters. Preserve separate
  heaps/owners, check signatures, retain pending-call roots and expose debugger
  boundary frames. Module invocation must not bypass channel-only UI control.

- Ship the IDE application as interpreted/JIT bytecode modules (Dis and/or SWF).
  Host Python and native compiler tools must not become the deployed IDE runtime.
  Keep SWF/Dis format unification and new container tags deferred until designed.

- Native legacy Limbo is a temporary source-built bootstrap in tools/limbo-bootstrap/,
  not the primary compiler implementation. Prioritize our Coco/R Limbo compiler,
  debug information and .m-driven external C/AS/other-language scaffolds.
- Dis and SWF are complementary execution engines with isolated owners/heaps and
  checked typed channel/module adapters. Possible later unification must not be
  assumed to exist or introduced by silently changing containers/ABIs.

- User instruction 2026-10-25: ship a free Unicode font (currently unmodified
  Noto Sans Mono/OFL), default editor size 11, with no font-location question.
  Ctrl+wheel and two-finger pinch must change scale through checked value/channel
  boundaries; touch input is not Android-specific. Preserve source/licensing and
  distinguish replay/dummy checks from physical desktop/touch acceptance.


# Frame-free IDE execution target

- Each independently opened IDE window has its own resident ActionScript
  `asinc` owner for window work, from opening through acknowledged retirement.
  The desktop display owner applies copied geometry and renders the shared
  scene. The Test and Debug movie VMs run on their own guest owner threads.
- UI behavior belongs in FlashVM AS actors/native graphics extensions. Keep Dis
  document/compiler/debug services behind typed messages; captured motion must
  not require a Dis round trip for every pointer sample.
- Selecting an open editor tab and moving keyboard focus belong to ActionScript.
  Show the tab and its available draft without waiting for Dis, source I/O,
  parsing, completion, thumbnail rasterization or unrelated render work.
  Send document service commands with the selected document's identity.
  A late result must match the document and draft revision before application.
- RU: Открытую вкладку и фокус переключает ActionScript. Показ вкладки и
  имеющегося черновика не ждёт Dis, чтения, разбора, подсказок, миниатюр или
  чужой отрисовки. Команды службы адресуются документу. Перед применением
  фонового результата проверяются документ и ревизия черновика.
- The user requires every executable `asinc { ... }` to own a separate worker
  thread/context, with the agreed captured-variable synchronization. Async.post
  is an owner-loop callback and does not meet that separate-thread requirement.
  Do not label syntax-only recognition or native preview callbacks as completed
  AS closure/task lowering. Track executable coverage and pending UI ports.


## Event-driven IDE rendering

- FlashVM is in development, not a released product with legacy debugger hosts.
  Do not add polling fallbacks for hypothetical older versions. Complete the
  missing notification interfaces of current providers rather than preserving
  polling as a compatibility policy. A lost external notification connection
  ends that attachment.
- RU: Первая версия ещё разрабатывается; не добавлять режимы опроса ради
  гипотетических старых отладчиков. Доработать отсутствующие уведомления
  текущих реализаций. Закрытие внешнего канала уведомлений завершает подключение.


- IDE input, mutations, raster submission and presentation are event-driven.
  SWF frame events are reserved for compatibility. A presentation shows a
  completed revision and does not schedule another pass by itself.
- A visual change marks the changed node and all compositing ancestors up to
  the owning render root. The change immediately schedules background work.
  Pass immutable inputs to a bounded worker pool and combine results in painter
  order. The display owner accepts only results for a current revision.
- Test each node's clean state before visiting its children. Composite a clean
  node as a single cached bitmap without enumerating descendants or rerecording
  their paints. At a dirty parent, follow only dirty branches and composite clean
  siblings from cache. If the root is clean, reuse the presented texture.
- Track content changes separately from placement changes. For an eligible
  move, keep the bitmap and update the union of the old and new bounds. Include
  affected overlap, masks and blend dependencies in damage calculations.
  Compose and upload only the changed area.
- A full traversal or repaint is reserved for initialization or a global
  invalidation with no usable retained pixels. Ordinary input, edits, tab
  switches, scrolling, dragging, exposes and misses in a local cache never
  justify rebuilding the desktop. Recover only the affected subtree when a
  local cache cannot be used. Record a specific reason for every full rebuild.
  Acceptance tests for routine interactions must detect a fallback to it.

### Independent composition planes

- Each independently composited Clutter3D plane and each corresponding SDL3
  texture target owns a separate render root, dirty revision, cached texture,
  and persistent background coordinator. Dirty planes run concurrently. A clean
  plane keeps its texture and schedules no raster work. Publish each ready
  plane independently unless a mask, blend, or other dependency requires
  another plane's output.
- A plane coordinator may dispatch independent dirty branches concurrently.
  Reuse worker threads under a shared concurrency budget. Compose a parent
  once its required child results are ready. Keep a worker available for ready
  tasks while dependent work awaits completion.
- Keep compositor calls and presentation on the thread required by the backend.
  Background workers receive immutable inputs and own separate output buffers.
  Verify that two dirty planes can start before either finishes, that one can
  be published while the other is still rendering, and that idle planes issue
  no work. See the [host layer design](../flashVM/doc/HOST_LAYERS.md#independent-plane-roots).

### Правила отрисовки IDE

- Ввод, изменения, постановка заданий и показ результата работают по событиям.
  Кадровые события SWF оставлены для совместимости. Показ готовой ревизии сам
  по себе не запускает следующий проход.
- Изменение помечает визуальный узел и всех его композитных предков до корня
  отрисовки и сразу ставит фоновое задание. Ограниченный пул потоков получает
  неизменяемые данные, результаты собираются в порядке наложения. Владелец
  отображения принимает только актуальную ревизию.
- Проверять признак изменения до обхода детей. Чистый узел брать одним готовым
  битмапом без перечисления потомков и повторной записи их команд. В грязном
  узле обходить только грязные ветви, а чистые соседние ветви брать из кэша.
  При чистом корне использовать уже показанную текстуру.
- Различать изменения содержимого и положения. Когда перенос сохраняет растр,
  использовать прежний битмап и обновлять объединение старой и новой областей.
  Учитывать перекрытия, маски и зависимости смешивания. Собирать и загружать
  только изменившуюся область.
- Полный обход или перерисовка допустимы только при инициализации или глобальной
  инвалидизации, когда сохранённые пиксели больше нельзя использовать. Ввод,
  правка, смена вкладки, прокрутка, перетаскивание, expose и промах локального
  кэша не повод пересобирать стол. Восстанавливать только затронутое поддерево.
  Для каждой полной пересборки записывать причину. Приёмочные тесты штатных
  действий должны обнаруживать переход на этот путь.

### Независимые плоскости композиции

- У каждой независимо компонуемой плоскости Clutter3D и соответствующей ей
  текстуры SDL3 свой корень, ревизия, сохранённый растр и постоянный фоновый
  координатор. Грязные плоскости работают параллельно. Чистая плоскость
  сохраняет текстуру без задания на растеризацию. Готовую плоскость можно
  показать сразу, если маска, смешивание или другая операция не требуют
  результата соседней плоскости.
- Координатор плоскости может параллельно отправлять независимые грязные
  ветви рабочим потокам. Переиспользовать потоки с общим бюджетом
  параллельной работы. Собирать родителя по готовности нужных потомков.
  Пока зависимые задания ждут результатов, потоки должны брать готовую работу.
- Вызовы композитора и показ выполнять в потоке, требуемом бэкендом.
  Фоновые потоки получают неизменяемые входы и пишут в раздельные буферы.
  Проверять, что две грязные плоскости могут начать одновременно, готовую
  плоскость можно показать до завершения другой, а чистые не ставят заданий.
  См. [архитектуру слоёв хоста](../flashVM/doc/HOST_LAYERS.ru.md#независимые-корни-плоскостей).
