# fvm_stage3d_lose

[Русский](FVM_STAGE3D_LOSE.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [Native device loss](FVM_GRAPHICS_DEVICE_LOSE.md)

Notify the VM of loss of one managed plane's live graphics device. This host C extension models software-device loss or supports a future hardware driver adapter; it is not a guest ActionScript API.

## Synopsis

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_lose(FVM_Context *context, unsigned int index);
```

Library: flashvm.

## Parameters, order and ownership

- context: borrowed live context, owner thread only outside execution, import, advance, GC, render callbacks and provider callbacks.
- index: zero through current plane count minus one; see [configuration](FVM_STAGE3D_CONFIGURE.md). At zero planes all indices are invalid.

If a device exists, request redraw, invoke [fvm_graphics_device_lose](FVM_GRAPHICS_DEVICE_LOSE.md), release the native device and its surfaces, programs, textures, buffers and bindings. The previous Context3D wrapper and its resources stay stale even with retained AS3 references. Stage3D identity, x/y, visible and host policy survive. Other planes are untouched.

Cancel pending requests for the lost generation and replace them with one recreation request. No synchronous guest code executes. The VM owner later invokes [fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.md); the round-robin queue creates a new independent empty Context3D and delivers context3DCreate, or error if allocation fails. AS3 must reconfigure its surfaces and upload resources again. Until then [fvm_stage3d_info](FVM_STAGE3D_INFO.md) and [fvm_stage3d_readback](FVM_STAGE3D_READBACK.md) report the missing live context.

## Returns

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): loss handled, recreation queued.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): null context, invalid index or forbidden phase.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49): no live device; leaves the recreation queue unchanged. Repeating the call before a new device exists does not add another event.
- Other native errors propagate; a redraw request may remain set.

## C90 example

```c
/* EN: On the VM owner, not inside a GPU callback.
 * RU: У владельца VM, не в callback GPU. */
FVM_Result status = fvm_stage3d_lose(context, 0U);
if (status == FVM_OK)
{
    /* EN: A later owner render boundary delivers creation.
     * RU: Новое создание доставляется на следующей границе вывода. */
}
```

The [real SWF and runner](../examples/actionscript/swf13_stage3d/README.md) exercise loss between events, stale-object rejection and recreation in interpreter/JIT. Currently CPU only; a physical driver must marshal its notice to the VM owner, not enter the VM from an arbitrary thread or invoke this API from a provider callback. [Implementation](../src/capi/stage3d_c.cpp) · [Lifecycle](../src/avm2/stage3d_objects.cpp).

### Repeated loss of an independent plane

The additional `Stage3DDrawMovie.as` fixture configures three planes. The lower plane presents a blue front once, the upper presents red then selects an active 4×4 RTT with D24S8; the third creates no device. The owner loses only the upper plane 16 times. Exact RGBA, stable upper Stage3D identity and placement, rejection of the old Context3D and Texture on the new generation, isolation of the lower plane, live resource accounting across GC and precisely one recreation event per cycle are checked. Reload with active RTT destroys the old fronts. This stresses the CPU owner, not a concurrent GPU driver.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:197](../include/flashvm/graphics_device.h#L197) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_lose` | function | [include/flashvm/stage3d.h:110](../include/flashvm/stage3d.h#L110) |
| `fvm_stage3d_readback` | function | [include/flashvm/stage3d.h:34](../include/flashvm/stage3d.h#L34) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
<!-- source-links:end -->
