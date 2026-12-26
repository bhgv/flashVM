# Tutorial: scale and rotate a live local Matrix3D

[Русский](README.ru.md) · [SpatialBasisTutorial.as](SpatialBasisTutorial.as) · [Reference](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md)

Create a native clip, promote it from 2D to 3D and modify the same matrix through scalars. This lesson verifies numeric transforms, not perspective rasterization.

## Walkthrough

1. Create a MovieClip, attach it, and set x=10, y=20. Reading scaleZ=1 does not create a pose.
2. Write scaleZ=1. Retain the live Matrix3D reference.
3. Set scaleX=-2, collapse it to zero, rotate Y by 90 degrees, and restore scaleX=-2. Verify recovery of the previous direction.
4. Set z=30. Read independent rawData: the first spatial column after rotating is approximately (0,0,2). Check matrix identity.
5. Assign null to matrix3D. Check that the pose is absent, scaleZ=1 and rotationY=0. Detach the clip; the collector handles lifetime.

## Build and run

From the repository root: CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git.
ASC and compile-time declarations come from the pinned Ruffle revision; they
are not loaded as VM classes.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Both engines and both ASC optimization settings compare the exact trace.

## Expected trace

```text
flat true 1
scalars -2 90 30
column 0 0 2
identity true
reset true 1 0
```

## API and implementation

| API | Purpose, ownership and limits |
|---|---|
| [MovieClip()](../../../src/avm2/construct_value.inc), [addChild/removeChild](../../../src/avm2/display_list.cpp) | Managed native clip and parent edges. |
| [scaleX/Y/Z](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) | Signed local scale (1 = 100%). |
| [rotation/X/Y/Z](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.md) | Degrees; Rz*Ry*Rx rotation. |
| [x/y/z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Translation in pixels. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.md) | Live reference; null clears pose. |
| [Matrix3D.rawData](../../../src/avm2/matrix3d.cpp) | Copy of 16 column-major coefficients. |
| [Math.round](../../../src/avm2/core_calls.inc), [trace](../../../src/avm2/core_calls.inc) | Readable numeric diagnostics. |

Owner thread only; no manual destruction. Exact Flash behavior with shear and zero scales remains unverified.
