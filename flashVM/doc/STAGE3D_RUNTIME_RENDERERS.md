# Stage3D renderer selection at runtime

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md)

[Русский](STAGE3D_RUNTIME_RENDERERS.ru.md) · [GPU implementation](STAGE3D_GLES.md) · [API index](API_INDEX.md)

[BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.md) · [fvm_stage3d_mesh_renderer_info](FVM_STAGE3D_MESH_RENDERER_INFO.md)

The IDE viewer has its own offscreen device. A change to the default applies on the next redraw. Both solid and wireframe modes use the retained GLES preview when admitted. Bones and vector fallback use Graphics. The viewer reports the path of the last batch.

The normal desktop build contains the CPU reference and (on supported platforms) the dynamically loaded EGL/GLES 3 provider. It does not choose between those providers during compilation.

```sh
flashvm --list-renderers
flashvm --renderer auto movie.swf
flashvm --renderer cpu movie.swf
flashvm --renderer gles3 movie.swf
flashvm --renderer gles3-software movie.swf
```

| Mode | Policy |
|---|---|
| auto | Verified hardware GLES if available, otherwise CPU. Default. |
| cpu | FlashVM CPU, no GPU discovery. |
| gles3 | Explicit hardware GLES; reject startup if the probe finds no hardware. |
| gles3-software | Allow software GL, for example Mesa llvmpipe; CPU fallback if unavailable. |

The probe executes shaders and checks readback. A present driver library alone is insufficient. Individual unsupported batches still use reference CPU rendering; strict startup does not mean every draw is accelerated. Extended remains CPU; opt-in Standard permits explicit diagnostic GLES with per-draw CPU fallback. Currently there is only one GPU rendering provider (EGL/GLES3, possibly supplied by ANGLE); no separate Vulkan, D3D, bgfx or multi-adapter selector is claimed.

## C embedding API

```c
#include <flashvm/stage3d_renderer.h>

FVM_Stage3DRendererInfo probe;
int policy;
probe.struct_size = sizeof(probe);
fvm_stage3d_probe_renderer(FVM_STAGE3D_ALLOW_SOFTWARE_GL, &probe);
/* Inspect probe.gles, probe.hardware, probe.renderer and probe.status. */
fvm_stage3d_set_renderer(vm, FVM_STAGE3D_AUTO);
fvm_stage3d_get_renderer(vm, &policy);

/* After context3DCreate, on the idle owning thread: */
fvm_stage3d_switch_renderer(vm, 0, FVM_STAGE3D_CPU);
fvm_stage3d_renderer_info(vm, 0, &probe);
```

`probe_renderer` needs no VM or SWF. Call with CPU or ALLOW_SOFTWARE_GL to discover the two providers. Initialize struct_size; invalid parameters leave output unchanged. `set_renderer` affects future AUTO requests; explicit guest software remains respected. `get_renderer` returns the future policy. `switch_renderer` is a host override for one existing plane; it changes only the local provider, retains CPU-side buffers, textures, programs and counters, and leaves other planes and queued policies unchanged. No live plane returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). A failed explicit GLES probe returns [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) without changing the old renderer. Extended cannot switch to GL; Standard accepts CPU or ALLOW_SOFTWARE_GL only. Hardware-only profile matches cannot switch to CPU. Do not call these VM operations inside a guest callback.

The [tests](../tests/avm2_stage3d_models.cpp) compare complete CPU and GLES colour/depth frames and switch the same context in place. The physical GPU acceptance matrix remains separate from the software Mesa test.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_STAGE3D_ALLOW_SOFTWARE_GL` | macro / define | [include/flashvm/stage3d_renderer.h:16](../include/flashvm/stage3d_renderer.h#L16) |
| `FVM_STAGE3D_AUTO` | macro / define | [include/flashvm/stage3d_renderer.h:14](../include/flashvm/stage3d_renderer.h#L14) |
| `FVM_STAGE3D_CPU` | macro / define | [include/flashvm/stage3d_renderer.h:15](../include/flashvm/stage3d_renderer.h#L15) |
| `fvm_stage3d_get_renderer` | function | [include/flashvm/stage3d_renderer.h:55](../include/flashvm/stage3d_renderer.h#L55) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_probe_renderer` | function | [include/flashvm/stage3d_renderer.h:52](../include/flashvm/stage3d_renderer.h#L52) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
| `fvm_stage3d_switch_renderer` | function | [include/flashvm/stage3d_renderer.h:65](../include/flashvm/stage3d_renderer.h#L65) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
