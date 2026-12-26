# fvm_scene3d_project_bounds

[Русский](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) · [Prepared plane](FVM_SCENE3D_PLANE_PREPARE.md)

Forward-project a local z=0 rectangle. Unlike preparation for ray inversion, this permits a degenerate visible plane, including a projection onto a line.

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_project_bounds(const FVM_Scene3DMatrix *world,
                                      const FVM_Scene3DCamera *camera,
                                      const FVM_PathBounds *local, FVM_PathBounds *out);
```

[Declaration](../include/flashvm/scene3d.h#L457) · [Implementation](../src/capi/scene3d.cpp#L193) · [Test](../tests/avm2_scene3d_plane.cpp)

| Parameter | Contract |
|---|---|
| world | Finite column-major 4×4 matrix. |
| camera | Finite center and positive focal length. |
| local | Finite ordered local rectangle bounds. |
| out | Writable [FVM_PathBounds](../include/flashvm/path.h#L50); may alias local. |

[FVM_OK](../include/flashvm/flashvm.h#L44) means all corners are reliably in front of the eye; output is their AABB. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): all corners behind or on the eye plane. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): invalid numbers, matrix, camera or eye crossing/numerically unsafe projection. No output change on failure. No allocation, context or callbacks.

This bounds a rectangle; it is not viewport clipping or ray inversion. For repeated inverse queries use a prepared plane.

[Clip bounds](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md)


For a finite clipped envelope across the eye plane, use [rectangle clipping](FVM_SCENE3D_CLIP_RECT.md) with an explicit positive threshold and viewport.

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
| `fvm_scene3d_project_bounds` | function | [include/flashvm/scene3d.h:457](../include/flashvm/scene3d.h#L457) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
