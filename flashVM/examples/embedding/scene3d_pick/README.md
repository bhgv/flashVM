# Tutorial: project and pick a spatial plane from C89

[Русский](README.ru.md) · [main.c](main.c) · [API contract](../../../doc/SCENE3D_MATH.md)

The local plane is tilted around Y and attached to a translated parent. The example uses original numeric coordinates (25,10,0). It composes the matrices, recovers the parent-local transform, projects the point and intersects a ray with the same plane. It verifies the recovered local coordinates.

## Steps and expected values

1. Embed the parent affine translation (10,20) and set its depth to 100. Embed an identity for the local transform.
2. Use 0.6/0.8 rotation coefficients. Projecting the chosen point gives world X≈25, Y=30, Z≈80.
3. Use camera center (100,50), focal length 100. The projected coordinates are about (58.333,38.889).
4. Invoke inverse plane intersection. Expected output:

```text
stage 58.333 38.889
local 25.000 10.000
```

All variables live on the caller's stack. The calls are synchronous, require no VM, GC, callback or device and retain no pointer. Error branches return nonzero. No manual cleanup is required.

## Build and run

From the standalone FlashVM component with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_pick_main$' -V
```

## API used

| API | Use and ownership |
|---|---|
| [`fvm_scene3d_from_affine`](../../../include/flashvm/scene3d.h#L70) ([reference](../../../doc/FVM_SCENE3D_FROM_AFFINE.md)) | Convert two owned affine input values to spatial matrices, checked conversion. |
| [`fvm_scene3d_compose`](../../../include/flashvm/scene3d.h#L77) ([reference](../../../doc/FVM_SCENE3D_COMPOSE.md)) | Calculate parent times local in an independent result. |
| [`fvm_scene3d_relative`](../../../include/flashvm/scene3d.h#L87) ([reference](../../../doc/FVM_SCENE3D_RELATIVE.md)) | Recover source relative to parent, require an invertible parent. |
| [`fvm_scene3d_project`](../../../include/flashvm/scene3d.h#L99) ([reference](../../../doc/FVM_SCENE3D_PROJECT.md)) | Project a point in the local plane; two caller-owned outputs. |
| [`fvm_scene3d_unproject`](../../../include/flashvm/scene3d.h#L111) ([reference](../../../doc/FVM_SCENE3D_UNPROJECT.md)) | Recover local plane coordinates; reject hidden/singular geometry. |

Every function preserves outputs on failure; see [full contracts](../../../doc/SCENE3D_MATH.md#api-contracts) and [public header](../../../include/flashvm/scene3d.h). This example verifies numeric geometry only. There is no render, input device or SWF/Stage3D acceptance.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../../../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../../../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../../../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../../../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../../../include/flashvm/scene3d.h#L111) |
<!-- source-links:end -->
