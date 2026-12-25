# Spatial pose snapshots on native MovieClip trees

[Русский](SCENE3D_CLIP.ru.md) · [Numeric geometry guide](SCENE3D_MATH.md) ·
[Runnable C89 tutorial](../examples/embedding/scene3d_clip/README.md)

## Architecture and purpose

The R06 spatial ABI now attaches independent numerical poses to real native
MovieClip instances. A stored pose is a context-owned private Matrix3D snapshot,
retained by the existing traced display state. It is not a pointer into caller
memory and does not expose a mutable ActionScript object.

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
Unlike the five context-free numeric operations, these five functions use a
live owner-local context and clip. Each contract has its own reference:

- [Set or clear a pose](FVM_SCENE3D_CLIP_SET_POSE.md).
- [Get an authored pose](FVM_SCENE3D_CLIP_GET_POSE.md).
- [Compose the live world pose](FVM_SCENE3D_CLIP_WORLD_POSE.md).

- [Atomically select spatial or affine transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.md).
- [Query a relative clip matrix](FVM_SCENE3D_CLIP_RELATIVE_POSE.md).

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
checks snapshots and returning to 2D. Since 0.2510,
[Transform.matrix](AVM2_TRANSFORM_MATRIX.md) promotes local affine on null and
matrix3D=null resets to identity. The numeric C ABI with two null arguments
still preserves the affine fallback. SWF 9 member rejection and historical
null handling are tested separately.

Scalar transform synchronization, whole-Transform assignment, attached camera,
projected pixels, bounds, masks, input, mixed Stage/Loader
semantics, pose serialization and full Stage behavior remain open. R06 is not
complete.
