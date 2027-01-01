# Context3D.configureBackBuffer (FP11.0 / SWF13)

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.md). The FP15 limits apply per axis and belong to one context.

[Русский](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) · [Stage3D](AVM2_STAGE3D.md) ·
[Multisample contract](GRAPHICS_MULTISAMPLE.md) ·
[Source-built tutorial](../examples/actionscript/swf13_stage3d_multisample/README.md)

```actionscript
context.configureBackBuffer(width:int, height:int, antiAlias:int,
                            enableDepthAndStencil:Boolean = true,
                            wantsBestResolution:Boolean = false,
                            wantsBestResolutionOnBrowserZoom:Boolean = false):void
```

| Argument | Reference implementation |
| --- | --- |
| width, height | Positive dimensions up to 4096 pixels, additionally bounded by the 32 MiB logical device budget, including resources. |
| antiAlias | 0 = ordinary single sample; 2, 4 or 8 = independent sample-rate color, depth and stencil. Other values raise Error, including 1 and 16. |
| enableDepthAndStencil | True (default) allocates D24S8 per sample. False allocates only color. |
| wantsBestResolution | FP11.4 / SWF17. Use Stage.contentsScaleFactor. |
| wantsBestResolutionOnBrowserZoom | FP15 / SWF26. Track Stage.browserZoomFactor until the next successful configuration. |

The supported argument count is 3–4 before FP11.4, 3–5 through FP14 and 3–6 from FP15. At FP15, read-only Context3D.backBufferWidth and backBufferHeight report physical pixels, initially zero, even when a texture is selected. Event.BROWSER_ZOOM_CHANGE is the string browserZoomChange. See [fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.md).

Call from the owner thread on a live Context3D. A successful configuration
replaces back and front, resets the pipeline and ends any active texture
scope. Invalid dimensions or sample counts, insufficient device memory and
execution work denial do not replace the previous surfaces. For P pixels
and N samples, charge 8P for resolved back/front, 4PN extra for sample colors
when N > 1, and 4PN if depth/stencil is enabled. Clear charges the resolved
color plus all retained samples, or the selected auxiliary sample bytes,
before mutation. Drawing and resolve are metered by the common CPU rasterizer.

clear, drawTriangles, drawToBitmapData and present retain the historical
single resolved RGBA8 interface. Successive draws share the individual
samples; [render-to-texture](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) independently accepts 0/2/4/8, and returning
to the backbuffer does not reduce its sample count. No hardware MSAA or
Adobe-identical sample pattern is asserted.

Implementation: [guest adapter](../src/avm2/stage3d_calls.cpp),
[fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.md),
[fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md),
[fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md).

The guest path and C++98 runner are syntax-checked; execution of the
source-built SWF13 on interpreter/JIT requires ASC and remains pending.

[AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#configureBackBuffer()) · [Stage](https://airsdk.dev/reference/actionscript/3.0/flash/display/Stage.html) · [SDK ABC](https://github.com/nexussays/playerglobal) — FP11.3 4/1, FP11.4–14 5/2, FP15–20 6/3 (parameters/optional).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
<!-- source-links:end -->
