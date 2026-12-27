# fvm_movie_raster_draw_shader_work_poll

[Русский](FVM_MOVIE_RASTER_DRAW_SHADER_WORK_POLL.ru.md) · [PBJ preparation](PBJ_PREPARE_POLL.md) · [Sample-only ABI](FVM_MOVIE_RASTER_DRAW_SHADER_POLL.md) · [C90 tutorial](../examples/embedding/movie_raster_poll/README.md)

## C ABI

Public header: [flashvm/movie_raster.h](../include/flashvm/movie_raster.h).

```c
FVM_Result fvm_movie_raster_draw_shader_work_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjPreparePoll prepare,
    FVM_MovieRasterShaderSamplePoll sample, void *opaque);
```

| Argument | Contract |
| --- | --- |
| job | Borrowed independent raster recording, not its original VM. Keep alive and do not mutate during replay. |
| surface | Caller-owned RGBA8 rows with matching positive dimensions, valid memory, stride at least width × 4. |
| scratch_limit | Private raster staging and nested layer allowance in bytes, clipped to the existing 96 MiB replay ceiling. Other bounded decoder/plan/cache storage is accounted separately. |
| prepare | Optional [FVM_PbjPreparePoll](PBJ_PREPARE_POLL.md): before each visited record/operation during decoder and plan preparation. |
| sample | Optional [FVM_MovieRasterShaderSamplePoll](../include/flashvm/movie_raster.h#L49), called before an actual output sample. |
| opaque | Shared borrowed host state; never retained after return. Either callback may be null independently. |

Both callbacks return [`FVM_OK`](../include/flashvm/flashvm.h#L44) or the exact refusal result. The public
surface contract is the same as the sample-only function: use a staged
full frame, copy visible row bytes only on success, never touch row
padding. A failed stage leaves all caller bytes unchanged, including
earlier paints in this attempt. A completely finished independent cache
may remain reusable on a later attempt. This still holds if both
callbacks are null. No VM pointers, managed preparation objects or host
callback ownership are attached to a recording.

## Work-aware callback

```c
typedef FVM_Result (*FVM_MovieRasterShaderSamplePoll)(void *opaque,
    size_t completed, size_t total, size_t operations);
```

The sample domain is zero-based, restarting for each shader execution. The
`operations` argument is the static decoded operation count of the
current plan, including control instructions and skipped branches.
A host can charge `1 + operations` units before proceeding, matching
the conservative owner-side ShaderGrid budget. Refusing a sample before
execution preserves the full frame. Do not mutate or reenter the job from
a callback; do not throw across the C ABI.

During preparation, the pass domains restart independently for each
program. For example, a single nearest-sample shader with five records
visits five entries in COUNT, five in FILL, five in COMPILE and one in
the padding eligibility CHECK. With no synthetic padding it does not
enter the two optional padding passes. The host can charge one unit per
visited preparation record or operation. Do not expect a final callback.

No preparation or sample callbacks on a completed cache hit. Offscreen
samples that really execute still count, and a refused callback must not
be silently retried by an optional cache/tile fallback. Other raster work,
allocation or copying within a single record, and GPU execution are not
covered by these callbacks.

## Verification

The [native work-poll regression](../tests/display_shader_work_poll.cpp)
builds two original raster layer programs with different operation counts,
refuses compilation of the second, verifies the completed first cache and
the untouched caller frame; on retry it refuses the last sample, then
renders successfully and checks exact pixels, work and row padding.
It also checks completed cache hits and either optional callback alone.

The [source-built C90 example](../examples/embedding/movie_raster_poll/main.c)
runs a real shader scene captured from the interpreter and native JIT,
destroys each VM before replay, first refuses through the old sample-only
entry, then refuses preparation through the new work entry and retries
successfully with exact counts.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_movie_raster_draw_shader_work_poll` | function | [include/flashvm/movie_raster.h:63](../include/flashvm/movie_raster.h#L63) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:123](../src/render/movie_raster.cpp#L123) |
| `FVM_MovieRasterShaderSamplePoll` | callback typedef | [include/flashvm/movie_raster.h:49](../include/flashvm/movie_raster.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PbjPreparePoll` | callback typedef | [include/flashvm/pbj.h:114](../include/flashvm/pbj.h#L114) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
