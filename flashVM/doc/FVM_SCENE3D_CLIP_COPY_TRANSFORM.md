# fvm_scene3d_clip_copy_transform

[Русский](FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md) · [DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.md) · [C89 tutorial](../examples/embedding/scene3d_copy/README.md)

## Atomically copy a local Transform

Copy local matrix, spatial pose, scalar-authored scale/angle state and color from source to destination. If source is 2D, destination receives its affine and loses its former spatial pose. If source is 3D, destination gets an independent matrix with the same coefficients, not the source's Matrix3D reference. Synchronize unprojected XY for legacy rendering. Destination camera, parent, children, name and timeline are unchanged.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_copy_transform(FVM_Context *context,
                                         FVM_Object *destination,
                                         FVM_Object *source);
```

[Declaration](../include/flashvm/scene3d.h#L183) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L296) · [Shared rollback](../src/standard/transform_transaction.hpp).

FlashVM library, since 0.2515, C89 ABI. C++98 native implementation; no GPU.

## Parameters

| Parameter | Contract |
|---|---|
| context | Live VM context, owner thread. |
| destination | Retained native clip/Stage in context, not a class prototype. |
| source | Retained native clip/Stage in the same context, not a class prototype. Equal pointers are a no-op. |

## Result and errors

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): all parameters published; ordinary copies request redraw.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid, foreign object, prototype or invalid numeric state.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): allocation failure while staging copies or managed objects.
- Other source-geometry read failures, including [`FVM_EXCEPTION`](../include/flashvm/flashvm.h#L50), propagate to the caller.

A failure preserves both destination property maps and the old Matrix3D reverse edge. Explicit source-getter callback side effects occur **before** the transaction and are retained. No guest callbacks run after opening the transaction.

## Ownership, threads and lifetime

The implementation roots both objects and uses a native barrier. Retain the live arguments until return; keep normal roots/pins when retaining pointers across collection. Color and matrix are copied. The 3D signed scale and authored angle state are preserved; the previous destination matrix becomes independent only on success. A self-copy changes nothing, including matrix identity and the pending redraw.

## Example

```c
/* Both clips are retained in the same context. / Оба клипа удерживаются. */
fvm_scene3d_clip_set_translation(context, source, FVM_SCENE3D_AXIS_Z, 80);
if (fvm_scene3d_clip_copy_transform(context, destination, source) == FVM_OK)
{
    /* destination now has its own spatial pose. / У цели своя поза. */
}
```

See the complete checked [main.c](../examples/embedding/scene3d_copy/main.c).

## Limits

No projected pixels are drawn; no ancestor/child colors are changed. Preserving the destination's local camera is an explicit current implementation policy, pending additional Flash compatibility evidence. The legacy [affine operation](../include/flashvm/execution.h) [`fvm_exec_clip_copy_transform`](../include/flashvm/execution.h#L84) remains available to AVM1/SWF 9.

## See also

[set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md) · [get_matrix3d](FVM_SCENE3D_CLIP_GET_MATRIX3D.md) · [camera](FVM_SCENE3D_CLIP_SET_PROJECTION.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_EXCEPTION` | enum constant | [include/flashvm/flashvm.h:50](../include/flashvm/flashvm.h#L50) |
| `fvm_exec_clip_copy_transform` | function | [include/flashvm/execution.h:84](../include/flashvm/execution.h#L84) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:231](../include/flashvm/scene3d.h#L231) |
| `fvm_scene3d_clip_copy_transform` | function | [include/flashvm/scene3d.h:183](../include/flashvm/scene3d.h#L183) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../include/flashvm/scene3d.h#L258) |
<!-- source-links:end -->
