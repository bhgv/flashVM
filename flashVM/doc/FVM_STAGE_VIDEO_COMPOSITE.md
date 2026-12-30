# fvm_stage_video_composite — CPU video plane composition

[Русский](FVM_STAGE_VIDEO_COMPOSITE.ru.md) · [Native StageVideo planes](STAGE_VIDEO_PLANES.md) · [C90 example](../examples/embedding/stage_video/README.md)

A synchronous trusted host operation presenting the most recently published
video snapshots into an existing straight RGBA8 raster. Clear the background
first, then composite video, then draw normal Stage objects in front.
This is not BitmapData.draw, nor a guest pixel-read or GPU API.

## Declaration

Include `flashvm/stage_video.h` and link FlashVM.

```c
FVM_Result fvm_stage_video_composite(FVM_Context *context,
    FVM_RasterSurface *dst, const FVM_Affine *view);
```

| Argument | Contract |
| --- | --- |
| context | Borrowed live context on its owner thread, outside teardown and GC. |
| dst | Caller-owned RGBA8 straight-alpha surface; non-null pixels, dimensions 1..[FVM_STAGE_VIDEO_MAX_RASTER_SIDE](../include/flashvm/stage_video.h#L158) (4096) each, stride ≥ width × 4 bytes, stride × height must fit size_t. Padding is not written. Caller ensures storage for every row and no alias with VM-owned storage. |
| view | Borrowed finite invertible affine map from logical stage pixels to destination raster pixels, including scale and translation; rotation/shear are supported. |

## Results and semantics

- [FVM_OK](../include/flashvm/flashvm.h#L44): every visible snapshot was composited. Empty, hidden and failed
  snapshots are no-ops. No destination pixels are cleared. Plane depth
  increases toward the front; equal depth uses increasing plane index.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid context, surface, finite/invertible mapping
  or overflowed visible geometry. Validation is performed for all planes
  before any writes; the destination remains unchanged on error.
  A positive extent too small to represent its exclusive endpoint behaves
  as empty.

Source-over with straight alpha uses nearest sampling at device pixel
centers; inverse mapping tests the half-open logical rectangle before
sampling. Bounds clip to the destination and are recomputed for every
call. The routine neither allocates nor calls guest code, does not retain
the surface/matrix and does not change placement, attachment, redraw
flags or revision. Work is bounded by four times the destination area.

The host must run this after its regular owner-thread media poll. The API
is independent of the platform graphics SDK and does not create hardware
planes. It also does not change ordinary BitmapData.draw or detached render
recordings. No new capture/file/network permission is granted.

The stored [source pan/zoom](FVM_STAGE_VIDEO_SET_SAMPLING.md) selects an axis
interval of 1/zoom starting at (1-span) × (pan+1)/2. The destination
rectangle and clipping stay unchanged; the source itself is not cropped in memory.

## Host frame sequence

```c
/* Clear dst to the chosen Stage background first. */
FVM_Result result = fvm_stage_video_composite(context, dst, viewport);
if (result == FVM_OK)
{
    result = fvm_movieclip_render_view(context, root, dst, viewport);
}
```

See [implementation](../src/capi/stage_video_composite.cpp),
[desktop presentation](../frontend/common/player_impl/presentation.inc),
[deterministic pixel regression](../tests/stage_video_composite.cpp) and
[real decoded ScreenVideo](../tests/stage_video_planes.cpp).

For a complete frame after preparation, use the [common layer renderer](FVM_STAGE_RENDER_FRAME.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:189](../include/flashvm/movieclip.h#L189) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_composite` | function | [include/flashvm/stage_video.h:173](../include/flashvm/stage_video.h#L173) |
| `FVM_STAGE_VIDEO_MAX_RASTER_SIDE` | macro / define | [include/flashvm/stage_video.h:158](../include/flashvm/stage_video.h#L158) |
<!-- source-links:end -->
