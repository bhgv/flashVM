# Spatial matrices and plane picking in the C API

[Русский](SCENE3D_MATH.ru.md) · [Runnable C89 tutorial](../examples/embedding/scene3d_pick/README.md)

## Coordinate convention

The public [scene3d.h](../include/flashvm/scene3d.h) provides plain caller-owned numeric operations without a VM context, allocation, GC, callbacks or device access. Context-bound operations are described separately in the [live clip pose guide](SCENE3D_CLIP.md). The numeric layer is shared with the AVM2 Matrix3D math. There are four successive columns of binary32 coefficients in [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). XYZ translation appears at indices 12, 13 and 14; the fourth row provides homogeneous depth. An existing [`FVM_Affine`](../include/flashvm/path.h#L39) embeds as a spatial transform leaving z unchanged.

A [`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29) holds an x/y projection center and a strictly positive focal distance in pixels. The caller supplies stage geometry. The eye is at (cx,cy,-focal). After transformation to homogeneous coordinates (X,Y,Z,W), project to stage coordinates by:

```text
stageX = (X + cx * Z/focal) / (W + Z/focal)
stageY = (Y + cy * Z/focal) / (W + Z/focal)
```

The inverse maps a ray from this eye through a stage pixel onto local z=0. It solves the two plane equations. Even if the matrix has a collapsed Z dimension, the plane may be invertible. A plane through the eye or an intersection at/behind it is rejected. This numeric convention is tested with nested transforms, tilted planes and singular cases; full Player display rendering has not yet been accepted.

## API contracts

The original five numeric functions below return [`FVM_OK`](../include/flashvm/flashvm.h#L44) for success and [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers, invalid numeric inputs, singular/hidden geometry where applicable or representational overflow. Errors leave the entire caller output unchanged. Calls borrow inputs only for their duration, retain no pointers, and are reentrant for independent data. Neither concurrent mutation of inputs nor overlapping coordinate output pointers is allowed.

| Function | Inputs, outputs and restrictions |
|---|---|
| [`fvm_scene3d_from_affine`](../include/flashvm/scene3d.h#L43) ([reference](FVM_SCENE3D_FROM_AFFINE.md)) | Read finite affine; publish spatial coefficients rounded to binary32 into out. Overflow is rejected. |
| [`fvm_scene3d_compose`](../include/flashvm/scene3d.h#L50) ([reference](FVM_SCENE3D_COMPOSE.md)) | Read parent and local matrices, publish parent * local. The inputs and output may be the same matrix. |
| [`fvm_scene3d_relative`](../include/flashvm/scene3d.h#L60) ([reference](FVM_SCENE3D_RELATIVE.md)) | Given source-to-world and target-to-world, compute inverse(target) * source. Both inputs and output may alias. Singular target returns an error. |
| [`fvm_scene3d_project`](../include/flashvm/scene3d.h#L72) ([reference](FVM_SCENE3D_PROJECT.md)) | Read world, camera and local x/y/z, publish distinct stage x/y in pixels. It does not clip to Stage bounds; a point at/behind the eye is invalid. The output pointers may alias camera fields. |
| [`fvm_scene3d_unproject`](../include/flashvm/scene3d.h#L84) ([reference](FVM_SCENE3D_UNPROJECT.md)) | Read world, camera and stage x/y, publish distinct local x/y on z=0. Reject collapsed/hidden intersection. Output pointers may alias camera fields. |

[Implementation](../src/capi/scene3d.cpp) · [Shared math](../src/avm2/scene3d_math.cpp) · [C ABI regression](../tests/scene3d_api.c) · [Numeric regression](../tests/avm2_scene3d_math.cpp).

## Prepared plane (since 0.2517)

For repeated point projection or picking on one local z=0 plane, prepare four double rows once. Each row has local x/y coefficients and a constant. Separate scaled_z and W rows preserve the near-eye visibility test. This is not a full 4x4 inverse; a collapsed Z axis is allowed.

| Function | Purpose |
|---|---|
| [fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.md) | Independent FVM_Scene3DPlane from world and camera. |
| [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.md) | Forward local x/y mapping. |
| [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.md) | Inverse ray from Stage pixels. |
| [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.md) | Bound a wholly visible rectangle. FVM_NOT_FOUND when all corners are on/behind the eye; crossing or numerical uncertainty is FVM_INVALID_ARGUMENT. |

[C89 tutorial](../examples/embedding/scene3d_plane/README.md) · [Numeric regression](../tests/avm2_scene3d_plane.cpp). The arbitrary xyz point API and its computation order remain unchanged. Reprepare the plane after a matrix or camera change.

## Limitations

The separate live clip pose layer attaches numeric snapshots, but this numeric layer does not attach a camera to DisplayObject or Stage, change display bounds, map actual pointer events, clip polygons at the eye plane, render projected objects, or implement Stage3D. Pure 2D trees retain their original affine path. Future scene integration must use the same camera and transform when rendering and picking.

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
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:50](../include/flashvm/scene3d.h#L50) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:43](../include/flashvm/scene3d.h#L43) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:72](../include/flashvm/scene3d.h#L72) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:60](../include/flashvm/scene3d.h#L60) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:84](../include/flashvm/scene3d.h#L84) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
