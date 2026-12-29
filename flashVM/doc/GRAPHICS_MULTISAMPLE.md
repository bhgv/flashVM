# Reference backbuffer and texture multisampling (R16)

[Русский](GRAPHICS_MULTISAMPLE.ru.md) · [Graphics draw](GRAPHICS_DRAW.md) · [Tutorial](../examples/embedding/graphics_multisample/README.md)

The built-in CPU device can keep 2, 4 or 8 color and optional D24S8 samples
per backbuffer or selected texture pixel. The ordinary RGBA8 back/front pair, provider callback
ABI and public device configuration structs are unchanged. The retained
sample arrays are owned by the common device, not by the caller or a GPU.
The renderer evaluates each covered sample (sample-rate shading, not a
claim of hardware pixel-rate MSAA equivalence).

| Samples | Pixel-local (x,y) offsets in sampling order |
| --- | --- |
| 1 | (0.5, 0.5) |
| 2 | (0.25, 0.25), (0.75, 0.75) |
| 4 | (0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875) |
| 8 | (1,11), (3,3), (5,15), (7,7), (9,9), (11,1), (13,13), (15,5), each divided by 16 |

Clip, cull, scissor and top-left coverage are shared by all paths.
Depth/stencil, discard, blending, write masks and fragment evaluation are
independent per sample. Perspective varyings and texture derivatives use
the same position and one-pixel helper offsets as the single-sample path.

A successful draw resolves each straight RGBA8 channel independently by
rounding the average of all sample bytes to nearest (ties upward). No gamma
correction or alpha-premultiplication adjustment is implied. The resolved
back is published only on success; per-sample color and depth remain retained
for the next draw, clear and present. The front is updated only by present.
A failed geometry, shader, budget, cancellation or resolve preflight preserves
the previous color and depth/stencil, including individual samples.

For P pixels and N=2, 4 or 8, retained surfaces cost 8P+4PN bytes,
plus 4PN for optional D24S8. Existing N=1 retains only 8P plus optional 4P.
Resources share the same logical device limit; draw scratch and resolved
scratch are bounded by these extents, outside the retained budget. Metered
draws charge each sample visit, per-sample texture reads, copy work and
resolve work. D24S8 readback uses pixel-major sample order, four bytes per
sample; color readback is ordinary resolved RGBA8.

## API

- [fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.md)
- [fvm_graphics_device_set_render_texture_multisample](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.md)
- [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md)

A texture scope may independently select 1/2/4/8 samples; its extra retained
color costs 4PN (RGBA8) or 8PN (RGBA16F) and optional D24S8 costs 4PN for N > 1, plus the already allocated
single-sample texture (N=1 has only optional 4P auxiliary bytes). A new scope
starts with the resolved base face, fresh depth=1/stencil=0. Clear or external
upload to that face invalidates cached colors; the next draw charges and
expands the resolved pixels into all samples in its private scratch. Each
successful draw resolves back to the texture; samples persist until end of
scope, not across selection. Failure preserves the prior contents. Other
faces/mips and the backbuffer remain independent. Successful target disposal,
present, resize, loss and destruction release the temporary arrays.

No hardware MSAA, MRT, implicit mip generation, explicit GPU resolve or
historical Adobe sample pattern/precision certification.
[AS3 configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) and
[setRenderToTexture](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) admit 0, 2, 4
and 8; the source-built SWF13 acceptance test requires ASC and remains to be run.

[Implementation](../src/capi/graphics_multisample.c) · [Independent test](../tests/graphics_multisample.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.md#half-scope-02826) — CPU half clear normalizes bytes, copy saturates to RGBA8. Exact half read and D24S8 sizes are independent.

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.md) — 0.2827, independent blend/masks and optional retained MSAA sample arrays.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:59](../include/flashvm/graphics_multisample.h#L59) |
| `fvm_graphics_device_set_render_texture_multisample` | function | [include/flashvm/graphics_multisample.h:50](../include/flashvm/graphics_multisample.h#L50) |
<!-- source-links:end -->
