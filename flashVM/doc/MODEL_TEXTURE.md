# Direct GLES3 model textures

**0.3058.** A repeated [presentModel3D call](../src/avm2/bitmap_model.cpp) with the same model revision, pose, five camera fields and drawing mode can reuse its [coverage check](../src/capi/preview_admission.hpp). This saves a projection pass while retaining the execution charge, texture draw and screen update. Editing the bitmap, changing the camera or switching edges and faces forces a new check.

Run the [viewer replay](../../ide/tests/check_as3_file_dialog.py) with the same `--disvm`, `--movie`, `--player` and `--font` as the direct test. Choose `--auto-renderer` to check `./8.sh --renderer auto` against the probe in both execution modes. On a hardware driver, opening, zooming and orbiting the PLY must produce at least three direct frames with hardware=1 and zero CPU mesh draws. On a CPU fallback the test requires CPU draws only. Choose `--require-hardware` to reject a software driver or missing GPU. The separate `--direct` diagnostic can run on llvmpipe.

**0.3049.** [presentModel3D](../src/avm2/bitmap_model.cpp) now uses the indexed point map when available. It records the checked mesh revision only on successful presentation. The [texture backend](../src/capi/model_texture.cpp) can skip the second projection and sample count for that same bitmap, mesh and pose revision, five camera values and fill or wire mode. It still compares the geometry before sharing GPU storage across VM owners. [Regression coverage](../tests/graphics_gles_model_texture.cpp) marks projection scratch and checks reuse, camera changes, mode switches, revision rollover, edits and pixel materialization.

**0.3045.** The [skin shader](../src/capi/gles/preview_skin.inc) now draws unlit edges from the same weighted vertices as the faces. Each VAO binds the index buffer of the requested mode even on a cache hit. Camera motion and mode changes keep the previous joint uniforms. The [grid test](../tests/graphics_gles_model_skin.inc) exercises 120 poses and six extra mode switches with one geometry upload and 120 palette uploads. An incomplete or excessively large projected bound takes the exact CPU path.

**0.3040.** With a static desktop, a new mesh pose needs no repeat upload of the desktop pixels. On a changed layer the [shared update code](../frontend/common/sdl_window_damage.inc) compares 64-pixel bands, trims identical rows and merges adjacent matching bounds. The model still gets a swap when neither plane changed. Each layer still requires CPU rasterization and comparison.

The [index batch](../src/avm2/bitmap_mesh.cpp) ends at 65,535 entries, a whole number of triangles. [Point maps](../src/capi/preview_mesh.hpp) reserve the all-ones 32-bit value. These limits are derived from the unsigned index types to build under C++98 toolchains that omit the optional stdint limit macros.

The [Linux SDL/GLES test](../frontend/tests/retained_gles.cpp) moves a red triangle between two positions, reads both positions before each swap and counts SDL_UpdateTexture calls. In a desktop build run `ctest -V -R flashvm_frontend_retained`. The test expects 100 frames, two desktop uploads and zero stale pixels. It skips if SDL cannot provide a shared ES3 context. The [dummy-driver test](../frontend/tests/retained_model.inc) also changes the overlay and background independently, checks row padding, injects a failed upload and verifies recovery, resize and normal presentation.

**v0.3039.** [Skeletal poses](../../ide/tutorials/viewer-3d-rig.md) work with shared and host-owned targets. The [renderer](../src/capi/model_texture.cpp) compares bind points, weights and faces across matching owner-local revision numbers. Pose-only edits reuse the VBO. The [owner test](../tests/graphics_gles_model_texture.cpp) simulates equal tickets with different geometry.

**0.3034.** Both [server waits](../ports/gles/egl_shared.cpp) use the all-ones value of GLuint64 required for GL_TIMEOUT_IGNORED. The [preview ticket](../src/core/stage_planes.hpp) and [upload counter](../src/capi/gles/preview.cpp) use the unsigned limits of their own types. This keeps strict C++98 builds independent of ULL literals in Android and macOS headers and of optional MinGW limit macros. [Ticket exhaustion](../tests/avm2_model_preview.cpp) still selects the byte comparison path.

**0.3032 · AS3 viewer.** Start `./8.sh` and open a model. With a hardware EGL ES3 context the window can request **GPU direct**. `--renderer gles3-software` also allows a diagnostic driver (**GLES3 SW direct**). Use `--renderer cpu` to compare. On exit, `FlashVM direct model hardware=1 frames=N` counts frames actually presented using hardware. A zero hardware flag denotes software. The ordinary mesh counters still include thumbnails.

The [viewer](../../ide/as3/Viewer3D.as3) opts into **BitmapData.presentModel3D(camera, wire)** on its transparent display surface. Codes 4 and 5 indicate a deferred hardware or diagnostic request. Use drawModel3D or drawModelWire3D for readable pixels. A [root capture](../src/render/movie_raster_model.inc) accepts one whole, unscaled rectangle with integer translation and unchanged color. A [private producer](../frontend/common/sdl_window_model.inc) renders it on the SDL owner, leaving the previously displayed texture intact. The worker draws the commands before and after the rectangle to separate RGBA surfaces. Menus, skeletons and other windows retain their original order. A model change needs a full scene capture. Closed or hidden viewers revert to ordinary presentation.

The [paired regression](../../ide/tests/check_as3_file_dialog.py) accepts `--direct` with the same four paths as `--camera-burst`. It runs the shared picker, PLY zoom and orbit in both execution modes and checks rendered pixels plus the presentation count using SDL offscreen and surfaceless EGL.

