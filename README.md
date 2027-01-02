[Global help for every component](docs/GLOBAL_HELP.md)

[R17 · Automatic GPU selection and Stage3D checks](flashVM/doc/STAGE3D_GLES.md).

[R19: host-reported Context3D loss and recreation](flashVM/doc/FVM_STAGE3D_LOSE.md).

[R18: common C API for video, 3D and 2D frame](flashVM/doc/FVM_STAGE_RENDER_FRAME.md).

[R18: independent Stage3D planes and presentation policy](flashVM/doc/FVM_STAGE3D_CONFIGURE.md).

[R18: Stage3D, StageVideo and 2D composition](flashVM/doc/FVM_STAGE3D_COMPOSITE.md).

[R16: active target capture into BitmapData](flashVM/doc/AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.md).

[ModelIO: indexed OBJ read/write](common/modelio/doc/OBJ.md).

[R16: reference D24S8 depth](flashVM/doc/GRAPHICS_DEPTH.md).

[R16: AS3 color pipeline edits](flashVM/doc/AVM2_CONTEXT3D_PIPELINE.md).

[R16: indexed AGAL color draw](flashVM/doc/GRAPHICS_DRAW.md) · [C90 tutorial](flashVM/examples/embedding/graphics_draw/README.md).

[R16: AS3 vertex attribute binding](flashVM/doc/AVM2_CONTEXT3D_SET_VERTEX_BUFFER.md).

[R16: vertex attributes and AGAL invocation](flashVM/doc/GRAPHICS_VERTEX.md).

[R16: AS3 program selection and constants](flashVM/doc/AVM2_STAGE3D_PROGRAMS.md).

[R16: program binding and constant banks](flashVM/doc/FVM_GRAPHICS_PROGRAM_BIND.md).

[AS3 programs (R14)](flashVM/doc/AVM2_STAGE3D_PROGRAMS.md).


[Native AGAL1 programs (R14/R15)](flashVM/doc/GRAPHICS_PROGRAM.md) · [C90 tutorial](flashVM/examples/embedding/graphics_program/README.md).


[Editor idle waits and unchanged frames](disVM/runtime/EDITOR-IDLE.md).

[Learn ActionScript 3 from scratch](ide/as3/course/README.md)

[Native extensions](docs/NATIVE-EXTENSIONS.md) · [Desktop controls](ide/dis/DESKTOP-CONTROLS.md)

# FlashVM workspace

Меню сборки: `python3 build-menu.py`.

[First steps / Первые шаги](README-FIRSTSTEPS.md) · [English](README-FIRSTSTEPS.en.md)

Development version **0.3140**. [Русская версия](README.ru.md).
[Source-only builds and binary policy](docs/SOURCE-ONLY.md)

On the IDE right shelf open **Help** → [Native C](ide/tutorials/native-c-start.md) · [AIR ANE and FRE in C](ide/tutorials/fre-c-start.md) · [Flash 3D](ide/tutorials/flash-3d-start.md). Each course has a [separate API reference](ide/as3/README.md).

**Files → 3D viewer** opens the [model workshop](ide/tutorials/viewer-3d.md). Load OBJ, ASCII STL or SMD from disk. Try Shift+wheel on woman.smd and drag a wrist.

[Standard cursor requests](flashVM/doc/AVM2_MOUSE_CURSOR.md) · [SDL cursor shapes](flashVM/doc/AVM2_CURSOR_SDL.md) · [Custom cursor snapshots](flashVM/doc/AVM2_CURSOR_IMAGE.md) · [MouseCursorData](flashVM/doc/AVM2_CURSOR_DATA.md) · [AUTO cursor by target](flashVM/doc/FVM_INPUT_RESOLVE_CURSOR.md) · [Native StageVideo planes](flashVM/doc/STAGE_VIDEO_PLANES.md) · [CPU StageVideo composition](flashVM/doc/FVM_STAGE_VIDEO_COMPOSITE.md) · [StageVideo events](flashVM/doc/AVM2_STAGE_VIDEO_EVENTS.md) · [StageVideo objects](flashVM/doc/AVM2_STAGE_VIDEO.md).


