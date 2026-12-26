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
3. Call fvm_scene3d_clip_copy_transform. Borrow both live Matrix3D references; verify they differ and target pose and alpha are copied.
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
| [fvm_config_init](../../../include/flashvm/flashvm.h) | Initialize caller storage. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h) | Create owned runtime. |
| [fvm_context_create](../../../include/flashvm/flashvm.h) | Create owned context. |
| [fvm_standard_install](../../../include/flashvm/standard.h) | Install native methods. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h) | Create managed clip. |
| [fvm_gc_pin](../../../include/flashvm/gc.h) | Retain clip. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h) | Balance pin. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h) | Copy local affine. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h) | Copy affine into caller storage. |
| [fvm_value_number](../../../include/flashvm/value.h) | Initialize numeric value. |
| [fvm_object_set](../../../include/flashvm/value.h) | Set local alpha; may call script. |
| [fvm_object_get](../../../include/flashvm/value.h) | Read local alpha. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h) | Release context. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h) | Release runtime. |

Owner thread only. Numeric copies belong to caller; borrowed Matrix3D references need roots if retained across GC. No perspective rasterization is performed.
