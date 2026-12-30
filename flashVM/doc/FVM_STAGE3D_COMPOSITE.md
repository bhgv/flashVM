# fvm_stage3d_composite

[Русский](FVM_STAGE3D_COMPOSITE.ru.md) · [AS3 Stage3D](AVM2_STAGE3D.md) · [StageVideo composition](FVM_STAGE_VIDEO_COMPOSITE.md)

```c
#include <flashvm/path.h>
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_composite(FVM_Context *context,
    FVM_RasterSurface *dst, const FVM_Affine *view);
```

Link flashvm. After the owner finishes guest execution and prepares its render event, composite the last presented software Stage3D planes onto an existing host RGBA8 surface. Borrow the context, destination and affine for the call; never retain their pointers. Destination is straight alpha, 1..4096 pixels per side, stride at least width × 4 bytes, with caller-owned storage for stride × height. Use finite invertible stage-pixel-to-raster affine; scale, translation, rotation and shear follow the same inverse pixel-center sampling and bounds as StageVideo.

Read only the front image, not active back or selected render texture. Place at the guest plane's x/y in stage logical pixels using the front's configured width and height; nearest sampling, preserving row padding and unrelated pixels. Zero to four software planes, higher index in front. Default viewport color replaces the lower layer (output alpha 255); [configuration](FVM_STAGE3D_CONFIGURE.md) permits source-over for a standalone host. Raw readback always preserves its alpha. No live context, hidden or unconfigured plane, no present, nonfinite placement, or no covered pixels is a successful no-op. No guest code or provider reentry. Each intersecting plane gets a bounded private snapshot after geometry preflight; all snapshots must succeed before the first destination write and are released before return. It does not read GPU memory or mutate target, depth, pipeline, present serial or redraw policy.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means success/no-op. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) rejects invalid context/destination/view or unrepresentable transformed bounds. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) means source snapshot allocation failed. Other read errors propagate without any destination mutation. The host owns the frame and should clear the chosen background, composite video, composite 3D, then draw ordinary 2D objects in front. Stop on any non-success; no cross-operation transaction is promised.

See [desktop presentation](../frontend/common/player_impl/presentation.inc), [shared plane compositor](../src/capi/stage_video_composite.cpp), [real SWF pixel regression](../tests/avm2_stage3d_draw.cpp) and [original movie fixture](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as). This is a CPU reference, not a physical GPU or Adobe pixel-equivalence claim. Index order is the FlashVM contract, not an Adobe-verified order.

For a complete host frame, use the [common frame call](FVM_STAGE_RENDER_FRAME.md), which defines background, video, 3D and ordinary 2D order.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterSurface` | struct | [include/flashvm/raster.h:16](../include/flashvm/raster.h#L16) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_composite` | function | [include/flashvm/stage3d.h:51](../include/flashvm/stage3d.h#L51) |
<!-- source-links:end -->