[FTE content groups and editing](flashVM/doc/AVM2_SWF10_GROUP_ELEMENT.md) · [TextBlock ownership and paragraph configuration](flashVM/doc/AVM2_SWF10_TEXT_BLOCK.md) · [Native FTE line composition](flashVM/doc/AVM2_FTE_LINE_LAYOUT.md) · [Native TextLine display](flashVM/doc/AVM2_SWF10_TEXT_LINE.md) · [FTE atoms and validity](flashVM/doc/AVM2_FTE_ATOMS.md) · [TextBlock boundary navigation](flashVM/doc/AVM2_FTE_BOUNDARY.md) · [Homogeneous group layout](flashVM/doc/AVM2_FTE_GROUP_LAYOUT.md) · [Mixed FTE faces](flashVM/doc/AVM2_FTE_MIXED_FACES.md). · [FTE mixed colors and opacity](flashVM/doc/AVM2_FTE_MIXED_PAINT.md) · [FTE tab stops and anchors](flashVM/doc/AVM2_FTE_START_TABS.md) · [FTE interword justification](flashVM/doc/AVM2_FTE_SPACE_JUSTIFIER.md)

[Pixel Bender PBJ record decoder](flashVM/doc/PBJ_RECORDS.md) · [Pixel Bender float plan execution](flashVM/doc/PBJ_FLOAT_PLAN.md) · [Pixel Bender typed metadata](flashVM/doc/PBJ_INFO.md) · [SWF 10 Shader descriptors](flashVM/doc/AVM2_SWF10_SHADER_DATA.md) · [SWF 10 synchronous ShaderJob](flashVM/doc/AVM2_SWF10_SHADER_JOB.md) · [ShaderEvent](flashVM/doc/AVM2_SWF10_SHADER_EVENT.md) · [PBJ RGBA8 conversion](flashVM/doc/FVM_PBJ_FLOAT_RGBA8.md) · [Sampled PBJ plan](flashVM/doc/PBJ_SAMPLE_PLAN.md) · [ShaderJob textures](flashVM/examples/actionscript/swf10_shader_texture/README.md) · [ShaderFilter geometry](flashVM/examples/actionscript/swf10_shader_filter/README.md) · [Raster ShaderFilter](flashVM/examples/actionscript/swf10_shader_filter_apply/README.md) · [ShaderFilter snapshot](flashVM/examples/actionscript/swf10_shader_filter_snapshot/README.md) · [PBJ math](flashVM/examples/actionscript/swf10_shader_math/README.md) · [PBJ vector math](flashVM/examples/actionscript/swf10_shader_vector_math/README.md) · [PBJ matrix math](flashVM/examples/actionscript/swf10_shader_matrix/README.md)

[Socket output progress](flashVM/doc/AVM2_OUTPUT_PROGRESS.md)

[SWF 10–51 / Flash Player 32 + AIR roadmap (R01–R55)](flashVM/doc/SWF13_3D_ROADMAP.md)
[ModelIO: 3D model exchange and STEPcode (default on)](common/modelio/README.md)

[AIR and SWF 44–51: R49–R55, C ABI, DisVM and ANE/FRE](flashVM/doc/AIR_COMPATIBILITY_ROADMAP.md)

