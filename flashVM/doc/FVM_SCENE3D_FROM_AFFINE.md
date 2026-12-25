# fvm_scene3d_from_affine

[Русский](FVM_SCENE3D_FROM_AFFINE.ru.md) · [Guide](SCENE3D_MATH.md) · [Runnable tutorial](../examples/embedding/scene3d_pick/README.md)

## Embed a two-dimensional transform

Use this conversion when a spatial hierarchy contains an ordinary 2D transform. It preserves translation, scale, rotation, reflection and skew in XY, leaves Z unchanged, and initializes a homogeneous affine matrix. It does not project the coordinates.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_from_affine(const FVM_Affine *affine, FVM_Scene3DMatrix *out);
```

[Declaration](../include/flashvm/scene3d.h#L43) · [Implementation](../src/capi/scene3d.cpp#L70)

Component: FlashVM library (C89 ABI, C++98 implementation), available since 0.2507, including minimal.defs. No VM context or graphics backend required. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `affine` | Pointer to an initialized finite [`FVM_Affine`](../include/flashvm/path.h#L39) (xx, yx, xy, yy are dimensionless; x0 and y0 are pixel offsets). Non-null. |
| `out` | Writable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21), distinct from the affine input. All sixteen coefficients are replaced on success. |

## Result and errors

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for a null pointer or a coefficient that cannot be represented as a finite binary32 number. A singular affine matrix is permitted. Failure leaves the entire outputs unchanged. Check the return code before using results.

## Ownership, threads and lifetime

Inputs are borrowed only until return; outputs belong to the caller. There is no allocation, GC, callback, waiting for events or retained pointer. Calls on independent storage may run concurrently; the caller synchronizes shared data mutations. No cancellation protocol is needed.

## Example and limits

In the tutorial, the parent affine translates by (10,20). After embedding, its Z translation can be set separately in values[14].

See the [complete C89 tutorial](../examples/embedding/scene3d_pick/README.md) for build commands and checked output. This is a numeric ABI; DisplayObject attachment, rendering and input dispatch are not implemented yet.

## See also

[compose](FVM_SCENE3D_COMPOSE.md) · [relative](FVM_SCENE3D_RELATIVE.md) · [project](FVM_SCENE3D_PROJECT.md) · [unproject](FVM_SCENE3D_UNPROJECT.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:43](../include/flashvm/scene3d.h#L43) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
