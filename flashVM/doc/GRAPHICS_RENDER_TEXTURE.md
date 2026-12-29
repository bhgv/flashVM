# Native one-shot reference render-to-texture (R16)

[Русский](GRAPHICS_RENDER_TEXTURE.ru.md) · [Common draw](GRAPHICS_DRAW.md) · [RGBA8 texture](GRAPHICS_TEXTURE.md) · [Tutorial C90](../examples/embedding/graphics_draw/README.md)

Render-to-texture (RTT) makes a completed rendered image available to another shader. A camera image, shadow map, texture processing pass or offscreen UI can eventually use this mechanism. This implementation supplies the shared CPU color primitive, not an installed graphics driver. Persistent selection is a separate scope.

[`fvm_graphics_device_draw_triangles_to_texture`](../include/flashvm/graphics_draw.h#L108) accepts a live local texture (2D or cube), explicit zero-based face and mip, a typed index buffer and triangle range. It uses exactly the same bound AGAL pair, vertex bindings, constants, sampler slots, clipping, perspective varyings, color masks and blending as drawing the backbuffer. There is only one shader decoder and rasterizer. The target's own dimensions define the full viewport by default; an optional exact-size pipeline snapshot can define a viewport, scissor, culling, blend and RGBA write mask inside that target. Current device backbuffer state is not copied implicitly. Depth test/write are rejected and stencil is disabled for this color-only entry.

The common preflight validates the target, geometry range and pipeline before any read. A zero triangle range returns OK after this validation without shader invocation, provider callbacks or work charges. Nonempty work requires the selected uploaded program, matching texture slots and the provider geometry-read callback. Any referenced slot holding the target **object**, even another face/mip, is rejected (no read/write feedback). An unused binding of the same target is allowed.

One private packed copy of exactly the selected mip is read, rasterized and finally uploaded in a single transactional provider call. The provider contract preserves data on failed upload. Any earlier geometry, read, arithmetic, budget or cancellation error discards scratch. No other face, mip, back or front buffer, depth/stencil, pipeline or present_id changes. No configured backbuffer or reference surface callback table is required. The texture's retained allocation is already charged; transient scratch is bounded by the validated face/mip size. Optional work uses the same triangle/sample/texel limits and two 4096-byte-rounded color copies as backbuffer draw.

The output remains a normal RGBA8 texture that can be bound with [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.md) and sampled by [AGAL tex](GRAPHICS_AGAL_TEXTURE.md). [fvm_graphics_texture_read](FVM_GRAPHICS_TEXTURE_READ.md) copies exactly one subresource synchronously for CPU inspection; it does not allocate or expose provider storage.

The [native regression](../tests/graphics_render_texture_fixture.inc) covers no-backbuffer rendering, rectangle/mip and cube face isolation, unchanged budget/present state, invalid second triangle, cancellation, pipeline bounds/masks, feedback and sampling the result in a second draw. The C90 example produces the same exact RGBA value after a second pass.

Not included in this primitive: MSAA, resolves, automatic mip generation or real GPU FBO/image-view implementations. They can reuse this color primitive and its tests without another CPU rasterizer.

The [explicit D24S8 variant](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.md) admits depth and stencil with caller-owned initialized storage at the selected mip size. Color and depth are one transaction; the caller can reuse depth across draws. The scoped attachment uses this variant.

The [native scoped target](GRAPHICS_RENDER_TARGET.md) now delegates to these one-shot C APIs; its [AS3 binding](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) performs managed selection and historical first-clear checks.

Since 0.2823 the separate [MRT transaction](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.md) supports mixed finite RGBA16F and RGBA8 levels with [blending since 0.2825](GRAPHICS_AGAL2.md#half-blend-02825). This does not change the scoped texture target API, clear/resolve semantics or guest admission.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_to_texture` | function | [include/flashvm/graphics_draw.h:108](../include/flashvm/graphics_draw.h#L108) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../include/flashvm/graphics_texture.h#L143) |
<!-- source-links:end -->
