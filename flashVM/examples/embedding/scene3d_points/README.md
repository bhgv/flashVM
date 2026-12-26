# C89 tutorial: projected coordinates

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.md)

Create a native clip without a SWF. Project a point through its camera snapshot and intersect the inverse ray with its local plane.

## Build and run

From the flashVM component directory, with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_points_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_points_main$' -V
```

## Walkthrough

1. Create runtime and context, install standard library, create and pin the clip.
2. Set affine (220,270) and Z=250; camera (90°, center 100,150) gives focal length 250 without a SWF.
3. Copy world matrix and camera. Project (40,-20,0) to (180,200); inverse gives (40,-20).
4. Project (0,0,250) with the same snapshot. Result (140,190).
5. Clear spatial pose. require_pose=1 now returns [FVM_NOT_FOUND](../../../include/flashvm/flashvm.h#L49), selecting the existing 2D path.
6. Balance pin, destroy context/runtime.

## Expected output

```text
screen 180 200
local 40 -20
deeper 140 190
flat gate
```

## API functions

| Function | Purpose |
|---|---|
| [fvm_scene3d_clip_projection_state](../../../doc/FVM_SCENE3D_CLIP_PROJECTION_STATE.md) | Get a caller-owned world/camera snapshot. |
| [fvm_scene3d_project](../../../doc/FVM_SCENE3D_PROJECT.md) | Project a local xyz point to stage pixels. |
| [fvm_scene3d_unproject](../../../doc/FVM_SCENE3D_UNPROJECT.md) | Intersect stage ray with local z=0. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Set local depth in pixels. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Set clip camera. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Restore affine and clear pose. |
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Initialize caller storage. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Create owned runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Create owned context. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Install native methods. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Create managed clip. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Retain clip. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Balance pin. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Copy local affine. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Release context. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Release runtime. |

Owner thread; caller owns numeric snapshots. No GPU, perspective rasterization or object picking.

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
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:145](../../../include/flashvm/movieclip.h#L145) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../../../include/flashvm/flashvm.h#L49) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../../../include/flashvm/scene3d.h#L348) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../../../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../../../include/flashvm/scene3d.h#L111) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
<!-- source-links:end -->
