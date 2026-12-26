# fvm_scene3d_project

[Русский](FVM_SCENE3D_PROJECT.ru.md) · [Guide](SCENE3D_MATH.md) · [Runnable tutorial](../examples/embedding/scene3d_pick/README.md)

## Project a local point to Stage pixels

Transform a point (x,y,z,1) by world, then apply the centered perspective camera. For homogeneous (X,Y,Z,W), the divisor is W+Z/focal. A point on or behind the eye, including numerically indistinguishable distances from it, is rejected. This function does not clip geometry to viewport bounds.

## Syntax

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project(const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
                                       double x, double y, double z, double *out_x, double *out_y);
```

[Declaration](../include/flashvm/scene3d.h#L72) · [Implementation](../src/capi/scene3d.cpp#L107)

Component: FlashVM library (C89 ABI, C++98 implementation), available since 0.2507, including minimal.defs. No VM context or graphics backend required. All parameters are required.

## Parameters

| Parameter | Contract |
|---|---|
| `world` | Finite initialized [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) mapping local to world. |
| `camera` | Initialized [`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29), x/y center in Stage pixels, positive finite focal distance in pixels. |
| `x, y, z` | Finite double local point coordinates in pixels. |
| `out_x, out_y` | Non-null distinct writable doubles for Stage pixels. Either may point to a camera field; camera is copied before outputs are written. |

## Result and errors

Success returns [`FVM_OK`](../include/flashvm/flashvm.h#L44). Returns [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers/coincident outputs, invalid camera or point, nonfinite coefficients/result or a point at/behind the eye. Off-stage but visible points succeed. Failure leaves the entire outputs unchanged. Check the return code before using results.

## Ownership, threads and lifetime

Inputs are borrowed only until return; outputs belong to the caller. There is no allocation, GC, callback, waiting for events or retained pointer. Calls on independent storage may run concurrently; the caller synchronizes shared data mutations. No cancellation protocol is needed.

## Example and limits

The tutorial projects (25,10,0) on a tilted plane and obtains approximately (58.333,38.889). Forward projection does not require the matrix to be invertible.

See the [complete C89 tutorial](../examples/embedding/scene3d_pick/README.md) for build commands and checked output. This is a numeric ABI; DisplayObject attachment, rendering and input dispatch are not implemented yet.

## See also

[from_affine](FVM_SCENE3D_FROM_AFFINE.md) · [compose](FVM_SCENE3D_COMPOSE.md) · [relative](FVM_SCENE3D_RELATIVE.md) · [unproject](FVM_SCENE3D_UNPROJECT.md)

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
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
