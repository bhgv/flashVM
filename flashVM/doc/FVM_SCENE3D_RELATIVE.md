# fvm_scene3d_relative

[Русский](FVM_SCENE3D_RELATIVE.ru.md) · [Guide](SCENE3D_MATH.md) · [Runnable tutorial](../examples/embedding/scene3d_pick/README.md)

## Calculate a relative spatial transform

Map source-local coordinates to target-local coordinates when both inputs refer to the same world. The returned matrix is inverse(target) times source. This is a transform, not a projected Stage point.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_relative(const FVM_Scene3DMatrix *source, const FVM_Scene3DMatrix *target,
                                        FVM_Scene3DMatrix *out);
```

[Declaration](../include/flashvm/scene3d.h#L60) · [Implementation](../src/capi/scene3d.cpp#L94)

Component: FlashVM library (C89 ABI, C++98 implementation), available since 0.2507, including minimal.defs. No VM context or graphics backend required. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `source` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) mapping source to world. |
| `target` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) mapping target to that same world. Must be invertible. |
| `out` | Writable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). May alias either input. |

## Result and errors

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) on null pointers, nonfinite coefficients, failure to invert target or a nonfinite result. A singular source alone is not an error. Ill-conditioned matrices are subject to numerical precision limits. Failure leaves the entire outputs unchanged. Check the return code before using results.

## Ownership, threads and lifetime

Inputs are borrowed only until return; outputs belong to the caller. There is no allocation, GC, callback, waiting for events or retained pointer. Calls on independent storage may run concurrently; the caller synchronizes shared data mutations. No cancellation protocol is needed.

## Example and limits

In the tutorial, the composed world matrix relative to the parent recovers the original tilted local transform up to binary32 precision.

See the [complete C89 tutorial](../examples/embedding/scene3d_pick/README.md) for build commands and checked output. This is a numeric ABI; DisplayObject attachment, rendering and input dispatch are not implemented yet.

## See also

[from_affine](FVM_SCENE3D_FROM_AFFINE.md) · [compose](FVM_SCENE3D_COMPOSE.md) · [project](FVM_SCENE3D_PROJECT.md) · [unproject](FVM_SCENE3D_UNPROJECT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:60](../include/flashvm/scene3d.h#L60) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
