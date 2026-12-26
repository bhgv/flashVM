# Tutorial: projected display coordinates

[Русский](README.ru.md) · [SpatialPointTutorial.as](SpatialPointTutorial.as) · [Reference](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md)

A flat child can live in a spatial tree. Convert a plane coordinate into stage pixels, recover it from a ray and project a point at another depth. This example produces a trace, not a rendered image.

## Walkthrough

1. Attach a parent and a child MovieClip. Set parent z=250, child (220,270).
2. Attach a PerspectiveProjection to parent, set focalLength=250 and projectionCenter=(100,150).
3. Local (40,-20,0) becomes world (260,250,250). At depth factor 2, the projected pixel is (180,200).
4. The inverse ray meets the child's local plane at (40,-20,0). It does not reconstruct arbitrary depth.
5. The local point (0,0,250) has world depth 500; factor 3 produces (140,190).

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

## Expected trace

```text
screen 180 200
local 40 -20 0
deeper 140 190
```

The runner compiles with and without ASC optimization and checks both interpreter and JIT.

## APIs

| API | Purpose |
|---|---|
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Author parent depth. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Copy and update the local camera. |
| [localToGlobal, globalToLocal3D, local3DToGlobal](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.md) | Convert between stage pixels and local coordinates. |
| [Vector3D](../../../doc/AVM2_SWF10_GEOMETRY.md#vector3d) | Supply local xyz or receive the local-plane result. |

Caller/clip and returned coordinates are managed in the same context. No GPU or projected rasterization is required. For embedding see [C89](../../embedding/scene3d_points/README.md).
