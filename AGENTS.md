# Repository-wide source readability

These rules apply to every handwritten source file in the entire repository,
in every language and component, including headers, tests, examples and build
scripts. They explicitly cover Limbo (`.b`, `.m`), ActionScript (`.as`) for Flash
and FlashVM, assembly (`.s`, `.S`), and Coco/R grammars (`.atg`). The same
rules apply to the AS (also called AS1), AS2, and AS3 compilers in this repository. These rules
supersede older local exemptions from
readability work. Keep upstream snapshots, third-party libraries, generated
outputs and deliberately raw oracle fixtures unchanged.

- Code generated from a Coco/R `.atg` grammar must carry a
  `Copyright (c) YYYY bhgv` notice for the current year. Add the notice
  through the generator or its templates so regeneration preserves it.
  Keep Coco/R's formatting. Generated code requires no added function comments
  or manual splitting. Preserve existing authorship and license notices.

- Start each handwritten source file with `Copyright (c) YYYY bhgv`, using
  the current year for newly written files, followed by an English and Russian
  overview of the responsibilities and state in that file. Preserve existing
  authorship and license notices.
- Before each function, document its purpose and parameters in English and
  Russian. Cover ownership, results, failure and threading where relevant.
  Apply the same rule to assembly routines and grammar productions, including
  their inputs, outputs and side effects. Use the source language's comment
  syntax and preserve the parser or assembler's required source structure.
- Group code by responsibility under descriptive names. Keep each handwritten
  source file and header at or below 500 lines. Split oversized files by
  responsibility as they are reworked.
- Use short-circuit logical operators (`&&`, `||`, `!` or the language's
  equivalents) and direct comparisons for predicates. Use bitwise operators for
  masks, flags, shifts and bit fields. Keep arithmetic for numeric calculations.
  Replace arithmetic used as Boolean logic when you encounter it in code you
  maintain. Fix missing compiler support in the frontend and backend.
- Give each GC collector its own directory under `gc/`, including its private
  helpers. Put code used by multiple collectors in `gc/common/`.

- Do not use assert. Use an explicit if with an error message or appropriate
  recovery/failure action; preserve evaluation and required calls in conditions.
- Use braces for every controlled body, even one statement. Do not combine
  independent statements on one physical line. Loop-header separators are syntax.
- Use four-space indentation. Leave a blank after the include group and before
  public/protected/private labels. Leave TWO blank lines before documentation
  attached to a function/method, struct, enum or class declaration/definition.
- Before each function/method, explain purpose, every parameter, the return value,
  ownership, errors and blocking/thread restrictions when relevant. Do not infer
  nonexistent guarantees from a function name or generate filler comments.
- Explain global variables, defines, enum variants, fields and members in trailing
  comments on their declaration lines. Align trailing comments within declaration
  groups. Use a separate declaration line for each field/member.
- Follow tools/readability/README.md and the root/component .clang-format profile.
  Formatting tools are optional development tools, never new build prerequisites.
- Preserve C89 public/C++98 FlashVM and C99 compiler/host compatibility. A layout
  pass must preserve literals, native token order and raw test/oracle contents.
- Never claim automatic formatting verifies the semantic quality/completeness of
  comments. Review contracts against implementations and run affected checks.
- Prepare and test on local work branches; keep downloadable backup patches.
  The user has explicitly authorized publication to github.com/bhgv/flashVM.
  Verify the destination, expected branch head, author bhgv and final tree; never
  force-push. Local author/committer: bhgv <bhgv@bhgv.bhgv>.

- Write Coco/R in human-facing prose. Preserve existing executable, path and
  variable identifiers such as `cocor` and COCOR_ROOT. The CMake generator tests
  automatically check SDK selection and Markdown prose spelling.
- Name channel input operations with `recv`, `Recv` or `RECV` according to
  the identifier's case convention. Use those names throughout the API,
  documentation, examples and tests.

