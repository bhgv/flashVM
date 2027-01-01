# fvm_bitmap_set_model_glb

[GLB in the IDE with StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.md)

[Direct 3D output into a shared GLES3 texture](MODEL_TEXTURE.md)

[Русский](FVM_BITMAP_SET_MODEL_GLB.ru.md) · [API index](API_INDEX.md) · [ModelIO scene geometry](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md)

The native host imports a selected static GLB 2.0 scene into an existing BitmapData. This avoids assembling ActionScript point and face arrays. The existing camera, retained VBO, reference rasterizer and BitmapData publication path consume the same geometry. This is a trusted host API, not an ActionScript entry point or a file dialog.

## Syntax

Include `<flashvm/model_preview.h>`, link the FlashVM library. With `FVM_BUILD_MODELIO=ON` (default), the build also links the independent C ModelIO library. A build without it retains the ABI and reports [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).

```c
FVM_Result fvm_bitmap_set_model_glb(FVM_Context *context, FVM_Object *bitmap,
    const void *data, size_t size, size_t scene, unsigned long rgb, size_t max_bytes);
```

| Argument | Contract |
| --- | --- |
| context | Live VM, idle owner thread; not during SWF import, execution, collection or destruction. |
| bitmap | Live same-context rooted BitmapData, not disposed or deferred. |
| data, size | Trusted complete GLB 2.0 in stable host memory, size in bytes, nonzero. Borrowed until return. No file or URI access. |
| scene | Zero-based scene index; [`FVM_MODEL_PREVIEW_DEFAULT_SCENE`](../include/flashvm/model_preview.h#L13) selects the declared default. |
| rgb | One flat RGB24 for all triangles, 0 to [`FVM_MODEL_PREVIEW_RGB_MAX`](../include/flashvm/model_preview.h#L14) inclusive. |
| max_bytes | Nonzero new transient payload limit in bytes, capped by the nonzero runtime memory limit. Covers decoder peak or its retained result plus candidate arrays, whichever is larger; excludes borrowed input, previous retained model and allocator metadata. |

The supported static ModelIO profile bakes each reachable node's affine transform including reflected winding. The bridge centres referenced positions at the bounding box midpoint and uniformly scales by the maximum radial distance to a unit sphere (collapsed points remain zero). Flat normals are computed from the transformed triangles. The model accepts at most 12,288 decoded points and 4,096 triangles (existing preview limits). It does not evaluate UVs, PBR materials, textures, animation or skin. The single supplied color is intentional. Input arrays are not retained.

## Return values and ownership

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): replace geometry atomically, issue a new owner-local revision (zero for empty scene), keep existing bitmap pixels until the next draw. An empty scene clears the retained model, not the pixels.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): invalid owner, resource, input arguments or malformed scene.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): ModelIO disabled, unsupported static profile, or geometry above existing preview triangle/point limits.
- [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46): allocation failure, parser limit, or insufficient payload budget.

No output buffer is returned. The bitmap owns the native model; clone/dispose follow the existing preview rules. Every failed import leaves the old geometry, revision and pixels unchanged. The function is synchronous, does not execute guest code or perform I/O, and must not be used by another thread or on untrusted guest data. The host is responsible for input provenance.

## Example and verification

For a host that already owns a rooted BitmapData and GLB bytes, call the API and use the existing SWF `drawModel3D([0,0,40,64,64])` on that same object after returning to guest execution:

```c
/* context owns rooted bitmap; glb and glb_size are trusted host memory. */
FVM_Result status = fvm_bitmap_set_model_glb(context, bitmap, glb, glb_size,
    FVM_MODEL_PREVIEW_DEFAULT_SCENE, 0x55c6cbUL, 1024UL * 1024UL);
/* On failure retain the previous preview; on success draw at the next event. */
```

The [source-built integration test](../tests/model_preview_glb.cpp) constructs an indexed GLB and reflected instance, checks the exact fixture budget boundary (6198 bytes on Linux x86-64; one byte less is refused), malformed input, foreign owner, empty scene and the shared native CPU/EGL rendering path. It requires no binary source fixtures. The graphical IDE's binary VFS file selection and actual physical GPU presentation remain separate tasks.

[Public declaration](../include/flashvm/model_preview.h) · [Implementation](../src/capi/model_preview.cpp) · [Shared model storage](../src/standard/bitmap_preview_model.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MODEL_PREVIEW_DEFAULT_SCENE` | macro / define | [include/flashvm/model_preview.h:13](../include/flashvm/model_preview.h#L13) |
| `FVM_MODEL_PREVIEW_RGB_MAX` | macro / define | [include/flashvm/model_preview.h:14](../include/flashvm/model_preview.h#L14) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
