# fvm_scene3d_project_fill_path_device

[Русский](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) · [Numeric path API](FVM_SCENE3D_PROJECT_FILL_PATH.md) · [C89 tutorial](../examples/embedding/scene3d_path_device/README.md)

## Purpose

Apply the host transform after perspective projection while expressing it in homogeneous numerators before clipping and subdivision. The depth threshold is unchanged; curve tolerance and viewport are in device coordinates. The affine need not be invertible.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_fill_path_device(
    const FVM_Scene3DMatrix *world, const FVM_Scene3DCamera *camera,
    const FVM_Affine *stage_to_device, const FVM_Path *local,
    const FVM_PathBounds *viewport, double near_depth,
    double tolerance, unsigned long max_work, FVM_Path **out);
```

[Declaration](../include/flashvm/scene3d.h#L580) · [C implementation](../src/capi/scene3d.cpp#L289) · [Regression](../tests/avm2_scene3d_path.cpp)

## Parameters and result

All parameters follow [fvm_scene3d_project_fill_path](FVM_SCENE3D_PROJECT_FILL_PATH.md), except:

| Parameter | Contract |
|---|---|
| stage_to_device | Non-null finite [FVM_Affine](../include/flashvm/path.h#L39), applied after the camera. |
| viewport | Bounds in device coordinates within the [FVM_Path](../src/capi/path_c.cpp#L33) coordinate limits. |
| tolerance | Curve tolerance in device units. |

Given original numerators X,Y and denominator d, compute X' = xx*X + xy*Y + x0*d, Y' = yx*X + yy*Y + y0*d. d is unchanged. The caller owns the new path on success; out remains unchanged on failure. Result codes, work bound, curve approximation and fill rule follow the base API.

C89 ABI, C++98 core. Does not require a VM context or graphics device. Used by [Stage solid-fill rendering](AVM2_SPATIAL_RENDER.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `FVM_PathBounds` | struct | [include/flashvm/path.h:50](../include/flashvm/path.h#L50) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `fvm_scene3d_project_fill_path_device` | function | [include/flashvm/scene3d.h:580](../include/flashvm/scene3d.h#L580) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