# Precompile filters and text patterns (2027-01-02)

- Specify new filter, regular-expression and text-template syntax as Coco/R
  grammars. Build the parsers from those grammars. Parse when the pattern or
  its options change and reuse the compiled program for each input.
- Lower syntax to a compact, architecture-independent instruction stream or
  intermediate representation. A native JIT may consume that representation
  for a proven hot path. Keep the results and errors equivalent across engines.
- For directory listings, insert admitted records directly into a balanced
  tree using typed sort keys. Visit the needed ranks in order when replying.
- RU: Синтаксис фильтров, регулярных выражений и текстовых шаблонов описывать
  грамматиками Coco/R. Компилировать при изменении шаблона или его настроек,
  повторно использовать код для каждого входа. Промежуточный код делать
  компактным. Для горячих участков можно добавить его JIT под архитектуру
  с теми же результатами и ошибками. Прошедшие фильтр записи каталога сразу
  вставлять в сбалансированное дерево с типизированными ключами, а при ответе
  обходить запрошенные позиции по порядку.

# Documentation, help and README standard (2026-11-19)

This is a standing user requirement for future documentation throughout the
repository, not only for the standalone libraries. Follow the organization and
level of explanation in the Macromedia Flash ActionScript Dictionary supplied by
the user and these QNX references:

- Conceptual introduction: https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.resmgr/topic/overview.html
- Function reference: https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/o/open.html
- Service implementation guidance: https://www.qnx.com/developers/docs/8.0/com.qnx.doc.security.system/topic/manual/write_resource_manager.html

Use these as structural examples; write original explanations for our actual
implementations, rather than copying their prose or assuming their guarantees.

- Provide an introduction explaining what the component is, why it exists, its
  architecture, use cases and the boundaries of its responsibilities.
- Keep conceptual introductions, step-by-step tutorials and API reference pages
  distinct and cross-linked. README files must explain what to choose and why,
  prerequisites, build/run steps, configuration and how to reach the full help.
- Give each public function or command its own Markdown reference page. Document
  its purpose, syntax, required headers/library or module, every parameter,
  units, allowed values, flags, defaults and optional arguments; return values,
  status/error conditions, side effects, ownership and resource lifetimes;
  blocking, cancellation and concurrency restrictions where applicable;
  availability/platform limits, working examples and related entries.
- Explain configuration and command-line variants with their effects, not just
  their names. Separate supported behavior from proposals and untested ports.
- Maintain separate English and Russian pages and README files, with reciprocal
  language links and equivalent substantive coverage.
- Keep Flash and ActionScript class names verbatim in every language, including
  `MovieClip`, `Array`, and `TextField`. Use SWF for an asset or program, and
  name the ActionScript code when describing what it does.
- Link mentioned APIs to their reference and implementation, and to relevant
  main-project help when it exists. Keep source anchors and relative links valid
  after code changes and when an independently distributed component is copied.
- Make examples runnable and educational: explain setup, each source line,
  request/control flow, expected output, failure paths and cleanup. Explain the
  meaning and reason for operations; do not generate filler comments that merely
  restate syntax. Preserve copyrights and original license notices.
- Make new documentation and example READMEs reachable from the root documentation
  viewer. Independently distributed libraries also need their own offline viewer
  and navigation that work without the VM or the surrounding repository.
- Check descriptions against implementations, verify links and exercise the
  documented commands as appropriate. Formatting or generated metadata alone
  does not establish the semantic accuracy or completeness of documentation.

# Component limits

- Record new or changed limits in [the component register](docs/LIMITS.md)
  and its [Russian version](docs/LIMITS.ru.md). Record the enforcement site,
  units, reason, behavior at the boundary and the test for that boundary.
  Distinguish format constraints, configurable budgets and chunk sizes.
