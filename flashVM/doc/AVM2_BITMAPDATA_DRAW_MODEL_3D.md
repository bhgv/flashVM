# BitmapData.drawModel3D

**0.3084.** For solid preview on the CPU, the fixed position and color MOV shaders accept packed XYZW/RGBA directly. Only triangles crossing a clip plane need the full clipper. This saves an index array, buffer uploads and repeated shader interpretation. Batches still end at 65,535 corners. [Regression test](../tests/graphics_preview_draw.inc) compares pixels and work with indexed drawing and checks cancellation, truncated input, non-finite colors and a replacement shader. GLES and public indexed draws keep their usual paths.

**0.3025 · R17.** [3D camera in the IDE](../../ide/tutorials/viewer-3d.md). One draw per input turn during orbit, pan, zoom and pose changes. Physical GPU tests and direct SDL composition remain open.

**0.3022 · R17.** Viewer and icons use authored NORMAL after the ModelIO transform, including reflected instances. Missing normals keep face lighting. [PLY](../../ide/tutorials/viewer-3d-ply.md) also supports independent vertex colors. CPU and GLES interpolate lit RGB with perspective correction. The single-tint host function [fvm_bitmap_set_model_glb](../include/flashvm/model_preview.h#L36) retains its previous lighting.

Since 0.3018 a GLES3 wire pass clears only color. A wire-first target has no depth texture. The first filled frame adds D24 to the same target. Same-size mode changes keep it, while a wire resize drops it. After a fill, glInvalidateFramebuffer discards private depth when available. This lets tile-based GPUs avoid storing depth to memory. Color remains available for readback or presentation. Smaller meshes reuse a prefix of the edge index buffer. [Mode and counter tests](../tests/graphics_gles_preview_depth.inc).

Since 0.3015 CPU fill shares the point map used for GLES admission and wireframe. CPU fallback after a rejected GLES draw reuses projections within that call. Every new frame recomputes camera coordinates. [Binary STL](../../ide/tutorials/viewer-3d-stl.md) groups exactly equal retained XYZ positions without tolerance. Face normals and colors stay independent. The map is kept when it saves at least one quarter of projections. Tight import budgets keep the expanded path. The [test](../tests/model_preview_glb.cpp) compares pixels and execution work at two solid and two wireframe angles.

[GLB in the IDE with StyxTerminal.previewGLB](STYX_TERMINAL_PREVIEW_GLB.md)

[Direct 3D output into a shared GLES3 texture](MODEL_TEXTURE.md)

[Русский](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md) · [API](API_INDEX.md) · [setModel3D](AVM2_BITMAPDATA_SET_MODEL_3D.md)

`drawModel3D(camera:Array, wire:Boolean = false):Number` renders the retained model uploaded by setModel3D into the receiving BitmapData, using a private perspective camera at z=4. Pass exactly five Numbers:

| Parameter | Units and limits |
| --- | --- |
| yaw, pitch | Degrees, each within ±3600 |
| size | Projected scale, 1–1024 pixels |
| centreX, centreY | Centre in bitmap pixels from top left, each within ±4096 |

With wire=false, the depth test is D24, less-or-equal, with later triangles winning ties. The entire image is replaced; untouched pixels become transparent black (opaque black for opaque BitmapData). Return 1 for reference CPU, 2 for software GLES3, 3 for hardware GLES3, 0 for rejected input or unsupported rendering. Rejection leaves pixels unchanged. The method is synchronous on the owner; allocation and execution-work errors propagate.

AUTO prefers the existing verified hardware GLES3 EGL route. A fixed vertex shader projects the model and computes two-sided flat lighting on the GPU. GLES retains one VBO, linked shader and RGBA8/D24 framebuffer per private device; since v0.2974 an owner-local immutable revision identifies a replacement in constant time without a second CPU geometry copy. Unversioned submissions still compare an exact shadow. Uniform locations are cached at shader link. Camera changes transfer only uniforms and still run the bounded native preflight. The native CPU preflight estimates clipped bounding boxes under the existing 16777216-sample limit; the result uses one color readback, not a depth readback or a prior framebuffer upload. If the driver or bounded admission fails, the reference mesh path remains usable. The label reports the completed path, not merely a detected driver. The IDE still composites BitmapData on the CPU. This is not a GPU-native desktop compositor or a general programmable Stage3D replacement.

Since v0.2973 admission also unions clipped face rectangles with a two-pixel margin. GLES reads only this color region directly into BitmapData scratch rows; the rest receives the known clear color. Completely offscreen models need no color transfer. Depth is never read. Full bitmap publication and its work charge remain. The regression compares every pixel against full readback for varied cameras, near-plane vertices and both draw modes. All 100 paired frames (25 cameras, solid/wire, transparent/opaque bitmap) matched byte for byte on Mesa llvmpipe: 55812 versus 102400 transferred pixels, with 16 empty transfers. This measures transfer volume for the fixture, not physical-GPU FPS.

Since v0.2977 the owner keeps one exact-sized reusable RGBA scratch buffer. After an admitted complete GLES draw and work charge, the buffer exchanges ownership with the writable bitmap pixels; the prior image becomes the next scratch. Equal-size frames need no new allocation. A different byte size releases the old allocation before replacement, so a small bitmap cannot acquire excessive scratch capacity. The renderer policy change or context teardown frees the scratch. Failure never publishes incomplete color; the CPU reference and locked-picture semantics are unchanged.

Since v0.2981, shared mesh points are projected once per GLES preflight rather than once per expanded triangle corner. The immutable compact index map and projection scratch are prepared during setModel3D and reused at draw time; a map is retained only when it removes at least one quarter of projections. Triangle soups keep the expanded path. The exact sample budget, conservative rectangle and CPU fallback are unchanged; clones own separate scratch and dispose releases it. A 64-face fan uses 65 projections instead of 192; the regression compares both paths at 32 cameras, solid/wire, empty and over-budget cases. This reduces native arithmetic, not GPU readback or CPU composition; physical GPU FPS has not been measured.

In v0.2983 the authored viewer also avoids submitting an identical frame
when a toolbar pitch/zoom or wheel zoom is already clamped. The real viewer
regression checks unchanged viewport bytes and unchanged CPU/GLES draw counters
at the zoom limit; changing the camera still submits a fresh frame, including
after switching the renderer policy.

Since v0.2986 the same trusted rectangle bounds GPU color/depth clear and rasterization using GL scissor. A proven empty rectangle writes only the background, without allocating or replacing GPU resources, uploading geometry, submitting primitives, or transferring pixels. The GLES path still completes a logical preview frame (the existing path result and frame counters are retained); it is not a hardware draw benchmark. Tests compare all pixels to unscissored full readback and verify that empty frames, including a change of dimensions/revision, preserve the retained cache. CPU composition and full bitmap publication remain.

With wire=true GLES3 draws all edges in 0x7be6ed without depth testing. A single GL_LINES draw uses up to 24576 retained uint16 indices (six per face), grown only when the next mesh exceeds the retained corner capacity. Admission bounds padded clipped edge spans instead of triangle areas. On rejection or with CPU policy the result is 0 and pixels are unchanged. The viewer uses [BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.md) for CPU fallback. Hardware line antialiasing can differ from Graphics.

Since v0.2991 the optional advertised GLES reverse-row packing (ANGLE or Mesa) writes top-down RGBA directly, without CPU row exchange. The portable route exchanges row segments with bounded stack scratch; both clear only pixels outside the admitted rectangle, rather than clearing pixels immediately overwritten by GL. The 100-pair regression additionally compared the driver path with forced portable packing, with odd-row and wide-stride cases. Mesa llvmpipe advertised ANGLE packing: 0 CPU row pairs exchanged versus 1016 with portable packing. This is reduced CPU work, not physical-GPU FPS or zero-copy composition.

```as3
var image:* = new BitmapData(128, 128, true, 0);
image.setModel3D([[-1,-1,0],[1,-1,0],[0,1,0]], [[0,1,2,0xffaa44]]);
trace(image.drawModel3D([0,0,40,64,64]));
trace(image.drawModel3D([30,15,40,64,64]));
trace(image.drawModel3D([30,15,40,64,64], true));
```

[Renderer policy](STAGE3D_RUNTIME_RENDERERS.md) · [Host counters](FVM_STAGE3D_MESH_RENDERER_INFO.md) · [GLES implementation](../src/capi/gles/preview.cpp) · [Reference and admission](../src/avm2/bitmap_model.cpp)

[Retained VBO/FBO regression](../tests/graphics_gles_model_preview.cpp) · [Real viewer controls](../tests/avm2_viewer3d.cpp) · [Real rig viewer](../tests/avm2_viewer_rig.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
<!-- source-links:end -->
