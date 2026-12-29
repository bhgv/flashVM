# Reference render-to-texture (R16)

[Русский](GRAPHICS_RENDER_TARGET.ru.md) · [Drawing](GRAPHICS_DRAW.md) · [Texture sampling](GRAPHICS_AGAL_TEXTURE.md) · [Two-pass C90 tutorial](../examples/embedding/graphics_draw/README.md)

A texture may be the output of one pass and the sampled input of another. The
reference CPU backend uses its normal indexed triangle rasterizer and the
existing texture registry rather than creating a second rendering engine.
This native scoped interface is intended for portable application hosts;
it is not yet a claim of full ActionScript Context3D render-target semantics.

## Lifecycle

1. Configure the backbuffer and create a live RGBA8/RGBA16F texture (2D or cube).
2. [Select a face](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.md) or [a multisample scope](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md). Mip zero is
   selected, with a viewport matching that face. The optional temporary
   D24S8 allocation is independent of the backbuffer and charged to the
   device byte limit.
3. [Clear](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md) or
   [draw](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.md). Each successful operation
   commits directly into the face. The common renderer stages a draw and
   commits its complete color and optional depth/stencil only on success.
4. [Return to back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.md), bind that texture
   to an fs slot, and draw another pass. Sampling the selected destination
   in an active shader is rejected before raster work, even if all fragments
   would fail depth. An unused slot holding that texture is allowed.
5. Present normally. Front readback always remains backbuffer-sized.
   A successful present, configure, target disposal or loss ends the scope;
   a failed provider operation does not.

## State and limits

The texture scope borrows its texture token. It owns temporary D24S8 and optional additional color samples;
unbinding releases those arrays and restores the previous
backbuffer pipeline and stencil state. The texture's color persists. The
scope starts with full viewport and disabled scissor. It inherits the
preceding scope's non-viewport pipeline fields, except depth/stencil when
disabled, and edits within it are isolated from the saved backbuffer state.
Selecting again starts a fresh attachment; no depth content is promised across
target scopes. Geometry, program, constants and texture slots stay device-wide.
Both faces and mips not selected remain unchanged. No implicit mip generation,
MRT, hardware target or Adobe pixel parity
is claimed. The [ActionScript wrapper](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) uses this scope with a first-clear gate. R27 remains responsible for later clear/depth-retention behavior; global historical pipeline state across target switches is not claimed.

The [native regression](../tests/graphics_render_target.c) exercises exact
2D and cube pixels, D24S8 isolation, bad second triangle rollback, feedback,
budget/resize failure, disposal, present and device loss.

Use [fvm_graphics_device_render_size](FVM_GRAPHICS_DEVICE_RENDER_SIZE.md) for active dimensions; presented front dimensions remain unchanged. Single-sample scoped drawing delegates to the one-shot C APIs; [2x/4x/8x scopes](GRAPHICS_MULTISAMPLE.md) retain independent samples and resolve after successful draws, using the same rasterizer.

[Active target copy](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md) reads current back or selected face without present or target mutation, distinct from front readback.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU only. The output texture retains its own physical format.

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) — 0.2827, independent blend/masks and optional retained MSAA sample arrays.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `fvm_graphics_device_render_size` | function | [include/flashvm/graphics_target.h:54](../include/flashvm/graphics_target.h#L54) |
<!-- source-links:end -->