- RU: Новые и изменённые ограничения записывать в реестр. Указывать место
  проверки, единицы, причину, поведение на границе и проверяющий тест.
  Различать ограничения формата, настраиваемые бюджеты и размеры порций.

# Standing publication authorization (2026-10-25)

The user explicitly authorizes non-force publication to bhgv/flashVM master and
bidirectional synchronization with bhgv/Inferno-OS-bhgv experiment, including
publishing confirmed upstream fixes. This supersedes older no-push/patch-only
instructions in component files. Preserve bhgv authorship, expected-head checks,
source provenance and tested trees. GitHub connector publication may use the
connected bhgv identity when local HTTPS credentials are unavailable.

# Paired I/O authority (2026-12-31)

- When DisVM is connected, guest filesystem operations, microphone capture,
  sound output and camera capture use DisVM VFS/StyxRPC. DisVM authorizes
  and routes those resources; no implicit local fallback.
- Updated author direction: keyboard, mouse and touch have selectable
  FlashVM-native or DisVM VFS input, default native FlashVM (including remote
  terminals). An explicit delegated input route is not an implicit fallback;
  handover must revoke old device state. Keep independent per-kind routing
  and filters on the roadmap. Reuse shared services, not another permission
  or transport infrastructure.
- RU: В связке файлы, микрофон, звук и камера идут через DisVM VFS/StyxRPC.
  Клавиатура, мышь и касания переключаемы: по умолчанию непосредственно
  FlashVM, по выбору DisVM; отказ DisVM не означает автоматическое
  переключение. Сохранить задачу раздельного выбора по видам устройств.

# UI composition and modularity

- Current user direction (2026-12-28): implement application and IDE widgets,
  controls, layout and interaction using FlashVM rendering/input and script
  layers. Platform frontends are thin hosts for windows/surfaces, presentation,
  native input/IME, permissions and OS/media services, not native widget toolkits.
  GTK3/Qt5 existing optional examples are historical; their extension, systematic
  porting and acceptance are outside R01–R55. Do not spend active series on them
  or introduce new GTK/Qt dependencies. Reconsider only by explicit user decision
  after R55. Preserve existing example source/history; no deletion requested.

- Put each control/view and each algorithm in a separate source module, across
  Limbo, AS and C. Coordinators compose modules rather than growing monoliths.
- IDE window/panel styling and behavior belong in executable Limbo/AS sources.
  C supplies generic drawing, input, ownership and raster primitives; it does not
  become the IDE's theme/layout implementation. Use supported compiler/JIT paths
  and state actual coverage instead of assuming unimplemented language features.
