# fvm_stage_prepare_render

[Русский](FVM_STAGE_PREPARE_RENDER.ru.md) · [Stage and events](AVM2_SCENES_EVENTS.md)

Use this owner-thread function before capturing a fresh image of the
presented Stage. It gives ActionScript an opportunity to update the display
list after the host has decided to draw. Reuse an existing raster image
directly when compositing or shifting cached pixels.

```c
#include <flashvm/stage.h>

FVM_Result fvm_stage_prepare_render(FVM_Context *context);
```

`context` is the borrowed context that owns the movie being presented.
Keep it alive throughout the call and serialize it with other work on that
context. Link with FlashVM. The function takes no ownership and returns no
borrowed pointers.

The function delivers pending fullscreen notification, then [StageVideo availability and per-plane renderState](AVM2_STAGE_VIDEO_EVENTS.md), then one pending Stage3D context creation, then at most one [asynchronous ATF result per live Stage3D plane](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.md), then ordinary render subscribers. Pending ATF jobs rearm the update flag until drained; worker threads never call VM.

A request from `Stage.invalidate()` gathers the current weak display
subscriptions to `Event.RENDER`. The function consumes the request before
calling those listeners on the owner thread. A listener can change display
state or request another broadcast for a later presentation. The host can
then capture the updated scene and use a raster worker for the pixel work.

| Result | Meaning |
| --- | --- |
| [`FVM_OK`](../include/flashvm/flashvm.h#L44) | Delivery completed, or the current presentation had no pending AS3 render request. |
| [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) | The context is null, executing ActionScript, advancing the SWF, collecting, releasing or destroying. |
| [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) | An allocation failed during preparation or delivery. |
| Script or execution error | Listener failure or exhausted execution limits propagate to the caller. A broadcast already started is consumed. |

Use the ordinary redraw flag for scheduling. On a render between authored
frames, consume the flag, prepare the scene and capture it. Each step reports
its own result. If the scene fails to render after preparation, the host can
request another draw under its normal retry policy.

```c
#include <flashvm/movieclip.h>
#include <flashvm/stage.h>

FVM_Result refresh(FVM_Context *context, FVM_Object *root, FVM_RasterSurface *surface)
{
    int redraw;
    FVM_Result result = fvm_stage_take_update(context, &redraw);
    if (result != FVM_OK || !redraw)
    {
        return result;
    }
    result = fvm_stage_prepare_render(context);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_render(context, root, surface);
    }
    return result;
}
```

[Declaration](../include/flashvm/stage.h) ·
[Implementation](../src/capi/stage_update_c.cpp) ·
[Owner-thread test](../tests/avm2_stage_render.cpp)

For a complete frame after preparation, use the [common layer renderer](FVM_STAGE_RENDER_FRAME.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movieclip_render` | function | [include/flashvm/movieclip.h:183](../include/flashvm/movieclip.h#L183) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_take_update` | function | [include/flashvm/stage.h:121](../include/flashvm/stage.h#L121) |
<!-- source-links:end -->