**0.3031.** The [desktop bridge](../src/capi/model_texture_host.h) can use a bound host texture as the color attachment. The host owns the storage and supplies a complete RGBA8 level zero matching the bitmap extent. The [producer](../src/capi/gles/preview.cpp) detaches this texture before the return fence, even on an incomplete framebuffer. The compositor must bind it again before sampling. The usual private target remains available to other calls. Both paths use [driver classification](../ports/gles/egl_probe.cpp) without a readback probe for shared contexts. The [GLES test](../tests/graphics_gles_model_texture.cpp) alternates two external targets, checks their contents from the host, rejects an absent binding and the producer's own texture, then resumes private drawing.

Since 0.3018 a GLES3 wire pass clears only color. A wire-first target has no depth texture. The first filled frame adds D24 to the same target. Same-size mode changes keep it, while a wire resize drops it. After a fill, glInvalidateFramebuffer discards private depth when available. This lets tile-based GPUs avoid storing depth to memory. Color remains available for readback or presentation. Smaller meshes reuse a prefix of the edge index buffer. [Mode and counter tests](../tests/graphics_gles_preview_depth.inc).

[Русский](MODEL_TEXTURE.ru.md) · [API index](API_INDEX.md) · [GLB import](FVM_BITMAP_SET_MODEL_GLB.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.md)

A native compositor with an EGL OpenGL ES 3 context can sample a retained model directly. The renderer creates its own pbuffer and GLES3 producer context in the host share group. It leaves window ownership, composition and swap with the host. A GPU fence orders earlier host draws before texture reuse and another orders producer commands before host sampling. There is no per-frame CPU image, pixel transfer or CPU fence wait in this path. Driver calls may still block. Creation also avoids a readback probe. A software EGL driver remains software.

Include `<flashvm/model_texture.h>` and link FlashVM. The host supplies its own EGL context, an already populated BitmapData and its GLES compositor. The dimensions and alpha mode come from that bitmap. This is separate from AS3 drawModel3D, which must continue to publish readable pixels. The SDL viewer uses its own pair of bound textures for direct presentation.

## fvm_model_texture_open

```c
FVM_Result fvm_model_texture_open(FVM_ModelTexture **out);
```

Open once on the current EGL GLES3 host thread. The opaque renderer owns its producer, one RGBA8/D24 target, shader and model cache. It retains no VM pointers. Keep the original display and context alive until close. Serialize all access on that thread. Success stores a new handle. A null output is invalid. Missing current context, sharing, sync, libraries, or GLES build support gives [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Renderer allocation can give [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Failure leaves the output unchanged.

## fvm_model_texture_draw

```c
FVM_Result fvm_model_texture_draw(FVM_ModelTexture *renderer,
    FVM_Context *context, FVM_Object *bitmap, const double *camera,
    int wire, unsigned int *texture);
```

Use the original EGL host context on the idle VM owner thread. Root the bitmap until return. Five doubles specify yaw and pitch in degrees (absolute value at most 3600), radius in pixels (1–1024), then centre X and Y in top-down pixels (absolute value at most 4096). Wire 0 draws lit faces, 1 draws cyan edges. Geometry and sample bounds are the same as for the retained AS3 model. Even a fully offscreen frame clears the whole output. No automatic CPU fallback occurs.

On [FVM_OK](../include/flashvm/flashvm.h#L44) **rebind** the returned name to GL_TEXTURE_2D after every draw, even when unchanged. Sample straight RGBA8 with v=1 at the top. Do not write, delete, change parameters or use it from another context. The image expires on the next attempt or close. Underlying bitmap bytes remain untouched. Errors leave the output variable unchanged. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) covers invalid camera, flags, pointers, bitmap, owner or current context. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) means no model. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) indicates the sample limit or disabled backend. [FVM_ERROR](../include/flashvm/flashvm.h#L45) indicates driver or synchronization failure. Recreate the renderer after such a failure.

## fvm_model_texture_close

```c
void fvm_model_texture_close(FVM_ModelTexture *renderer);
```

Finish issuing sampling commands, detach the texture from host bindings/attachments and close with the original context current. The handle is consumed. Null is harmless. No display termination or window destruction occurs.

## Host use

```c
FVM_ModelTexture *view = NULL;
unsigned int color = 0;
double camera[5] = {0, 0, 120, 298, 159};
if (fvm_model_texture_open(&view) == FVM_OK) {
    if (fvm_model_texture_draw(view, context, bitmap, camera, 0, &color) == FVM_OK) {
        glBindTexture(GL_TEXTURE_2D, color);
        /* Issue host draw commands here. */
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    fvm_model_texture_close(view);
}
```

Keep the handle across camera changes in an interactive host. The [executable host test](../tests/graphics_gles_model_texture.cpp) reads the shared output solely as a test oracle. It checks 100 alternating positions, a wireframe, an offscreen clear, unchanged host bindings, refusal without the original context and unchanged BitmapData.

[Header](../include/flashvm/model_texture.h) · [Renderer](../src/capi/model_texture.cpp) · [Fences](../ports/gles/egl_shared.cpp) · [GLES draw](../src/capi/gles/preview.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_model_texture_close` | function | [include/flashvm/model_texture.h:49](../include/flashvm/model_texture.h#L49) |
| `fvm_model_texture_draw` | function | [include/flashvm/model_texture.h:41](../include/flashvm/model_texture.h#L41) |
| `fvm_model_texture_open` | function | [include/flashvm/model_texture.h:24](../include/flashvm/model_texture.h#L24) |
| `FVM_ModelTexture` | struct | [src/capi/model_texture.cpp:24](../src/capi/model_texture.cpp#L24) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