[Completion plan for SWF 9, AVM2 and the AS3 toolchain](flashVM/doc/SWF9_COMPLETION.md#remaining-work-in-order)

[Build with SDL, Clutter3D or framebuffer](docs/VM-FRONTENDS.md)

[Offline dependencies and platform builds](external/README.md)

[DisVM volumes for archives, Git and SQLite](disVM/runtime/VFS-VOLUMES.md)

[Move a running Dis program over Styx](disVM/examples/live-migration/README.md)

Run `./8.sh` from the checkout to open the installed paired IDE. Pass
`--out DIR` if the installation uses a different destination. [Desktop launch](ide/DESKTOP-PAIRED.md)

[AS3 timeline fields](ide/as3/README.md) · [Frame label](ide/as3/FRAME-LABEL.md) · [Frame rate](ide/as3/FRAME-RATE.md) · [Minimum frames](ide/as3/FRAME-MINIMUM.md) · [Frame scripts](ide/as3/FRAME-EDIT.md)

[Local drawing and same-color fills](ide/DESKTOP-PAIRED.md#local-brush-and-pen-preview)

[Illustrated vector and timeline tutorials](ide/tutorials/README.md)

[Author and script MovieClip definitions](ide/MOVIECLIP-AUTHORING.md)

[SWF 1–43 and Flash Player 1–32 history](flashVM/doc/SWF_HISTORY.md)

[SWF 1–8 compatibility](flashVM/doc/SWF8_ROADMAP.md) · [Buttons and Scale9](flashVM/doc/SWF_BUTTON_GRID.md) · [Authored text and input](flashVM/doc/SWF_AUTHORED_TEXT.md) · [SWF 9 and AVM2 roadmap](flashVM/doc/AVM2_ROADMAP.md) · [Register JIT roadmap](flashVM/doc/REGISTER_JIT_ROADMAP.md) · [Load SWF from AS3](flashVM/doc/AVM2_SWF_LOADER.md) · [AS3 inheritance](flashVM/doc/AVM2_INHERITANCE.md)

[Shared SWF libraries](flashVM/doc/SWF_IMPORT_ASSETS.md)

[Limbo .bs scripts in Inferno sh](compiler/limbo/SCRIPT.md)

[IDE build and debug toolbar with the Inferno terminal](ide/DESKTOP-PAIRED.md#build-debug-and-terminal)

[NC64 linker for Limbo and FIR 1.0](fir/v1/doc/NC64_LINK.md).

[Unified UniBus S-record specification](flashVM/doc/UNIBUS_SRECORD.md).

[UniBus](flashVM/doc/UNIBUS_SRECORD.md) explains typed channels, inspection flags and live reference leases.

[v0.1850](flashVM/doc/ROADMAP.md) buffers named StyxRPC messages with live references. [FlashVM, Limbo and SDK examples](lib/styxrpc/tests/flashvm/NAMED_BUFFER.md)

[v0.1849](flashVM/doc/ROADMAP.md) supports reentry into the same live Dis scalar export and exact `big` calls from FlashVM. [Paired and C SDK examples](lib/styxrpc/tests/flashvm/REENTER.md)

[v0.1848](flashVM/doc/ROADMAP.md) projects inline Limbo record arrays and exact indexed fields over StyxRPC. [Paired example](lib/styxrpc/tests/flashvm/INLINE-RECORD.md)

[v0.1847](flashVM/doc/ROADMAP.md) publishes nested native arrays of record references and live tagged fields through StyxRPC. [Paired example](lib/styxrpc/tests/flashvm/NESTED-RECORD.md)

[v0.1846](flashVM/doc/ROADMAP.md) adds constant Table keys and readonly Tables. StyxRPC preserves the policy, and the live pick tag is read-only. [Paired example](lib/styxrpc/tests/flashvm/TABLE-ACCESS.md)

[v0.1845](flashVM/doc/ROADMAP.md) projects native Limbo `pick` records as live Tables, including in arrays. AS2 View selects the tuple layout from the active tag. [Paired example](lib/styxrpc/tests/flashvm/PICK-RECORD.md)

[v0.1829](flashVM/doc/AS_CHANNEL_OPTIONS.md) uses `send()` and `recv()` with the optional `Channel.NOWAIT` flag.

[v0.1828](flashVM/doc/ROADMAP.md#v01828--recv-names-for-channel-operations) uses `recv()`, `tryRecv()` and `tryRecvFrame()` for channel input. It updates the AS2 and C APIs, compiler output and paired examples. [Channel guide](flashVM/doc/CHANNEL_RENDEZVOUS.md)

[v0.1827](flashVM/doc/ROADMAP.md#v01827--named-value-adts-in-calls-and-channels) uses compiled ADT field names in calls, arrays and typed channels. AS2 View accepts dense array literals and creates named local channels. [AS2 syntax](compiler/as2/view/LIMBO-VALUES.md) · [Paired example](lib/styxrpc/examples/disvm/LIVE_STAGE.md#limbo-values-in-as2-code).

[Measured slow paths / performance cost register](disVM/runtime/PERFORMANCE-COSTS.md).

## Browse documentation

[Independent communication libraries](lib/README.md): [Styx EN](lib/styx/README.md) /
[RU](lib/styx/README.ru.md), [libunibus EN](lib/libunibus/README.md) / [RU](lib/libunibus/README.ru.md), [libstyxrpc EN](lib/styxrpc/README.md) / [RU](lib/styxrpc/README.ru.md).
Both libraries also own a standalone `view_docs.py`, including their API/source and example READMEs.

From this repository's root:

```sh
python -m pip install -r flashVM/doku_viewer/requirements.txt
python view_docs.py
```

The root launcher currently opens the [FlashVM documentation](flashVM/README.md).
It delegates to `flashVM/view_docs.py`, preserving `--port` and `--no-browser`.
Python 2.7.9 / Python 3 compatibility is retained; this layout change was tested
with Python 3, not presented as a fresh Python 2.7.9 runtime validation.

## Layout

| Path | Purpose |
| --- | --- |
| [LICENSE](LICENSE) | Shared MIT license for first-party workspace code, copyright bhgv |
| [ide/](ide/README.md) | Limbo/Dis IDE architecture, channel-only UI and host build tools |
| [compiler/](compiler/README.md) | Independent AS1, AS2, AS3 and Limbo C99 syntax projects |
| [linker/](linker/README.md) | Independent C99 SWO/SWA and resource linker to SWF8 |
| [flashVM/](flashVM/README.md) | VM source, bundled dependencies, examples, documentation, tools and build configuration |
| [flashVM/README.md](flashVM/README.md) | English VM guide and current capabilities |
| [flashVM/README.ru.md](flashVM/README.ru.md) | Russian VM guide |
| [flashVM/VERSION.txt](flashVM/VERSION.txt) | FlashVM development version |
| [view_docs.py](view_docs.py) | Workspace documentation entry point; currently delegates to FlashVM |

Syntax frontends live in [compiler/](compiler/README.md). The separate
[FIR toolchain](fir/v1/README.md) includes numeric source adapters, verification,
optimization and SWO object emission. [SWL](linker/README.md) links objects,
whole-member libraries, shapes, JPEG and PCM WAV resources into SWF8. This is a
bounded working pipeline, not complete AS/Limbo language support. Third-party
dependencies retain their own license notices inside each component.

## Build FlashVM

```sh
cmake -S flashVM -B flashVM/build
cmake --build flashVM/build
ctest --test-dir flashVM/build --output-on-failure
```

Alternatively, `cd flashVM` and use the component's existing commands. Its DEFS,
public headers, source layout and internal relative paths remain project-local.
See [build definitions](flashVM/DEFS.txt), the [roadmap](flashVM/doc/ROADMAP.md)
and [release acceptance](flashVM/doc/RELEASE_ACCEPTANCE.md). Moving files does
not close any compatibility or platform acceptance stage.

## Independent projects

FlashVM, language syntax frontends, FIR/compiler/optimizer and SWL are separate
working projects. A Flash source/image editor remains future work. Each project
owns its source, dependencies, build entry point, version, documentation,
examples and tests. No root build is required.
Optional workspace orchestration is available through `build-workspace.sh`; see the first-steps guide.

A project must remain buildable after copying its directory to another location
or repository, including under a different directory name. Do not include sibling
source trees through implicit `../` paths. Required dependencies must be documented
and supplied as explicit SDK/library/tool paths or bundled where permitted.
Compilers, linker and VM should exchange documented artifacts and public APIs.
The editor consumes those tools through explicit interfaces.

To separate FlashVM, copy `flashVM/` and place the shared root `LICENSE` in the
new distribution root (beside that folder), preserving bundled license notices.
Run CMake and `view_docs.py` inside the copied project. The component viewer serves
only that project; the workspace launcher explicitly enables workspace navigation.
The Git-history archive utility requires the original Git repository and is not
needed to build or run the separated VM. Repository history and workspace helper
files are not build dependencies.

## Compiler and linker projects

[compiler/](compiler/README.md) contains independently buildable C99 syntax
frontends for [AS1](compiler/as1/frontend/README.md),
[AS2](compiler/as2/frontend/README.md), [AS3](compiler/as3/frontend/README.md)
and [Limbo](compiler/limbo/frontend/README.md). Each uses a readable authoritative
`.atg`, external bhgv/coco-r-C, a C API, a console driver and syntax tests.
Component versions are independent; consult each project's VERSION or README.

The separate numeric [source adapters](fir/v1/doc/SOURCE_SYNTAX.md) emit FIR.
FIR verification/optimization precedes SWO generation; the FIR compiler never
creates a SWF container. [SWL](linker/README.md) combines SWO/SWA and resources,
with explicit FlashVM extension opt-in. Broad syntax recognition is not full
semantic lowering: AS3 ABC and FIR cross-module function relocations remain
unimplemented. [Pipeline help](fir/v1/doc/PIPELINE.md),
[SWL examples](linker/examples/README.md),
[typed C inspection API](linker/INSPECTION.md).

## Desktop SWF player

The optional [FlashVM desktop frontend](flashVM/frontend/README.md) has Linux,
Windows and macOS launchers, `-h`/`--help`, interpreter/JIT, graphics quality,
absolute FPS and percentage speed options. It requires an SDL2 development SDK:

```sh
cmake -S flashVM -B flashVM/build-desktop -DFVM_BUILD_DESKTOP_FRONTEND=ON
cmake --build flashVM/build-desktop --target flashvm_player --parallel
./flashVM/build-desktop/frontend/flashvm_player --help
```

## FIR v1

[Format, C99/Coco-R tools and tutorials](fir/v1/README.md).

[ATG layout and style checks](tools/README.md).

[Native and cross builds for every component](BUILDING.md),
[compiler example catalog](compiler/examples.md).

[AS1/AS2/AS3/Limbo/FIR parsers: series 0.6.0](compiler/PARSER_COVERAGE.md).

## Compiler / IDE continuation

[FIR 0.5.3 Limbo lexical lowering](fir/v1/doc/LEXICAL_SCOPES.md) ·
[IDE 0.3.1 channel navigation/search](ide/dis/examples/navigation/README.md).
The IDE Reply ABI changed at 0.3.0: rebuild clients and core together. These are
working bounded components; full language compilers and embedded Dis/JIT/debugger
acceptance remain open.

[FIR 0.5.4 source diagnostics](fir/v1/doc/SOURCE_DIAGNOSTICS.md) ·
[IDE 0.4.0 Undo/Redo](ide/dis/HISTORY.md) ·
[Limbo history tutorial](ide/dis/examples/history/README.md).

[Compiler/IDE 0.1526 acceptance and remaining VM regressions](ide/dis/SERIES_0_4_0.md).

[DisVM interpreter/JIT core](disVM/README.md) ·
[Owned tool sources and revisions](tools/UPSTREAMS.md) ·
[.m: external AS modules for Dis and AS callers of Dis](compiler/limbo/examples/external-modules/README.md).

[Compiler signatures / Сигнатуры компилятора](compiler/limbo/frontend/SIGNATURES.md) · [IDE ReplaceAll](ide/dis/REPLACE_ALL.md)

[CMake 3.10 / Make / Inferno mk](BUILD-NATIVE.md)

[Separate GC comparison](docs/GC-COMPARISON.md).

[Channel editor / Канальный редактор](ide/EDITOR-CHANNELS.ru.md) · [AS view/worker](ide/as2/README.md) · [Dis services](ide/dis/bridge/README.md).