- Apply the [event-driven IDE rendering rules](ide/AGENTS.md#event-driven-ide-rendering)
  to the desktop display tree, its native FlashVM capture and SDL presentation.

# Active native development (2026-11-13)

The user explicitly moved DisVM/Limbo development to `master`. Publish subsequent
work there with expected-head and tree checks. Dedicated native OS threads without
global exclusive/stop are the mandatory default and only supported execution
profile. Do not use single-threaded/exclusive reference modes in runtime or CI;
retained historical code is not authorization to reactivate those profiles.

# Implementation language: DisVM and external libraries

- Preserve the original Dis implementation in C; do not introduce C++ into
  DisVM core/runtime.
- DisVM runtime/core, libstyx (`lib/styx`) and libunibus (`lib/libunibus`) must
  be implemented in C, without C++ source units or a C++ runtime dependency.
  Portability and compactness are explicit design requirements. Keep existing
  architecture-specific assembly isolated; this rule does not prescribe FlashVM's
  implementation language.
- Examples, test clients, documentation and development/build tools may use other
  languages. C++ consumer tests check the C API's compatibility; they do not
  authorize implementing the libraries in C++.
- Keep standalone library projects configured with `LANGUAGES C`; check exported
  implementation targets with their C-only build guard. Do not add a C++ compiler
  requirement to build the C libraries.

# DisVM and libstyxrpc protocol compatibility (2026-11-27)

- Work out each proposed protocol change against both native DisVM Styx RPC and
  [standalone libstyxrpc](lib/styxrpc/README.md) before changing either one.
  Maintain full wire compatibility between the two implementations. A common
  profile has one contract for service paths, type signatures, request and
  reply bytes, offsets, failure results, cancellation and fid lifetimes.
- Synchronize any changes to that contract across both implementations and
  reusable codecs. Preserve existing profiles. Advertise a new capability only
  when both ends implement its negotiated behavior.
- Validate changed behavior with real DisVM and the independently built C SDK
  over Styx. Exercise both caller/provider directions where the operation
  supports them, including replies, failures and cleanup. Run the DisVM cases
  in the interpreter and JIT. The existing
  [integration tests](lib/styxrpc/cmake/DisvmTests.cmake) are the starting point.

# Mandatory source-only Git/GitHub rule (2026-12-26)

- User instruction: **never commit or publish any generated binary**, including
  SWF/ABC/Dis/SBL/SWO/SWC, objects, executables, libraries, APKs, archives,
  generated media/fonts or first-party compiled payloads hidden in C arrays,
  hex or base64 (see the upstream graphics text-header clarification below).
  Build them from human-readable source in ignored build/output directories.
  Do not upload build artifacts to GitHub Actions or GitHub Releases. CI may
  build and run them transiently, with normal test logs.
- Before any commit/push run `python3 tools/check_source_only.py` against the
  actual index; install the hook via `git config core.hooksPath tools/git-hooks`.
  Do not bypass the guard or extend the legacy exception list without the
  user's express approval. Existing upstream legal/reference assets and old
  non-reproducible resources are listed by exact hash, not a path wildcard.
- RU: Никаких скомпилированных бинарей в Git и GitHub, даже в виде
  массивов C/base64/hex для собственных результатов сборки; разрешённые
  upstream-заголовки графики описаны ниже. Только исходники и сборочные рецепты;
  файлы генерируются локально в игнорируемом каталоге. Не загружать
  бинарные артефакты GitHub Actions/Release. Перед коммитом проверять индекс;
  исключения для прежних недоступных исходников не расширять самостоятельно.
- Clarification (2026-12-28): the user explicitly permits the necessary
  upstream graphics C/C++ text headers containing hexadecimal arrays, notably
  bgfx `src/*.bin.h` and bitmap lookup tables. Preserve them as ordinary
  diffable Git text (no LFS filters), along with their shader sources.
  This is not permission to commit actual binary files, LFS pointers,
  unrelated example/test resources or first-party generated VM bytecode.
  RU: разрешены необходимые текстовые upstream C/C++-заголовки графики,
  в том числе массивы hex в bgfx `src/*.bin.h`. Хранить обычными
  текстовыми Git blobs без LFS. Настоящие бинарники и лишние ресурсы
  примеров/тестов не включать.
- Existing history remains untouched; removing old blobs from history requires
  a separate explicitly authorized migration.

# Keep remote branches tidy (2026-12-26)

- Prepare and preserve work in local branches/worktrees and local text patches.
  Publish tested changes directly to GitHub master with a fast-forward,
  expected-head check and verified author. Do not accumulate per-series
  backup, ready, fast, full or verify branches on GitHub. If remote CI is
  essential and cannot run directly, reuse at most one existing temporary
  branch; never create a new branch for each trial.
- Audit old remote refs against the complete master history and exact file
  changes. Never delete existing remote branches with unverified changes or
  user work, nor rewrite history; ask before deleting old refs.
- RU: Рабочие и резервные ветки держать локально; проверенные изменения
  публиковать непосредственно в master. Не плодить удалённые ветки для CI.
  При необходимости использовать одну уже существующую временную ветку.
  Старые ветки удалять только после проверки сохранности изменений и
  согласования с автором; пользовательскую работу не удалять.
