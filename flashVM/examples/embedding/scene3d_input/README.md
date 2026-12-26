# C89 tutorial: spatial pointer coordinates

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md)

## Build and run

From the flashVM component directory:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_input_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_input_main$' -V
```

## Walkthrough

1. Create a context, install the standard library, create/pin clip.
2. Draw a 100×100 square at (220,270), set camera and Z=250.
3. Test own shape at Stage point (180,230) and recover local position.
4. Clear pose and query (240,300); unpin, destroy context/runtime.

## Expected output

```text
projected 1 40.000 40.000
flat 1 20.000 30.000
```

## API

| API | Purpose |
|---|---|
| [fvm_scene3d_clip_hit_own_shape](../../../doc/FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.md) | Own paths. |
| [fvm_scene3d_clip_stage_to_local](../../../doc/FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.md) | Local point. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Camera. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Depth. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Clear pose. |
| [fvm_movieclip_create / set_matrix](../../../include/flashvm/movieclip.h) | Creation, affine. |
| [fvm_object_call](../../../include/flashvm/value.h#L184), [fvm_value_number](../../../include/flashvm/value.h#L50) | Drawing method calls. |
| [fvm_gc_pin, fvm_gc_unpin](../../../include/flashvm/gc.h) | Retain clip. |

Owner thread. No graphics device needed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_scene3d_clip_hit_own_shape` | function | [include/flashvm/scene3d.h:524](../../../include/flashvm/scene3d.h#L524) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_clip_stage_to_local` | function | [include/flashvm/scene3d.h:536](../../../include/flashvm/scene3d.h#L536) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
