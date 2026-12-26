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
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Initialize caller storage. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Create owned runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Create owned context. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Install native methods. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Create GC-managed clip. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Retain the parent. |
| [fvm_value_string](../../../include/flashvm/value.h#L58) | Borrow static name. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Set caller-owned depth. |
| [fvm_object_call](../../../include/flashvm/value.h#L184) | Create child retained by parent. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Balance the host pin. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Release context. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Release runtime. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Copy or clear local numeric settings. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.md) | Copy local settings and width; NOT_FOUND on absence. |
| [fvm_scene3d_clip_resolve_projection](../../../doc/FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.md) | Find nearest local camera, excluding coordinate conversion. |
| [fvm_scene3d_projection_to_camera](../../../doc/FVM_SCENE3D_PROJECTION_TO_CAMERA.md) | Compute numeric focal length and center. |
| [fvm_scene3d_projection_from_focal](../../../doc/FVM_SCENE3D_PROJECTION_FROM_FOCAL.md) | Compute angle from width and focal length. |

Owner thread only; camera functions execute no guest callbacks. This example does not change rendering, point conversion or hit testing. See also [GC](../../../doc/GC_NATIVE_ROOTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../../../include/flashvm/flashvm.h#L70) |
| `fvm_context_create` | function | [include/flashvm/flashvm.h:82](../../../include/flashvm/flashvm.h#L82) |
| `fvm_context_destroy` | function | [include/flashvm/flashvm.h:86](../../../include/flashvm/flashvm.h#L86) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:289](../../../include/flashvm/scene3d.h#L289) |
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:311](../../../include/flashvm/scene3d.h#L311) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:299](../../../include/flashvm/scene3d.h#L299) |
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../../../include/flashvm/scene3d.h#L61) |
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../../../include/flashvm/scene3d.h#L53) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
| `fvm_value_string` | function | [include/flashvm/value.h:58](../../../include/flashvm/value.h#L58) |
<!-- source-links:end -->
