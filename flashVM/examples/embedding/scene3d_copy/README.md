# C89 tutorial: copy a spatial Transform

[Русский](README.ru.md) · [main.c](main.c) · [Reference](../../../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.md)

Create two native clips without a SWF, author local 3D pose and alpha, copy them through the same public ABI as interpreter and JIT.

## Build and run

From the flashVM component directory, with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_copy_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_copy_main$' -V
```

## Walkthrough

1. Create runtime and context, install standard library, create two clips and retain them.
2. Set source affine (10,20), Z=80, scaleX=-2 and alpha=37%. Target camera is independent at (77,88).
3. Call [fvm_scene3d_clip_copy_transform](../../../include/flashvm/scene3d.h#L183). Borrow both live Matrix3D references; verify they differ and target pose and alpha are copied.
4. Change source Z to 160. Target stays at Z=80, retaining its camera.
5. Set source affine (7,9), copy to target. No spatial pose, Z=0; do not retain the old borrowed Matrix3D pointers.
6. Balance both pins and destroy the context/runtime on success or error.

## Expected output

```text
copy z 80 scale -2 alpha 37
independent z 80 camera 77
flat 7 9 0
```

## Demonstrated functions

| Function | Purpose and ownership |
|---|---|
| [fvm_scene3d_clip_copy_transform](../../../doc/FVM_SCENE3D_CLIP_COPY_TRANSFORM.md) | Atomic independent pose/color copy. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Set local Z in pixels. |
| [fvm_scene3d_clip_get_translation](../../../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.md) | Read local Z into caller storage. |
| [fvm_scene3d_clip_set_scale](../../../doc/FVM_SCENE3D_CLIP_SET_SCALE.md) | Set signed scalar scale. |
| [fvm_scene3d_clip_get_scale](../../../doc/FVM_SCENE3D_CLIP_GET_SCALE.md) | Read signed scale. |
| [fvm_scene3d_clip_get_matrix3d](../../../doc/FVM_SCENE3D_CLIP_GET_MATRIX3D.md) | Borrow live matrix while its clip retains it. |
| [fvm_scene3d_clip_set_projection](../../../doc/FVM_SCENE3D_CLIP_SET_PROJECTION.md) | Set independent destination camera. |
| [fvm_scene3d_clip_get_projection](../../../doc/FVM_SCENE3D_CLIP_GET_PROJECTION.md) | Copy camera into caller storage. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Set affine and detach spatial pose. |
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Initialize caller storage. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Create owned runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Create owned context. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Install native methods. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Create managed clip. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Retain clip. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Balance pin. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Copy local affine. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h#L141) | Copy affine into caller storage. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Initialize numeric value. |
| [fvm_object_set](../../../include/flashvm/value.h#L106) | Set local alpha; may call script. |
| [fvm_object_get](../../../include/flashvm/value.h#L102) | Read local alpha. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Release context. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Release runtime. |

Owner thread only. Numeric copies belong to caller; borrowed Matrix3D references need roots if retained across GC. No perspective rasterization is performed.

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
| `fvm_movieclip_get_matrix` | function | [include/flashvm/movieclip.h:141](../../../include/flashvm/movieclip.h#L141) |
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:145](../../../include/flashvm/movieclip.h#L145) |
| `fvm_object_get` | function | [include/flashvm/value.h:102](../../../include/flashvm/value.h#L102) |
| `fvm_object_set` | function | [include/flashvm/value.h:106](../../../include/flashvm/value.h#L106) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_copy_transform` | function | [include/flashvm/scene3d.h:183](../../../include/flashvm/scene3d.h#L183) |
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:208](../../../include/flashvm/scene3d.h#L208) |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:305](../../../include/flashvm/scene3d.h#L305) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../../../include/flashvm/scene3d.h#L266) |
| `fvm_scene3d_clip_get_translation` | function | [include/flashvm/scene3d.h:242](../../../include/flashvm/scene3d.h#L242) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../../../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:276](../../../include/flashvm/scene3d.h#L276) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
<!-- source-links:end -->
