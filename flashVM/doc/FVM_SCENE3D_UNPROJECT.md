# fvm_scene3d_unproject

[Русский](FVM_SCENE3D_UNPROJECT.ru.md) · [Guide](SCENE3D_MATH.md) · [Runnable tutorial](../examples/embedding/scene3d_pick/README.md)

## Recover a point on the local plane

Intersect the ray from the eye through Stage pixel (x,y) with the transformed plane z=0. Solve for local x and y before perspective division. This supplies coordinates for a future hit-test pipeline; it does not determine whether an object's paint covers that point.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_unproject(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                         double x, double y, double *out_x, double *out_y);
```

[Declaration](../include/flashvm/scene3d.h#L84) · [Implementation](../src/capi/scene3d.cpp#L122)

Component: FlashVM library (C89 ABI, C++98 implementation), available since 0.2507, including minimal.defs. No VM context or graphics backend required. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `world` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21), mapping the local plane to world. |
| `camera` | Initialized [`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29), finite center x/y and positive finite focal distance, all in pixels. |
| `x, y` | Finite double Stage pixel coordinates, including points beyond viewport bounds. |
| `out_x, out_y` | Non-null distinct writable doubles for local pixel coordinates on z=0. Either may alias a camera field. |

## Result and errors

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers or camera, nonfinite input or result, a collapsed plane, a plane through the eye, a singular or numerically unstable plane intersection, or an intersection at/behind the eye. The full 4x4 matrix need not be invertible: a collapsed Z dimension may preserve an invertible local XY plane. Failure leaves the entire outputs unchanged. Check the return code before using results.

## Ownership, threads and lifetime

Inputs are borrowed only until return; outputs belong to the caller. There is no allocation, GC, callback, waiting for events or retained pointer. Calls on independent storage may run concurrently; the caller synchronizes shared data mutations. No cancellation protocol is needed.

## Example and limits

The tutorial passes the previously projected pixel to unproject with the same world matrix and camera. It recovers (25,10) within its numerical tolerance.

See the [complete C89 tutorial](../examples/embedding/scene3d_pick/README.md) for build commands and checked output. This is a numeric ABI; DisplayObject attachment, rendering and input dispatch are not implemented yet.

## See also

[from_affine](FVM_SCENE3D_FROM_AFFINE.md) · [compose](FVM_SCENE3D_COMPOSE.md) · [relative](FVM_SCENE3D_RELATIVE.md) · [project](FVM_SCENE3D_PROJECT.md)

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization, bounds and hit testing are not yet enabled.


Since 0.2517 repeated local z=0 queries can use the [prepared plane](FVM_SCENE3D_PLANE_PREPARE.md), [mapping](FVM_SCENE3D_PLANE_PROJECT.md), [inverse ray](FVM_SCENE3D_PLANE_UNPROJECT.md) and [rectangle bounds](FVM_SCENE3D_PLANE_BOUNDS.md). The original computation order of this API is unchanged.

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
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
