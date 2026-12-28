# fvm_stage_render_frame

[Русский](FVM_STAGE_RENDER_FRAME.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [StageVideo](FVM_STAGE_VIDEO_COMPOSITE.md)

Render the current SWF's complete frame for an independent host: background, video, 3D and ordinary 2D display list. This common C ABI is intended for SDL, future DisVM UI embedding and other hosts; it neither presents to a physical window nor creates a GPU or depends on GTK.

## Synopsis

```c
#include <flashvm/path.h>
#include <flashvm/stage.h>
FVM_Result fvm_stage_render_frame(FVM_Context *context, FVM_Object *clip,
    FVM_RasterSurface *dst, const FVM_Affine *view, FVM_RasterColor fallback);
```

Library: flashvm.

## Parameters and lifetime

- context: borrowed live context, owner thread outside execution, import, advance, GC and destruction.
- clip: the exact current SWF root of this context. Render an isolated clip through [`fvm_movieclip_render_view`](../include/flashvm/movieclip.h#L189), without global video/3D planes. Host maintains root lifetime.
- dst: caller-owned writable straight-alpha RGBA8 raster, 1..4096 pixels per side, stride at least width × 4, storage at least stride × height bytes. Row padding is not cleared.
- view: finite invertible affine from logical Stage pixels to destination pixels. All layers share this transform.
- fallback: copied RGBA8 color when no Stage background is selected. Explicit selection or SWF background takes precedence; see [`fvm_stage_get_background`](../include/flashvm/stage.h#L77) and [`fvm_stage_set_background`](../include/flashvm/stage.h#L82).

No pointer is retained. The function clears the raster, composites video then [Stage3D](FVM_STAGE3D_COMPOSITE.md), and renders the ordinary scene through the existing 2D renderer. It neither advances the timeline, consumes redraw nor calls prepare_render on the host's behalf. The 2D traversal may invoke existing getters/callbacks and propagate their errors. Do not call from such callbacks.

## Returns and errors

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): frame ready for window, embedded or remote host presentation.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid context, root, lifecycle phase, raster or affine. Initial validation preserves the destination.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46), [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48), [`FVM_EXCEPTION`](../include/flashvm/flashvm.h#L50) and other layer errors stop the sequence. After rendering starts, a partial frame is possible; the host must not present it. No transaction across all layer pixels is promised, avoiding an extra full-viewport copy.

## C90 example: one fresh frame

```c
/* EN: Owner context, current root, valid target and view already supplied.
 * RU: Контекст владельца, текущий корень, растр и view уже получены. */
FVM_RasterColor white = {255, 255, 255, 255};
FVM_Result status = fvm_stage_prepare_render(context);
if (status == FVM_OK)
{
    /* EN: Paint all layers once. RU: Нарисовать все слои один раз. */
    status = fvm_stage_render_frame(context, root, &target, &view, white);
}
/* EN: Present only on success. RU: Показывать только при успехе. */
return status;
```

On host resize, allocate the new raster and recompute view; [`fvm_stage_set_viewport`](../include/flashvm/stage.h#L44) publishes logical Stage dimensions and events separately. [Implementation](../src/capi/stage_video_composite.cpp) · [SDL2 host](../frontend/common/player_impl/presentation.inc) · [Video + 3D + HUD SWF test](../examples/actionscript/swf13_stage3d_draw/README.md). The 2D test requires an AGG or Cairo build. Physical GPUs and windowing hosts require separate validation.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render_view` | function | [include/flashvm/movieclip.h:189](../include/flashvm/movieclip.h#L189) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_get_background` | function | [include/flashvm/stage.h:77](../include/flashvm/stage.h#L77) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../include/flashvm/stage.h#L118) |
| `fvm_stage_render_frame` | function | [include/flashvm/stage.h:134](../include/flashvm/stage.h#L134) |
| `fvm_stage_set_background` | function | [include/flashvm/stage.h:82](../include/flashvm/stage.h#L82) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
