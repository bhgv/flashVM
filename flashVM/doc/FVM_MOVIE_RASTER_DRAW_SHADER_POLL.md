# fvm_movie_raster_draw_shader_poll

[Русский](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.ru.md) · [Retained Shader layers](PBJ_SHADER_LAYER.md) · [C90 tutorial](../examples/embedding/movie_raster_poll/README.md)

## C ABI

Public header: [flashvm/movie_raster.h](../include/flashvm/movie_raster.h).
The opaque recording is independent of its original VM. The API exposes
capture, ordinary replay, polled replay and destruction without private C++
headers. Build against FlashVM with a raster backend.

```c
FVM_Result fvm_movie_raster_draw_shader_poll(
    const FVM_MovieRaster *job, FVM_RasterSurface *surface,
    size_t scratch_limit, FVM_PbjGridPoll poll, void *opaque);
```

| Argument | Contract |
| --- | --- |
| job | Borrowed valid recording from [`fvm_movie_raster_capture`](../include/flashvm/movie_raster.h#L19) or the internal recorder; dimensions fixed. |
| surface | Caller-owned RGBA8 rows with matching positive dimensions and stride at least width × 4. Keep memory alive and writable during the call. |
| scratch_limit | Maximum private raster staging and nested layer scratch allowance in bytes, clipped to the existing 96 MiB replay ceiling. This is not a global memory allocator cap; decoder, plan and cache have their separate existing limits. |
| poll | Optional [`FVM_PbjGridPoll`](../include/flashvm/pbj_grid.h#L39) callback before each *executed* PBJ output sample: (opaque, completed, total). Counts restart for each shader execution. Null means no callback. |
| opaque | Caller-owned data, borrowed only until return. |

The callback may return [FVM_OK](../include/flashvm/flashvm.h#L44) to continue or any non-OK result to stop.
Do not mutate/reenter the recording, enter a VM or throw across the C ABI.
No callback is stored in the recorded state. Cached completed pixels and
non-PBJ painting do not invoke the sample poll. A poll refusal is not an
allocation failure to retry or a reason to bypass a required filter.

## Publication

The function draws into a new private packed frame, including the background
and every nested layer. On success, copy visible row bytes to surface,
preserving any extra stride bytes. On any non-OK result, the caller's entire
destination remains unchanged. Fully completed independent cache entries may
remain reusable even if a later layer refuses. A failed layer is not cached.

The original [`fvm_movie_raster_draw`](../include/flashvm/movie_raster.h#L24) remains available for applications
that do not need a full private output frame or a poll. Capture uses the
owner thread; after success [`fvm_movie_raster_destroy`](../include/flashvm/movie_raster.h#L70) is used when the
recording is no longer needed. The public ABI is shared by interpreter and
JIT-produced scenes.

Synchronous owner-local compositing uses the same sample boundary with
the existing execution-work scope and worker-stop check. BitmapData.draw
already stages its result and does not publish on failure. Ordinary
host movieclip rendering may still have completed earlier paints on
failure; use the explicit atomic polled API for whole-frame rollback.

## Verification

The [native regression](../tests/display_shader_filter.cpp) exercises final
sample refusal, exact full-frame preservation, too-small scratch limit,
padding, completed cache hits and owner work shared with an outer scope.
The [C90 source tutorial](../examples/embedding/movie_raster_poll/main.c)
captures an AS3 movie in interpreter and JIT, destroys its VM, refuses the
last sample, retries and verifies exact pixels. No compiled movie is stored
in the repository.

Current scope: CPU PBJ sample polling only. Non-PBJ path rasterization,
decoder/plan compilation, GPU scheduling and full physical-device
validation are not covered by this poll.

For owner-local replay, preparation and each sample's decoded operation count also participate in the shared budget; the host sample-only callback is unchanged. See [PBJ preparation polling](PBJ_PREPARE_POLL.md).

The separate [work-aware atomic entry](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.md) also supports host preparation polling and reports the static decoded operation count; this original entry remains sample-only.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movie_raster_capture` | function | [include/flashvm/movie_raster.h:19](../include/flashvm/movie_raster.h#L19) |
| `fvm_movie_raster_destroy` | function | [include/flashvm/movie_raster.h:70](../include/flashvm/movie_raster.h#L70) |
| `fvm_movie_raster_draw` | function | [include/flashvm/movie_raster.h:24](../include/flashvm/movie_raster.h#L24) |
| `fvm_movie_raster_draw_shader_poll` | function | [include/flashvm/movie_raster.h:38](../include/flashvm/movie_raster.h#L38) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:129](../src/render/movie_raster.cpp#L129) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PbjGridPoll` | callback typedef | [include/flashvm/pbj_grid.h:39](../include/flashvm/pbj_grid.h#L39) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
