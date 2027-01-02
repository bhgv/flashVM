# StyxTerminal.previewModelGLB

**0.3133.** A build without PNG/JPEG decoders checks the embedded image signature but skips the encoded body, so corruption beyond the signature may go undetected. Skinned GLB geometry, weights and clips still load with tint #55C6CB. With decoders enabled, decode failures still preserve the previous mesh.

**0.3120.** The payload may also be literal glTF JSON with [one embedded buffer](../../common/modelio/doc/modelio_gltf_embedded_buffer.md). No external files or network addresses are opened. The conversion budget includes JSON without the URI, decoded bytes and the temporary GLB together. The same scene and rig constraints then apply.

[Embedded GLB animation](STYX_TERMINAL_PREVIEW_MOTION_GLB.md)

[Русский](STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md) · [ModelIO](../../common/modelio/doc/modelio_gltf_decode_skin.md) · [previewGLB](STYX_TERMINAL_PREVIEW_GLB.md)

```as3
var port:* = StyxTerminal;
var model:* = port.previewModelGLB(surface,payload);
```

Use flashvm.StyxTerminal in the paired IDE root with a player built with FVM_BUILD_MODELIO=ON. Pass a live writable BitmapData in surface and standard Base64 of a complete trusted GLB 2.0 in payload. The [terminal](../src/styxrpc/player_terminal_avm2.cpp) verifies the owner and LegacyLocal or LocalTrusted origin synchronously. It decodes the VFS snapshot from Base64 once. No file reads, I/O cancellation or guest callbacks occur during import.

Static scenes return the positive triangle count as in previewGLB. A skinned mesh returns an Array. The first five numbers give center XYZ, radius and face count. Each following group of nine holds name, parent index (−1 at the root), local XYZ and XYZW quaternion. The [viewer](../../ide/as3/MeshViewRenderer.as3) creates a RigMesh3D and retains normalization for independent motion. BitmapData owns the geometry until replacement or disposal. Drawing updates pixels later.

The ModelIO profile admits one hierarchy and one primitive. Embedded PNG or JPEG maps use one clamped nearest texel at each triangle UV centroid when image codecs are present. The default tint is #55C6CB. Per-pixel textures, PBR and transparency remain open. Unsupported models, malformed data or decoder budget refusal return zero with the previous mesh intact. VM resource failures may interrupt the call.

[Tutorial](../../ide/tutorials/viewer-motion.md) · [Paired test](../../ide/tests/check_viewer_motion.py) with `--glb --sample woman-high --clip wave --format md5anim`.
