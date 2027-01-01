# StyxTerminal.previewGLB

**0.3120.** The payload may also be literal glTF JSON with [one embedded buffer](../../common/modelio/doc/modelio_gltf_embedded_buffer.md). No external files or network addresses are opened. The conversion budget includes JSON without the URI, decoded bytes and the temporary GLB together. The same scene and rig constraints then apply.

[StyxTerminal.previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.md) opens both static scenes and skinned meshes.

**0.3027 · R17.** [Text STL loading through ModelIO](../../ide/tutorials/viewer-3d-stl.md). The CPU and GLES paths share retained geometry and the original source remains available to copy.

**0.3022 · R17.** Viewer and icons use authored NORMAL after the ModelIO transform, including reflected instances. Missing normals keep face lighting. [PLY](../../ide/tutorials/viewer-3d-ply.md) also supports independent vertex colors. CPU and GLES interpolate lit RGB with perspective correction. The single-tint host function [fvm_bitmap_set_model_glb](../include/flashvm/model_preview.h#L36) retains its previous lighting.

[Colored PLY models in the IDE](../../ide/tutorials/viewer-3d-ply.md)

[Русский](STYX_TERMINAL_PREVIEW_GLB.ru.md) · [Workshop](../../ide/tutorials/viewer-3d.md) · [ModelIO](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.md) · [C host](FVM_BITMAP_SET_MODEL_GLB.md)

The local paired AS3 desktop can load a static binary glTF 2.0 scene into the retained geometry of a BitmapData. Install a matching DisVM desktop module, AS3 movie and Styx player with `FVM_BUILD_MODELIO=ON`. Run `./8.sh` and open **Files → 3D viewer → Open**. Choose `planet.glb` in the installed models directory, or run `python3 ide/build_glb_example.py planet.glb` in the checkout to generate a copy in the current workspace. The status shows 1,216 faces. Drag to orbit and press **Wireframe** twice.

## Calling from a paired movie

```as3
import flashvm.StyxTerminal;
var port:* = StyxTerminal;
var count:Number = port.previewGLB(surface, payload);
if (count > 0) {
    surface.drawModel3D([0, 0, 135, 298, 159]);
}
```

The [desktop renderer](../../ide/as3/MeshViewRenderer.as3) borrows a live, writable BitmapData as `surface`. The string `payload` contains standard Base64 of a complete trusted GLB without a URL or prefix. The [DisVM service](../../ide/dis/app/desktop-viewer-files.b) reads a single snapshot over VFS. The [worker](../../ide/as3/WorkspaceFileJob.as3) requests operation B on the existing source port. A successful response contains k followed by the encoded bytes. The view drops stale replies and strips k before submitting the model on the movie owner.

The [player method](../src/styxrpc/player_terminal_avm2.cpp) accepts only the local paired root in legacy-local or explicitly trusted mode. The decoder runs synchronously without I/O. It takes the declared default scene, bakes transforms, centres geometry and fits it to the unit sphere. Before lighting, each primitive gets the sRGB conversion of its linear RGB `baseColorFactor`. A missing material selects #55C6CB, an empty material selects white. The shared chooser uses the same colors for its icons. Embedded triangle geometry only. External files, skinning, animation, textures, alpha and physically based lighting remain unsupported. Use only trusted models.

On success the positive triangle count lets the example [draw](AVM2_BITMAPDATA_DRAW_MODEL_3D.md) at the given camera. The call itself leaves pixels unchanged. The bitmap owns the model until replacement, release via `setModel3D([], [])` or disposal. Copying text is disabled for binary files. Invalid input, an empty scene, unsupported features or a disabled decoder return zero without replacing the previous mesh. VM work or allocation errors can abort the call. The native host entry retains its own empty-scene semantics.

[Limits](../../docs/LIMITS.md) · [Generated example](../../ide/build_glb_example.py) · [Paired SDL test with --glb](../../ide/tests/check_as3_file_dialog.py) · [CPU and EGL checks](../tests/model_preview_glb.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
<!-- source-links:end -->
