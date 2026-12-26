# Tutorial: copy a spatial Transform

[Русский](README.ru.md) · [SpatialCopyTutorial.as](SpatialCopyTutorial.as) · [Reference](../../../doc/AVM2_DISPLAYOBJECT_TRANSFORM.md)

Copy local matrix and color between two SWF 10 clips. Source and destination remain independent; no GPU or window.

## Walkthrough

1. Create and attach two MovieClips. Set source (10,20,80), signed X scale -2, Y rotation 90° and alpha=0.5.
2. Give target Z=100 and retain its live matrix. Attach an independent camera with center (77,88).
3. Assign source Transform to target. The new Matrix3D differs from both earlier matrices; pose and alpha are copied.
4. Modify source Z and target's old Matrix3D. Target's new pose and assigned camera center are unchanged.
5. Reset source to 2D translation (7,9), repeat the assignment. Target matrix3D=null, z=0. Local color is copied as well.

## Build and run

From repository root, with CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git. ASC and declarations from the pinned Ruffle revision are compile-time only.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
```

## Expected trace

```text
copy true true 10 20 80 -2 90 0.5
independent 80 77
flat true 7 9 0 0.5
```

Two ASC settings and both engines; JIT must execute native entries without interpreter fallback.

## APIs

| API | Purpose |
|---|---|
| [DisplayObject.transform](../../../doc/AVM2_DISPLAYOBJECT_TRANSFORM.md) | Atomically copy local matrix and color. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Translation in pixels; promote local affine. |
| [scaleX, rotationY](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) | Signed scale and rotation in degrees. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.md) | Live matrix; independent ownership after copy. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.md) | Set local affine and clear spatial pose. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Local camera, unchanged during whole-Transform assignment. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_SWF10_GEOMETRY.md#matrix3d) | Modify old, now independent matrix. |

Owner thread, no cross-context transfer. Does not demonstrate actual perspective rasterization. For embedding see [C89](../../embedding/scene3d_copy/README.md).
