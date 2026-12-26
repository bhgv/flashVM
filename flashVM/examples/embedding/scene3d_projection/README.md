# C89 tutorial: local and nearest cameras

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md)

Create a native display tree without a SWF or graphics backend. Camera settings are accessible through the same C ABI used by AVM2/JIT.

## Build and run

From the flashVM component directory, with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_projection_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_projection_main$' -V
```

## Walkthrough

1. Create runtime and context, install the standard library, create and pin the parent. Obtain its child through createEmptyMovieClip.
2. Assign angle 90° and center (12,34) to parent; modify the source structure. Child's own camera read gives NOT_FOUND, while nearest lookup copies the parent camera. With no SWF, width 500 gives focal length 250 pixels.
3. Compute a 90° angle from focal 250 and set the child's center to (50,60). Nearest lookup now returns this camera.
4. Clear child camera: lookup returns parent camera again. Clear that one: lookup returns NOT_FOUND.
5. Balance the pin and destroy context and runtime, including on failure.

## Expected output

```text
inherited 12 34 focal 250
override 50 60 angle 90
clear: inherited then absent
```

## Demonstrated functions

| Function | Purpose and ownership |
|---|---|
| [fvm_config_init](../../../include/flashvm/flashvm.h) | Initialize caller storage. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h) | Create owned runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h) | Create owned context. |
| [fvm_standard_install](../../../include/flashvm/standard.h) | Install native methods. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Create GC-managed clip. |
| [fvm_gc_pin](../../../include/flashvm/gc.h) | Retain the parent. |
| [fvm_value_string](../../../include/flashvm/value.h) | Borrow static name. |
| [fvm_value_number](../../../include/flashvm/value.h) | Set caller-owned depth. |
| [fvm_object_call](../../../include/flashvm/value.h) | Create child retained by parent. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h) | Balance the host pin. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h) | Release context. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h) | Release runtime. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Copy or clear local numeric settings. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.md) | Copy local settings and width; NOT_FOUND on absence. |
| [fvm_scene3d_clip_resolve_projection](../../../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) | Find nearest local camera, excluding coordinate conversion. |
| [fvm_scene3d_projection_to_camera](../../../doc/FVM_SCENE3D_PROJECTION_TO_CAMERA.md) | Compute numeric focal length and center. |
| [fvm_scene3d_projection_from_focal](../../../doc/FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) | Compute angle from width and focal length. |

Owner thread only; camera functions execute no guest callbacks. This example does not change rendering, point conversion or hit testing. See also [GC](../../../doc/GC_NATIVE_ROOTS.md).
