# fvm_scene3d_plane_bounds

[Русский](FVM_SCENE3D_PLANE_BOUNDS.ru.md) · [Guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_plane/README.md)

## Bound a visible local rectangle on Stage.

Project all four corners of a closed local rectangle. With the entire rectangle in front of the eye, linear fractional coordinates attain their extrema at the corners. All four must pass the visibility test. A rectangle crossing or numerically near the eye cannot be assigned a reliable finite unclipped extent by this operation.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_bounds(const FVM_Scene3DPlane *plane,
    const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Declaration](../include/flashvm/scene3d.h#L427) · [Implementation](../src/capi/scene3d.cpp#L181) · [Plane structure](../include/flashvm/scene3d.h#L375)

Component: FlashVM library, C89 ABI, C++98 implementation, since 0.2517. Available without context or graphics backend, including minimal.defs. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `plane` | Non-null snapshot previously prepared and not modified. |
| `local` | Non-null finite [FVM_PathBounds](../include/flashvm/path.h#L50) (x_min <= x_max, y_min <= y_max) in local pixels; zero width/height is allowed. |
| `out` | Non-null writable [FVM_PathBounds](../include/flashvm/path.h#L50) in Stage pixels; may alias local. |

## Result and errors

[FVM_OK](../include/flashvm/flashvm.h#L44) on success. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) if every corner lies on/behind the eye. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid input, eye crossing, ambiguous near-eye values or overflow. All errors leave the result untouched. Failure preserves all outputs. Check the return code.

## Ownership, threads and lifetime

Inputs are borrowed only during the call; outputs belong to the caller. No context, allocation, GC, callback, event waits or retained pointer. Independent snapshots may be used concurrently; synchronize any shared storage mutations.

## Limits and example

These are bounds of a rectangle, not necessarily tight bounds of an arbitrary path, stroke, bitmap, mask or display subtree. No stage-edge clipping or near-plane polygon clipping yet. See the complete tutorial with build commands and checked output. [main.c](../examples/embedding/scene3d_plane/main.c)

## See also

[fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.md) · [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).


For a forward-only query that permits a degenerate visible plane, use [fvm_scene3d_project_bounds](FVM_SCENE3D_PROJECT_BOUNDS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../include/flashvm/scene3d.h#L411) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_project_bounds` | function | [include/flashvm/scene3d.h:457](../include/flashvm/scene3d.h#L457) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
