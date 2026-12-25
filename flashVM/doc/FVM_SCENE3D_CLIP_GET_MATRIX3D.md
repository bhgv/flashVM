# fvm_scene3d_clip_get_matrix3d

[Русский](FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_get_matrix3d(FVM_Context *context, FVM_Object *clip,
                                       FVM_Object **out);
```

[Declaration / Объявление](../include/flashvm/scene3d.h#L165) · [Implementation / Реализация](../src/capi/scene3d_clip_binding.cpp#L291)

C89 ABI since FlashVM 0.2511; no graphics backend required.

## Purpose

Read the exact managed Matrix3D currently stored on a native clip. A numeric-only
pose becomes live on its first successful access without changing its affine
fallback. Returns a borrowed pointer, not a duplicate. Numeric get_pose still
copies 16 coefficients without establishing ownership.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context, owner thread. |
| clip | Retained native clip in context. |
| out | Writable result pointer; unchanged on failure or absence. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): *out is the live bound object; future calls return the same object until replacement.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): no spatial pose.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid pointer, type/context, lifecycle phase or inconsistent state.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): allocation failed internally.

No device wait, script callback or redraw request. The clip retains the matrix;
the matrix retains the clip until detached. Pin the returned reference before
losing the clip or allowing collection; all managed references are context-local.

## Example

```c
FVM_Object *matrix = 0;
FVM_Result status = fvm_scene3d_clip_get_matrix3d(context, clip, &matrix);
if (status == FVM_OK) {
    /* Use matrix on this thread while retained by clip. */
}
```

[AS3 property](AVM2_TRANSFORM_MATRIX3D.md) ·
[Numeric copy](FVM_SCENE3D_CLIP_GET_POSE.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:165](../include/flashvm/scene3d.h#L165) |
<!-- source-links:end -->
