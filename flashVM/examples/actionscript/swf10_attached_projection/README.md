# Tutorial: attach a perspective camera

[Русский](README.ru.md) · [ProjectionTutorial.as](ProjectionTutorial.as) · [Reference](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md)

Demonstrates a SWF 10 numeric camera in a real MovieClip tree. No window or GPU required.

## Walkthrough

1. Root and Stage have separate horizontal centers (160 and 250 for the test movie's 320×240 frame).
2. Create and attach an ordinary clip. It has no local camera (null).
3. Create a standalone camera with angle 90° and center (40,30); assign it to the clip. Clip focal length is 160, source is 250, from widths 320 and 500.
4. Obtain two distinct live camera proxies. Set focal length 80 on the first and center (10,20) on the second; both see the changes, and the standalone source keeps 90°.
5. Obtain the independent numeric projection matrix: its first coefficient is 80. The clip still has no bound Matrix3D.
6. Assign null and remove the child. GC manages all objects.

## Build and run

From the repository root; CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git. ASC and declarations from the pinned Ruffle revision are compile-time only.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
```

## Expected trace

```text
default centers 160 250
no camera true
copied true true 160 250
linked 127 10 20 90
numeric 80 true
cleared true
```

Two ASC optimization settings × two engines. JIT must execute native entries without interpreter fallback.

## APIs

| API | Purpose |
|---|---|
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Copy on assignment, linked proxies on read, null clears camera. |
| [PerspectiveProjection()](../../../doc/AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.md) | Construct independent camera. |
| [fieldOfView, focalLength, projectionCenter, toMatrix3D](../../../doc/AVM2_SWF10_GEOMETRY.md#perspective) | Degrees, focal pixels, Point copy, independent Matrix3D. |
| [Matrix3D.rawData](../../../doc/AVM2_SWF10_GEOMETRY.md#matrix3d) | Copy 16 coefficients into Vector.<Number>. |

Owner thread only; no cross-context transfer. This does not demonstrate perspective rasterization, hit testing or Stage3D. For native embedding see the [C89 tutorial](../../embedding/scene3d_projection/README.md).

Since 0.2515 a separate [whole Transform copy tutorial](../swf10_spatial_copy/README.md) demonstrates independent matrix ownership, color and preservation of the destination camera.
