# fvm_stage_set_display_scale

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.md). The FP15 limits apply per axis and belong to one context.

[Русский](FVM_STAGE_SET_DISPLAY_SCALE.ru.md) · [R30](SWF29_SUBSET.md#scale) · [API](API_INDEX.md)

```c
FVM_Result fvm_stage_set_display_scale(FVM_Context *context, double density, double zoom);
```

Call on the idle owner thread before loading or between frames. The borrowed context retains two independent positive finite ratios, initially 1. The host supplies physical pixels per logical unit at normal zoom and the browser zoom factor. Pass 1 for browser zoom on desktop. Use [fvm_stage_set_viewport](../include/flashvm/stage.h#L44) for logical resize and [fvm_host_stage_transform](FVM_HOST_STAGE_TRANSFORM.md) for placement and input. This call leaves those coordinates unchanged.

```c
/* EN: 150% display density and 125% browser zoom, once per change. */
FVM_Result status = fvm_stage_set_display_scale(context, 1.5, 1.25);
```

For each [opted-in layer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) the CPU backend multiplies its original width and height by the selected factors and rounds once to nearest, ties upward, minimum one pixel. A 4 by 3 layer requesting both becomes 8 by 6. Repeated changes never compound rounding. Unchanged extents preserve pixels and texture bindings. A changed extent replaces the front, back, sample colors and optional D24S8 as a fresh configuration would. Texture data and programs remain owned by the same device.

[FVM_OK](../include/flashvm/flashvm.h#L44) means either no change or successful publication. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers an invalid context, execution reentry, nonpositive/nonfinite ratios or a scaled extent outside device limits. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) may indicate allocation failure or the per-device budget. Before publication a failure frees all pending storage and preserves every layer and both ratios. During preparation old and replacement buffers coexist. No storage is returned to the caller.

Publication requests a redraw. Only changed browser zoom sends a synchronous, nonbubbling browserZoomChange to an existing Stage. Listeners can observe the updated dimensions. As with other synchronous events, their failures propagate after publication. No scale changes are accepted from callbacks. A new Context3D has no inherited resolution flags.

[Declaration](../include/flashvm/stage.h) · [Implementation](../src/capi/stage3d_c.cpp) · [Reservation](../src/capi/graphics_depth.c) · [Executable example](../tests/avm2_stage3d_zoom.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `fvm_host_stage_transform` | function | [include/flashvm/host.h:38](../include/flashvm/host.h#L38) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
| `fvm_stage_set_viewport` | function | [include/flashvm/stage.h:44](../include/flashvm/stage.h#L44) |
<!-- source-links:end -->
