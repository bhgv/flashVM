# fvm_scene3d_clip_set_translation

[Русский](FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) · [Guide](SCENE3D_CLIP.md)

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
                                         unsigned int axis, double value);
```

[Declaration](../include/flashvm/scene3d.h#L215) · [Implementation](../src/capi/scene3d_clip_binding.cpp#L577)

C89 ABI since 0.2512. Shared by interpreter, JIT and C host.

## Purpose

Change a single translation component in an existing spatial pose, preserving the other 15 coefficients, Matrix3D identity and attachment. Writing Z (even zero) promotes the current local affine to 3D when no pose exists. Writing X/Y without a pose returns [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) for the existing 2D path.

## Parameters and result

| Parameter | Contract |
|---|---|
| context | Live context on the owner thread. |
| clip | Retained native clip in this context. |
| axis | [FVM_SCENE3D_AXIS_X](../include/flashvm/scene3d.h#L229), [FVM_SCENE3D_AXIS_Y](../include/flashvm/scene3d.h#L230) or [FVM_SCENE3D_AXIS_Z](../include/flashvm/scene3d.h#L231). |
| value | Finite pixels in the binary32 range when spatial or writing Z; rounded to binary32. |

- [FVM_OK](../include/flashvm/flashvm.h#L44): pose updated; redraw requested without waiting for a device.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): X/Y and no local spatial pose; use the existing affine path.
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid pointer, axis, type, context or lifecycle phase; spatial writes also reject nonfinite or unrepresentable numbers.
- [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46): internal allocation failure. A failed publication preserves the preceding pose and affine.

On first promotion the affine read may invoke script property coercion. Recheck the current pose after such callbacks. A numeric-only private pose remains private; writing does not activate a reverse attachment edge.

## Example

```c
FVM_Result status = fvm_scene3d_clip_set_translation(context, clip, FVM_SCENE3D_AXIS_Z, 125);
/* EN: Check status before continuing. / RU: Проверить status перед продолжением. */
```

[AS3 properties](AVM2_DISPLAYOBJECT_Z.md) · [C89 tutorial](../examples/embedding/scene3d_clip/README.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:230](../src/core/runtime.hpp#L230) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_SCENE3D_AXIS_X` | enum constant | [include/flashvm/scene3d.h:229](../include/flashvm/scene3d.h#L229) |
| `FVM_SCENE3D_AXIS_Y` | enum constant | [include/flashvm/scene3d.h:230](../include/flashvm/scene3d.h#L230) |
| `FVM_SCENE3D_AXIS_Z` | enum constant | [include/flashvm/scene3d.h:231](../include/flashvm/scene3d.h#L231) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../include/flashvm/scene3d.h#L258) |
<!-- source-links:end -->
