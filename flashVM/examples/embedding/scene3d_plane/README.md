# C89 tutorial: prepared plane projection

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_PLANE_PREPARE.md)

Create a reusable projection of a tilted local plane without starting a VM. One snapshot serves rectangle bounds, forward mapping and inverse rays.

## Build and run

From the flashVM component directory, with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_plane_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_plane_main$' -V
```

## Walkthrough

1. Set the column-major matrix: X=220+x, Y=270+y, Z=250+0.5*x, W=1. The local Z axis is collapsed, but the plane is not.
2. Camera: center (100,150), focal 250 pixels. Prepare [FVM_Scene3DPlane](../../../include/flashvm/scene3d.h#L375) once.
3. Compute Stage bounds for the rectangle (0,0)–(100,50). The divisor 2+x/500 is positive at all corners.
4. Project (40,20) and intersect the inverse ray. Check that the local point is (40,20) again.
5. On any failure stop using the result; do not modify the prepared snapshot by hand.

## Expected output

```text
stage bounds 160.000 204.545 200.000 235.000
stage point 176.923 217.308
local point 40.000 20.000
```

## API functions

| Function | Purpose |
|---|---|
| [fvm_scene3d_plane_prepare](../../../doc/FVM_SCENE3D_PLANE_PREPARE.md) | Prepare independent projection coefficients. |
| [fvm_scene3d_plane_bounds](../../../doc/FVM_SCENE3D_PLANE_BOUNDS.md) | Bound the visible rectangle. |
| [fvm_scene3d_plane_project](../../../doc/FVM_SCENE3D_PLANE_PROJECT.md) | Map a local point to Stage. |
| [fvm_scene3d_plane_unproject](../../../doc/FVM_SCENE3D_PLANE_UNPROJECT.md) | Intersect a Stage ray with the infinite plane. |

No context, allocation, callback, GC or GPU required. A rectangle crossing the eye cannot be assigned a reliable finite unclipped extent: the operation fails. This tutorial does not rasterize, perform viewport clipping or hit-test shapes.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../../../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../../../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../../../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../../../include/flashvm/scene3d.h#L411) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../../../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
