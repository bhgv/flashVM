# Reference stencil operations (R16)

[Русский](GRAPHICS_STENCIL.ru.md) · [D24S8 attachment](GRAPHICS_DEPTH.md) · [AS3](AVM2_CONTEXT3D_STENCIL.md) · [C90 tutorial](../examples/embedding/graphics_depth/README.md)

Stencil is an unsigned byte accompanying the 24-bit depth value. Applications
can mark regions, compose masks, or count triangle coverage without writing color.
The common reference rasterizer snapshots independent clockwise/front and
counterclockwise/back face records. Culling still rejects triangles before any
sample changes. Stencil works with D24S8 even if depth comparison/write are off.

The FlashVM reference sequence is depth comparison, then masked reference
comparison (reference OP stored) if depth passes. Each outcome chooses an
operation, and an AGAL discarded fragment leaves all attachments unchanged.
Color and depth writes require both tests to pass. When a failed test selects
KEEP, the fragment can be skipped entirely. Every update merges the newly
computed byte with the original using the write mask.

| Action | New byte before write mask |
| --- | --- |
| KEEP | Previous byte |
| ZERO | 0 |
| SET | Reference |
| INVERT | Bitwise complement |
| INCREMENT_SATURATE / DECREMENT_SATURATE | Increment/decrement within 0..255 |
| INCREMENT_WRAP / DECREMENT_WRAP | Increment/decrement modulo 256 |

Separate masks allow independent bit fields. Clear uses the selected attachment
mask, not the draw write mask. Successful configure establishes reference 0,
read/write masks 255, both faces ALWAYS/KEEP/KEEP/KEEP. No additional pixel
storage beyond D24S8. The whole draw still commits the color and D24S8 scratch
atomically, and work metering accounts for the extra copy even when only stencil
is active. The old provider structures remain unchanged.

## API

- [fvm_graphics_device_set_stencil_actions](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.md)
- [fvm_graphics_device_set_stencil_reference](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.md)
- [fvm_graphics_device_get_stencil](FVM_GRAPHICS_DEVICE_GET_STENCIL.md)

CPU reference only. The NONE face selector edits neither record; exact Adobe
winding, NONE behavior, edge rounding and physical GPU behavior require later
comparison. No MSAA or render-to-texture stencil yet. See the [native regression](../tests/graphics_depth.c).

With a selected [native texture scope](GRAPHICS_RENDER_TARGET.md), clear/draw, pipeline and depth/stencil address that target. Readback reads front; successful present and configure end the scope.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_stencil` | function | [include/flashvm/graphics_stencil.h:79](../include/flashvm/graphics_stencil.h#L79) |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:62](../include/flashvm/graphics_stencil.h#L62) |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:71](../include/flashvm/graphics_stencil.h#L71) |
<!-- source-links:end -->
