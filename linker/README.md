# SWL linker 0.3.57

[Build AIR SWF 44, 50 and 51](swl_link_abc_movie_ex.md).

[Explicit target SWF9–43 and FWS/CWS/ZWS encoding](swl_link_abc_movie_ex.md).

[Encode FWS13..17 as ZWS with bounded LZMA1](swl_encode_zws.md).

[Package one ABC as a SWF 9 movie](swl_abc.md).

[Package ABC blocks as SWF 9](swl_link_abc_movie.md) to emit an FWS or CWS with a document class.
[Link ABC with a SWLP1 timeline](swl_link_abc_scene.md) for a document with authored frames and assets.
[Exact SWLP1 and SWC project output target](swl_link_abc_scene_ex.md), including ZWS.

[Read a SWC library](swl_read_swc.md) and [link its code and assets into SWF 9](swl_link_swc_project.md).
[Select reachable SWC blocks](swl_link_swc_reachable.md) by fixed package
names and resource bindings.
[Read a binary class signature](swl_swc_class.md) when linking a source subclass.

Working independent C99 component. FIR compiles into `.swo`; SWL combines objects
and `.swa` libraries into SWF8. SWL writes CWS with zlib compression by default.
The first eight bytes carry the signature, version and uncompressed file length.
The remaining bytes are a single zlib stream. Use `--uncompressed` to write FWS.
Initializers execute in input/member order. Module names must be unique;
SSA storage is prefixed by its module. Libraries include all members, without
implicit search paths or lazy function resolution. FIR cross-module calls and
function imports/exports are not implemented yet.

The [NC64 target](nc64/swl_link_nc64.md) links native Dis modules. It builds
separately with the explicit FIR source SDK.

In-repository SWL builds compile the same
[zlib source SDK](../flashVM/external/zlib/CMakeLists.txt) as FlashVM.
A detached build takes the SDK path as `-DSWL_ZLIB_ROOT=/path/to/external/zlib`.
The ZWS encoder uses the [LZMA source SDK](../flashVM/external/lzma/README.md);
set `-DSWL_LZMA_ROOT=/path/to/external/lzma` for detached builds.

```sh
mkdir -p build/linker
(cd build/linker && cmake ../../linker)
cmake --build build/linker
(cd build/linker && ctest --output-on-failure)
build/fir1/fir1 object input.fir input.swo
build/linker/swl archive library.swa first.swo second.swo
build/linker/swl link movie.swf library.swa third.swo
build/linker/swl link plain.swf --uncompressed library.swa third.swo
build/linker/swl --help
```

API: [include/swl.h](include/swl.h). `swl_create`/`swl_destroy` own a context;
`swl_add_object`/`swl_add_archive` copy and validate inputs; `swl_emit` calls the
provided writer after complete assembly. [`swl_emit_uncompressed`](swl_emit_uncompressed.md)
provides the same API with FWS output. `swl_archive` creates a library.
The library prints nothing, opens no paths and never exits the process.
Failed additions roll back; contexts remain reusable. Distinct contexts are
independent; do not mutate one context concurrently. FlashVM requirements are
rejected by default; opt in with `SwlOptions.allow_flashvm_extensions` or
`--extensions`.

[Formats](FORMAT.md). C99, without FIR, Coco/R or VM dependencies. Detached
copies retain the root MIT LICENSE. CLI statuses: 0 success, 1 input/link/write
failure, 2 invalid arguments. Input and output have a 64 MiB bound. Each link
accepts up to 4096 code objects, with storage allocated as objects are added.
There are separate limits of 1024 resources and 1024 events. Validation failures
preserve existing output. A write failure may leave a partial output file.

[Link a prepared scene directly in memory](swl_link_scene.md) with SWLP1. DesktopIDE uses this API for Test, Debug and Export. [Build a matching SWD for a linked scene](swl_build_swd.md).

[SVG, bitmap and audio resources](ASSETS.md).

[Verification and limitations](TESTING.md).

C99 sources use four-space indentation, expanded blocks and visible error
handling. The component-owned [.clang-format](.clang-format) survives detached
use. Generated Coco/R code and upstream libraries are excluded.

[Build for the host or another OS/CPU](../BUILDING.md).

[Object/library inspection](INSPECTION.md).

Stage policy is also available from the CLI:

```sh
build/linker/swl link movie.swf --size 640 480 --fps 30 library.swa
build/linker/swl inspect library.swa
```

Size is 1..3276 pixels per axis; rate is an integer 1..255 frames/second.
Defaults remain 550×400 at 12 fps. Options can precede or follow inputs;
repeated stage options use the last value. Invalid/missing stage values return
usage status 2 before opening inputs or output. Resource operand slots are never
interpreted as options: a file literally named `--extensions` cannot enable
FlashVM requirements. The standalone C API continues to use `SwlOptions`.

[C inspection tutorial](examples/inspect/README.md).

[Example catalog](examples/README.md).

Standard AVM1 BitXor (0x62) is accepted alongside BitAnd/BitOr for signed32 FIR output; SWO1/SWF8 formats are unchanged. Стандартный BitXor принимается без изменения форматов.

SWL 0.3.14 accepts standard AVM1 Not (0x12) for strict FIR bool.not. SWO1/SWF8 formats are unchanged; validation preserves exact action bytes. / Стандартный Not принимается без изменения форматов; байты действий сохраняются.

SWL 0.3.15 admits standard AVM1 Modulo (0x3f), used by [proven FIR int32 remainders](../fir/v1/doc/SWF_INT_DIVMOD.md). Object/archive action bytes and framing/branch checks are preserved; SWO1/SWF8 and extension flags are unchanged.
