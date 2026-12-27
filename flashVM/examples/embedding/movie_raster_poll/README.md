# Atomic polled scene replay from C90

[Русский](README.ru.md) · [Public C ABI](../../../doc/FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) · [PBJ scene layer](../../../doc/PBJ_SHADER_LAYER.md)

## Introduction

A host can capture a scene authored in AS3, then render the detached
recording after destroying its originating context. This tutorial
implements an optional PBJ sample callback and a whole-frame atomic retry
using only public C90 declarations. It uses no GUI or binary asset in Git.

## Build and run

Configure the existing rasterized player-jit profile with CMake 3.10.
Build the target `flashvm_examples_embedding_movie_raster_poll_main`.
The ASC imports and pinned compiler are described in the
[ShaderJob tutorial](../../actionscript/swf10_shader_job/README.md). From
the repository root, run:

```sh
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
    --runner build/flashvm_examples_embedding_movie_raster_poll_main \
    --ruffle /path/to/ruffle --swf-version 10 \
    flashVM/examples/embedding/movie_raster_poll/RasterShaderPollMovie.as
```

The runner compiles the original AS3 twice (optimized/unoptimized) to
temporary SWF files and passes each path to the C executable. You can also
invoke the executable directly with a separately built movie path. The
example asserts its own pixel/callback oracle rather than the standard
trace file; the latter is available for separate timeline verification.

For CTest, configure with `-DFVM_RUFFLE_ASC_ROOT=/path/to/ruffle`
and run `ctest -R '^flashvm_examples_embedding_movie_raster_poll_main$' -V`
from the build directory. This uses exactly the source runner above.
If ASC is not configured, the no-argument test reports an explicit skip
(exit 77), not a success or a missing-file failure. A configured but
invalid ASC or failed compile/render remains a test failure.

See also the [work-aware C API](../../../doc/FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md). It adds
independent preparation and work-aware sample callbacks without changing the
original sample-only entry.

## Walkthrough

1. [RasterShaderPollMovie.as](RasterShaderPollMovie.as) declares a
   two-pixel red rectangle with a nearest-sampling PBJ source at index 7
   and one right extension pixel. No initial bitmap render warms the cache.
2. [main.c](main.c) loads the movie and advances one tick in interpreter
   mode. The same code also runs JIT when available, verifying actual
   native entries with no fallback.
3. Call [`fvm_movie_raster_capture`](../../../include/flashvm/movie_raster.h#L19) for six by three pixels with a
   transparent background. Destroy context and runtime before replay.
4. Initialize all destination bytes to 77, with four padding bytes per row.
   The callback refuses sample 2 (the third and last sample); the API
   returns [FVM_ERROR](../../../include/flashvm/flashvm.h#L45) and every byte remains 77.
5. Retry through [`fvm_movie_raster_draw_shader_work_poll`](../../../include/flashvm/movie_raster.h#L63), first refusing
   before compile record 1. The callback has visited 12 preparation units
   and no sample. The whole destination still contains 77. Disarm refusal
   and retry: 16 preparation visits (5+5+5+1), three samples with one decoded
   operation each, two red pixels, one transparent extension and row padding
   still 77. Release the recording via
   [`fvm_movie_raster_destroy`](../../../include/flashvm/movie_raster.h#L70).

Example output per mode:

```text
capture mode 1 native 0
refused sample 2: frame unchanged
refused compile record 1: frame unchanged
completed: two red pixels; transparent extension and padding
work: 16 preparation units, three samples of one operation
```

In supported JIT builds the second run reports mode 2 with nonzero native
entries. The native regression additionally verifies a cache hit performs
zero callbacks and that the owner's shared work limit prevents publication
of a failed isolated layer. The original API polls actual CPU PBJ samples only;
the extended API also polls preparation. See the [new API contract](../../../doc/FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../../../include/flashvm/flashvm.h#L45) |
| `fvm_movie_raster_capture` | function | [include/flashvm/movie_raster.h:19](../../../include/flashvm/movie_raster.h#L19) |
| `fvm_movie_raster_destroy` | function | [include/flashvm/movie_raster.h:70](../../../include/flashvm/movie_raster.h#L70) |
| `fvm_movie_raster_draw_shader_work_poll` | function | [include/flashvm/movie_raster.h:63](../../../include/flashvm/movie_raster.h#L63) |
<!-- source-links:end -->
