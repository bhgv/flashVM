# fvm_scene3d_compose

[Русский](FVM_SCENE3D_COMPOSE.ru.md) · [Guide](SCENE3D_MATH.md) · [Runnable tutorial](../examples/embedding/scene3d_pick/README.md)

## Compose a parent and a local transform

Produce parent times local in column-major homogeneous coordinates. Points are transformed in local space first and then by parent. No decomposition or perspective division is performed.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_compose(const FVM_Scene3DMatrix *parent, const FVM_Scene3DMatrix *local,
                                       FVM_Scene3DMatrix *out);
```

[Declaration](../include/flashvm/scene3d.h#L50) · [Implementation](../src/capi/scene3d.cpp#L81)

Component: FlashVM library (C89 ABI, C++98 implementation), available since 0.2507, including minimal.defs. No VM context or graphics backend required. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `parent` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) mapping parent to world. |
| `local` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) mapping child to parent. |
| `out` | Writable [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). May equal parent or local, or both. |

## Result and errors

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) on null pointers, nonfinite coefficients or overflow of the product. Singular matrices are allowed. Failure leaves the entire outputs unchanged. Check the return code before using results.

## Ownership, threads and lifetime

Inputs are borrowed only until return; outputs belong to the caller. There is no allocation, GC, callback, waiting for events or retained pointer. Calls on independent storage may run concurrently; the caller synchronizes shared data mutations. No cancellation protocol is needed.

## Example and limits

In the tutorial, compose the tilted local plane with the translated parent before projecting its point. Reversing the arguments changes the result.

See the [complete C89 tutorial](../examples/embedding/scene3d_pick/README.md) for build commands and checked output. This is a numeric ABI; DisplayObject attachment, rendering and input dispatch are not implemented yet.

## See also

[from_affine](FVM_SCENE3D_FROM_AFFINE.md) · [relative](FVM_SCENE3D_RELATIVE.md) · [project](FVM_SCENE3D_PROJECT.md) · [unproject](FVM_SCENE3D_UNPROJECT.md)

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
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:50](../include/flashvm/scene3d.h#L50) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
