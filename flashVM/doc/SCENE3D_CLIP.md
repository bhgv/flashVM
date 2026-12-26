# Spatial poses and live Matrix3D on native MovieClip trees

[Русский](SCENE3D_CLIP.ru.md) · [Numeric geometry guide](SCENE3D_MATH.md) ·
[Runnable C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Architecture and purpose

The R06 ABI stores independent numeric poses and live Matrix3D attachments
on native MovieClip instances. A private numeric copy is not a pointer into
caller memory. Since 0.2511 a live Matrix3D and its clip retain one another
until detached; unreachable cycles are released by either collector.

Use these operations to calculate positions in a mixed 2D/spatial display tree
before introducing perspective rendering. The live world query follows physical
native parent edges. For each node it uses the authored spatial pose if present,
otherwise the existing local affine matrix. It composes child-to-parent matrices
in order and incorporates the content origin of each stored scrollRect. This
offset is applied in the local plane; with a tilted spatial matrix it also
affects Z and homogeneous W. The rectangular clipping region itself is not
evaluated.

An output flag reports whether any ancestor (including the queried node) has an
explicit pose. A future unified renderer can use it to retain the original
double-precision affine path for a wholly 2D tree. The world pose is binary32;
the flag does not measure whether the coefficients happen to be coplanar.

## C API

The [scene3d.h](../include/flashvm/scene3d.h) declarations are C89 compatible.
Unlike the five context-free numeric operations, these fourteen functions use a
live owner-local context and clip. Each contract has its own reference:

- [Set or clear a pose](FVM_SCENE3D_CLIP_SET_POSE.md).
- [Get an authored pose](FVM_SCENE3D_CLIP_GET_POSE.md).
- [Compose the live world pose](FVM_SCENE3D_CLIP_WORLD_POSE.md).

- [Atomically select spatial or affine transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md).
- [Query a relative clip matrix](FVM_SCENE3D_CLIP_RELATIVE_POSE.md).
- [Query a source-root projection](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md), excluding the root pose without inversion.

- [Bind a live Matrix3D](FVM_SCENE3D_CLIP_BIND_MATRIX3D.md).
- [Borrow the live Matrix3D](FVM_SCENE3D_CLIP_GET_MATRIX3D.md).
- [Common Matrix3D mutation](FVM_SCENE3D_MATRIX3D_SET.md).
- [Read one translation component](FVM_SCENE3D_CLIP_GET_TRANSLATION.md).
- [Write one translation component](FVM_SCENE3D_CLIP_SET_TRANSLATION.md).

- [Read one scale](FVM_SCENE3D_CLIP_GET_SCALE.md).
- [Write one scale](FVM_SCENE3D_CLIP_SET_SCALE.md).
- [Read one angle](FVM_SCENE3D_CLIP_GET_ROTATION.md).
- [Write one angle](FVM_SCENE3D_CLIP_SET_ROTATION.md).

[Binding implementation](../src/capi/scene3d_clip_binding.cpp) ·
[Ownership and both GC test](../tests/avm2_scene3d_attachment.cpp) ·
[Scalar translation regression](../tests/avm2_scene3d_translation.cpp) ·
[Implementation](../src/capi/scene3d_clip.cpp) ·
[Native graph, GC and allocation regression](../tests/avm2_scene3d_clip.cpp).

## Lifetime, errors and current limits

The host retains the clip while it holds its pointer. A native barrier keeps
managed objects alive during queries; private pose snapshots are collected after
replacement, clearing or clip destruction. No manual matrix deallocation is
necessary. An unsuccessful mutation preserves the preceding authored pose.

Queries do not allocate output objects. Fallback affine reads can allocate
internally or invoke ordinary property conversion callbacks; they can propagate
VM errors. A live traversal is not a frozen graph snapshot across reentrant
script mutation. It stops on invalid or excessively long ancestry, including
cycles. Do not query or mutate a context from a foreign thread.

Since 0.2509, [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.md) and
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) call
the shared C ABI in the interpreter and JIT. The independent set_pose preserves
the old affine transform; set_transform atomically synchronizes XY on spatial
assignment or clears the pose on affine assignment. A relative query includes
both live scrollRect-adjusted chains without camera projection.
The [AS3 tutorial](../examples/actionscript/swf10_spatial_tree/README.md)
checks live identity, independent copies and returning to 2D. Since 0.2510,
[Transform.matrix](AVM2_TRANSFORM_MATRIX.md) promotes local affine on null and
matrix3D=null resets to identity. The numeric C ABI with two null arguments
still preserves the affine fallback. SWF 9 member rejection and historical
null handling are tested separately.

Since 0.2512, [DisplayObject.x/y/z translation](AVM2_DISPLAYOBJECT_Z.md) uses
the same transaction. Setting z, even zero, promotes an affine clip; reading z
without a pose gives zero. X/Y without a pose keep the original 2D path. With a
pose, only the selected binary32 component changes without replacing the live matrix.

Since 0.2513 [DisplayObject scale and rotation](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) share the same transaction. The live Matrix3D retains authored angles, signed scales, shear and the direction of a collapsed column; external linear changes invalidate that state. Exact Flash behavior for singular and sheared matrices remains unverified.

projected pixels, bounds, masks, input, mixed Stage/Loader
semantics, pose serialization and full Stage behavior remain open. R06 is not
complete.

Since 0.2514 [attached cameras](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) store local settings and support [nearest camera lookup](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md). This does not yet modify world-pose composition or rendering.

Since 0.2515 [whole Transform assignment](AVM2_DISPLAYOBJECT_TRANSFORM.md) atomically copies the local pose and color via the [C API](FVM_SCENE3D_CLIP_COPY_TRANSFORM.md), independently of the source and preserving the destination camera.

Since 0.2516 [DisplayObject coordinate queries](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) use the [shared world/camera snapshot](FVM_SCENE3D_CLIP_PROJECTION_STATE.md) with the numeric projection/inverse C APIs. An ordinary affine chain retains the original double path. See the [AS3 tutorial](../examples/actionscript/swf10_spatial_points/README.md) and [C89 tutorial](../examples/embedding/scene3d_points/README.md). Perspective rasterization and projected object bounds remain open.

Since 0.2518 [spatial shape hits](AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) use the [shared C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.md) and prepared plane. Fill paths, ordinary strokes, mask admission and scrollRect queries are supported. Exact projected object bounds, screen-dependent strokes, perspective rasterization and actual input remain open.

Since 0.2519 [projected Stage bounds](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.md) use the [shared C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.md) for getBounds(stage), getRect(stage), hitTestPoint(false) and hitTestObject. Each node is projected independently; edge-on geometry is allowed. Curve envelopes are conservative. Arbitrary target spaces, eye clipping, raster and input remain open.

Since 0.2521 [AS3 geometric input](AVM2_SPATIAL_INPUT.md) uses [own shape admission](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) and a [shared pointer ray](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md). Spatial masks, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint and mouseX/Y use spatial geometry. Older properties and flat chains retain their former route; 3D drag remains open; see the later rendering section below.

Since 0.2523 [projective solid-fill rendering](AVM2_SPATIAL_RENDER.md) is integrated into direct raster and detached frame recording using the [device projection C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.md). Spatial silhouettes and viewport outlines use the same path; strokes, bitmap/gradient, text and BitmapData.draw remain affine.
