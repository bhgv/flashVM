# Reference backbuffer multisampling (R16)

[Русский](GRAPHICS_MULTISAMPLE.ru.md) · [Graphics draw](GRAPHICS_DRAW.md) · [Tutorial](../examples/embedding/graphics_multisample/README.md)

The built-in CPU device can keep 2 or 4 color and optional D24S8 samples
per backbuffer pixel. The ordinary RGBA8 back/front pair, provider callback
ABI and public device configuration structs are unchanged. The retained
sample arrays are owned by the common device, not by the caller or a GPU.
The renderer evaluates each covered sample (sample-rate shading, not a
claim of hardware pixel-rate MSAA equivalence).

| Samples | Pixel-local (x,y) offsets in sampling order |
| --- | --- |
| 1 | (0.5, 0.5) |
| 2 | (0.25, 0.25), (0.75, 0.75) |
| 4 | (0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875) |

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

For P pixels and N=2 or 4, retained surfaces cost 8P+4PN bytes,
plus 4PN for optional D24S8. Existing N=1 retains only 8P plus optional 4P.
Resources share the same logical device limit; draw scratch and resolved
scratch are bounded by these extents, outside the retained budget. Metered
draws charge each sample visit, per-sample texture reads, copy work and
resolve work. D24S8 readback uses pixel-major sample order, four bytes per
sample; color readback is ordinary resolved RGBA8.

## API

- [fvm_graphics_device_configure_reference_multisample](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.md)
- [fvm_graphics_device_reference_samples](FVM_GRAPHICS_DEVICE_REFERENCE_SAMPLES.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md)

Texture target scopes are single-sample and do not change backbuffer
samples. Successful resize, loss and destruction release retained samples.
No 8x, hardware MSAA, RTT multisampling, explicit GPU resolve, historical
Adobe sample pattern/precision certification.
[AS3 configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md) admits
0, 2 and 4 through this same path; the source-built SWF13 acceptance test
requires ASC and remains to be run.

[Implementation](../src/capi/graphics_multisample.c) · [Independent test](../tests/graphics_multisample.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:30](../include/flashvm/graphics_multisample.h#L30) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_reference_samples` | function | [include/flashvm/graphics_multisample.h:39](../include/flashvm/graphics_multisample.h#L39) |
<!-- source-links:end -->
