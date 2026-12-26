# AS3 tutorial: spatial pointer input

[Русский](README.ru.md) · [SpatialInputTutorial.as](SpatialInputTutorial.as) · [Reference](../../../doc/AVM2_SPATIAL_INPUT.md)

## Walkthrough

1. Draw a background and a front panel in a container at Z=250, camera center (20,20), focal 250.
2. First click (100,100) hits the panel, local (40,40). Its handler restricts the ancestor viewport.
3. Second click (100,100) hits the background. Its handler clears the viewport and installs an independent mask.
4. Click (85,85) hits the panel again, local (10,10). Its handler moves the container behind the eye.
5. Repeated click (85,85) hits background; its handler restores the panel with empty own paths and an independent hitArea.
6. Click (90,90) hits only via hitArea; (105,105) misses.

## Build and run

From repository root: CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git. The runner sends real pointer events, checks both ASC settings, interpreter and JIT.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_input
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

## Expected trace

```text
objects true false
panel 40 40 100 100
mouse 40 40
viewport false
back 100 100 100 100
mask true false
panel 10 10 85 85
mouse 10 10
back 85 85 85 85
area-painted false
panel 20 20 90 90
mouse 20 20
back 105 105 105 105
```

## API

| API | Purpose |
|---|---|
| [MouseEvent, getObjectsUnderPoint, hitArea](../../../doc/AVM2_SPATIAL_INPUT.md) | Input and target query. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Depth. |
| [PerspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) | Camera. |
| [Mask and shape](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.md) | Masks and viewport. |

[C89 tutorial](../../embedding/scene3d_input/README.md)
