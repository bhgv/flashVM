# Tutorial: query a spatial pose from a native MovieClip tree

[Русский](README.ru.md) · [main.c](main.c) · [Live clip pose guide](../../../doc/SCENE3D_CLIP.md) ·
[Numeric projection guide](../../../doc/SCENE3D_MATH.md)

Use this C89 example to compose a real display tree and obtain numeric projected
coordinates without a graphics backend. It creates a native root and child,
embeds a spatial pose on the root, queries the child world matrix, projects a
point, clears the spatial pose and repeats the query. Unlike the independent
[plane picking tutorial](../scene3d_pick/README.md), it follows VM-owned parent
edges. This is a geometry lesson; it does not display a window.

## Build and run

From the standalone FlashVM component, with CMake and C/C++ toolchains:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_clip_main$' -V
```

## Walkthrough

1. Initialize the runtime and context, install the standard library, create
   and pin root. Call createEmptyMovieClip with name and depth 1.
2. Set root and child affine translations to (10,20) and (5,7). Embed root's
   transform, set Z translation to 100, then copy the matrix into root.
3. Read the stored snapshot and query the child's real world matrix. Its
   origin is (15,27,100). Local (25,10,0) becomes (40,37,100). A centered
   perspective camera (100,50), focal 100, gives (70,43.5).
   Before clearing root, query the drawing subtree: with require_pose=1 the root pose is excluded and the result is NOT_FOUND. With require_pose=0, the child translation alone is (5,7,0). Neither query needs an inverse of root.
4. Remove root's explicit pose and query again. World Z becomes zero and the
   local point maps to (40,37). Expected output:

```text
pose 1 stage 70.000 43.500
subtree 5.000 7.000 0.000
pose 0 stage 40.000 37.000
relative 5.000 7.000 0.000
fallback 50.000 20.000
live 80.000 20.000
scalar 125.000
basis -2.000 90.000 2.000
reset 10.000 20.000
```

5. Select the spatial transform with X=50 using set_transform. The relative
   query gives (5,7,0) and the root affine has (50,20).

6. Borrow the live Matrix3D twice and compare pointers. Publish X=80 through
   the common C ABI and verify affine. Set Z=125 through the scalar API,
   read it back and check the same Matrix3D pointer. Restore (10,20), clearing the pose in one
   operation; read Z=0 and never use borrowed references after returning to 2D.
7. The program checks numerical results. The cleanup label balances the host
   pin, destroys the context (including all managed clips and copies), then
   the runtime. An unsuccessful call or incorrect result exits nonzero.

## Demonstrated APIs

All context-dependent calls run synchronously on the owner thread. No graphic
device or external I/O is needed. The world query may invoke ordinary affine
property conversion callbacks; numeric outputs are caller-owned.

| Function / contract | Purpose and ownership |
|---|---|
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Initialize caller-owned config. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Create an owning runtime handle from config. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Create an owning context attached to runtime. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Install standard native methods in context. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Create GC-managed root; caller pins it. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Retain the root while the host uses the pointer. |
| [fvm_value_string](../../../include/flashvm/value.h#L58) | Borrow static name text for the immediate call. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Initialize caller-owned depth argument. |
| [fvm_object_call](../../../include/flashvm/value.h#L184) | Call createEmptyMovieClip; its parent retains the returned child. May execute native/script code. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Copy the affine transform into clip state. |
| [fvm_scene3d_from_affine](../../../doc/FVM_SCENE3D_FROM_AFFINE.md) | Embed owned affine as a spatial value; checked copy. |
| [fvm_scene3d_clip_set_pose](../../../doc/FVM_SCENE3D_CLIP_SET_POSE.md) | Store a managed numeric snapshot; null clears it. |
| [fvm_scene3d_clip_get_pose](../../../doc/FVM_SCENE3D_CLIP_GET_POSE.md) | Copy authored pose; NOT_FOUND means no explicit snapshot. |
| [fvm_scene3d_clip_world_pose](../../../doc/FVM_SCENE3D_CLIP_WORLD_POSE.md) | Copy world matrix and explicit-pose flag; context-local traversal. |
| [fvm_scene3d_clip_relative_pose](../../../doc/FVM_SCENE3D_CLIP_RELATIVE_POSE.md) | Copies relative matrix and flag; affine read may call script. |
| [fvm_scene3d_clip_subtree_projection_state](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.md) | Copy the drawing-local pose and camera, excluding authored root pose. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.md) | Atomically synchronizes XY and pose or returns to 2D. |
| [fvm_scene3d_clip_get_matrix3d](../../../doc/FVM_SCENE3D_CLIP_GET_MATRIX3D.md) | Borrow the same live matrix; no duplicate. |
| [fvm_scene3d_matrix3d_set](../../../doc/FVM_SCENE3D_MATRIX3D_SET.md) | Publish coefficients and XY atomically. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.md) | Change Z, retaining the live matrix pointer. |
| [fvm_scene3d_clip_get_translation](../../../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.md) | Read local pixels in a caller-owned double; Z=0 without pose. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h#L141) | Copies current affine to caller storage. |
| [fvm_scene3d_project](../../../doc/FVM_SCENE3D_PROJECT.md) | Project the point into distinct output doubles. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Balance the successful host pin. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Release the owned context and its managed graph. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Release runtime after context destruction. |

See [embedding lifecycle](../../../doc/EMBEDDING_API.md#lifecycle),
[native GC roots](../../../doc/GC_NATIVE_ROOTS.md) and
[MovieClip depth semantics](../../../doc/MOVIECLIP_DEPTHS.md) for supporting
contracts. The new per-function pages link every spatial declaration and
implementation. Independent set_pose only affects numeric queries; set_transform also synchronizes
legacy XY. Perspective rasterization and input routing remain unchanged.

## Scalar scales and angles (0.2513)

Collapse scaleX to zero, turn the local pose 90 degrees about Y and restore scaleX=-2. Check the separately authored scale and angle, first column Z=2 and the same live object. The following four functions share the AS3 transaction:

- [fvm_scene3d_clip_get_scale](../../../doc/FVM_SCENE3D_CLIP_GET_SCALE.md)
- [fvm_scene3d_clip_set_scale](../../../doc/FVM_SCENE3D_CLIP_SET_SCALE.md)
- [fvm_scene3d_clip_get_rotation](../../../doc/FVM_SCENE3D_CLIP_GET_ROTATION.md)
- [fvm_scene3d_clip_set_rotation](../../../doc/FVM_SCENE3D_CLIP_SET_ROTATION.md)
Since 0.2515 a separate [whole Transform copy tutorial](../scene3d_copy/README.md) demonstrates independent matrix ownership, color and preservation of the destination camera.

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
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:208](../../../include/flashvm/scene3d.h#L208) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../../../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_get_rotation` | function | [include/flashvm/scene3d.h:284](../../../include/flashvm/scene3d.h#L284) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../../../include/flashvm/scene3d.h#L266) |
| `fvm_scene3d_clip_get_translation` | function | [include/flashvm/scene3d.h:242](../../../include/flashvm/scene3d.h#L242) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../../../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../../../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_rotation` | function | [include/flashvm/scene3d.h:295](../../../include/flashvm/scene3d.h#L295) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:276](../../../include/flashvm/scene3d.h#L276) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../../../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../../../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../../../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_matrix3d_set` | function | [include/flashvm/scene3d.h:221](../../../include/flashvm/scene3d.h#L221) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../../../include/flashvm/scene3d.h#L99) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
| `fvm_value_string` | function | [include/flashvm/value.h:58](../../../include/flashvm/value.h#L58) |
<!-- source-links:end -->
