# fvm_scene3d_plane_prepare

[Русский](FVM_SCENE3D_PLANE_PREPARE.ru.md) · [Guide](SCENE3D_MATH.md) · [C89 tutorial](../examples/embedding/scene3d_plane/README.md)

## Prepare numeric projection rows for repeated plane queries.

From a finite local-to-world matrix and camera, select columns 0, 4 and 12 (local z=0). Row coefficients are U=X+camera.x*Z/focal, V=Y+camera.y*Z/focal, scaled_z=Z/focal, W. Stage coordinates are U/(W+scaled_z), V/(W+scaled_z). These are independent double coefficients; the source matrices use binary32. The preparation rejects a plane through the eye or collapsed screen area using the same area criterion as the original inverse point routine. A collapsed local Z axis is allowed.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_plane_prepare(const FVM_Scene3DMatrix *world,
    const FVM_Scene3DCamera *camera, FVM_Scene3DPlane *out);
```

[Declaration](../include/flashvm/scene3d.h#L390) · [Implementation](../src/capi/scene3d.cpp#L142) · [Plane structure](../include/flashvm/scene3d.h#L375)

Component: FlashVM library, C89 ABI, C++98 implementation, since 0.2517. Available without context or graphics backend, including minimal.defs. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `world` | Non-null finite initialized local-to-world matrix. |
| `camera` | Non-null camera with finite x/y and positive finite focal distance in pixels. |
| `out` | Non-null writable [FVM_Scene3DPlane](../include/flashvm/scene3d.h#L375), initialized on success. |

## Result and errors

[FVM_OK](../include/flashvm/flashvm.h#L44) on success; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for invalid pointers, nonfinite coefficients/camera or result, collapsed projected area or a plane through the eye. Failure preserves all outputs. Check the return code.

## Ownership, threads and lifetime

Inputs are borrowed only during the call; outputs belong to the caller. No context, allocation, GC, callback, event waits or retained pointer. Independent snapshots may be used concurrently; synchronize any shared storage mutations.

## Limits and example

Do not modify the prepared rows; prepare again if world or camera changes. Preparation does not test a particular ray or point, or certify visibility of an entire object. See the complete tutorial with build commands and checked output. [main.c](../examples/embedding/scene3d_plane/main.c)

## See also

[fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) · [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.md) · [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.md) · [fvm_scene3d_project](FVM_SCENE3D_PROJECT.md) · [fvm_scene3d_unproject](FVM_SCENE3D_UNPROJECT.md).


Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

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
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../include/flashvm/scene3d.h#L411) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
