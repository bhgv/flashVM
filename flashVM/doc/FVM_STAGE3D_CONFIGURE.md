# fvm_stage3d_configure

[Русский](FVM_STAGE3D_CONFIGURE.ru.md) · [Read policy](FVM_STAGE3D_GET_CONFIG.md) · [Architecture](AVM2_STAGE3D.md) · [Composition](FVM_STAGE3D_COMPOSITE.md)

Select the number of software Stage3D planes and their compositing policy for a VM context. This is a FlashVM C ABI embedding extension, not an Adobe ActionScript method.

## Synopsis

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_configure(FVM_Context *context, unsigned int count, int alpha);
```

Library: flashvm.

## Parameters, order and lifetime

- context: borrowed live VM context. Owner thread only, outside script execution, import, SWF advance, GC callbacks and destruction. No concurrent use.
- count: zero through [`FVM_STAGE3D_MAX_PLANES`](../include/flashvm/stage3d.h#L55) (4), inclusive. Initial embedding policy is [`FVM_STAGE3D_DEFAULT_PLANES`](../include/flashvm/stage3d.h#L56) (1). Zero means an empty fixed stage3Ds vector and no composition. Desktop player explicitly selects four before SWF load.
- alpha: 0 — opaque viewport (default), 1 — source-over for standalone hosts. Affects host-frame composition only, not front/readback alpha, target colors or shaders.

Lower indices paint first. Shrinking cancels requests and releases native devices immediately, making removed guest handles stale. Surviving indices retain identity. Growing only admits new indices: objects are created lazily when reading stage3Ds, and devices when servicing requests. Old vectors are snapshots; removed handles never revive. Reapplying the current configuration is a no-op. Changes request a host redraw without executing AS3. Policy survives successful movie replacement, which retires all prior planes. The context pointer is not retained.

## Returns

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): accepted, including no-op.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): null/invalid context, count/alpha, or forbidden lifecycle phase. Policy and devices are unchanged.
- Other redraw request errors propagate before configuration changes.

## C90 example

After creating the context and before loading your SWF, admit two planes with alpha:

```c
/* EN: Owner context already created. RU: Контекст уже создан владельцем. */
FVM_Result status = fvm_stage3d_configure(context, 2U, 1);
if (status != FVM_OK)
{
    /* EN: Handle error before loading. RU: Обработать ошибку до загрузки. */
    return status;
}
```

The [runnable SWF scenario and build instructions](../examples/actionscript/swf13_stage3d_draw/README.md) exercise this call in both engines. The 32 MiB logical budget per CPU device is not process RSS; four devices can use up to 128 MiB of logical resources plus snapshots, VM and other overhead. GPU and exact historical index order are not accepted yet. [Implementation](../src/capi/stage3d_c.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_configure` | function | [include/flashvm/stage3d.h:71](../include/flashvm/stage3d.h#L71) |
| `FVM_STAGE3D_DEFAULT_PLANES` | macro / define | [include/flashvm/stage3d.h:56](../include/flashvm/stage3d.h#L56) |
| `FVM_STAGE3D_MAX_PLANES` | macro / define | [include/flashvm/stage3d.h:55](../include/flashvm/stage3d.h#L55) |
<!-- source-links:end -->
