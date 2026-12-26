# C89 tutorial: projected shape hit query

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_hit_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_hit_main$' -V
```

## Walkthrough

1. Create a context, install standard library, create and retain clip.
2. Draw a 100×100 square using standard object methods. Set affine (220,270) and camera.
3. Set Z=250; test (180,230) and (240,300) through the shared C ABI.
4. Clear the spatial pose, test the same points. Release the pin, context and runtime.

## Expected output

```text
projected 1 0
flat 0 1
```

## API

| Function | Purpose |
|---|---|
| [fvm_scene3d_clip_hit_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md) | Shape query, result 0/1. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Camera. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Depth. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Clear pose. |
| [fvm_movieclip_create and set_matrix](../../../include/flashvm/movieclip.h) | Creation and affine. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Native drawing methods. |
| [fvm_config_init, runtime/context_create and destroy](../../../include/flashvm/flashvm.h) | Context lifetime. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Object calls and numeric arguments. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Retain clip. |

Owner thread. No graphics device is created. The [limitations](../../../doc/FVM_SCENE3D_CLIP_HIT_SHAPE.md) apply equally to AS3.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../../../include/flashvm/flashvm.h#L70) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_scene3d_clip_hit_shape` | function | [include/flashvm/scene3d.h:445](../../../include/flashvm/scene3d.h#L445) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
