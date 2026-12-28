# Reference stencil testing (R16)

[Русский](GRAPHICS_STENCIL.ru.md) · [D24S8 attachment](GRAPHICS_DEPTH.md) ·
[AS3 methods](AVM2_CONTEXT3D_STENCIL.md) · [C90 tutorial](../examples/embedding/graphics_depth/README.md)

Stencil uses the existing common D24S8 back attachment, not a separate provider
ABI or graphical resource. Front and back faces have independent comparison
and action triples. The reference convention uses clockwise faces in top-left
screen coordinates. The original face classification survives raster winding
normalization. A shared reference byte and independent read/write masks default
to 0, 255, 255. Successful surface configuration resets both faces to
ALWAYS/KEEP and disables stencil until actions are explicitly set.

In a covered pixel, compare (reference & readMask) against
(stored & readMask) using the existing eight comparison selectors.
Stencil failure takes precedence over depth failure; both passing selects
the pass action. With stencil enabled, evaluate the admitted fragment shader
before applying any stencil action. Discard preserves both attachments, including
the failure-action paths. The selected action produces a byte which is merged
with the previous byte through the write mask; a zero write mask changes nothing.
Only a fragment passing both enabled tests can write color and enabled depth.
Clear remains independent of pipeline masks. Failed submissions roll back color,
depth and stencil together through the existing scratch transaction and work budget.

Eight actions: KEEP, ZERO, SET (reference), INVERT, INCREMENT_SATURATE,
DECREMENT_SATURATE, INCREMENT_WRAP and DECREMENT_WRAP. Saturation clamps
to 0/255; wrap is modulo 256.

- [fvm_graphics_device_set_stencil_actions](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.md)
- [fvm_graphics_device_set_stencil_reference](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.md)

No change to the stable provider v1 structs, GPU-specific stencil state, MSAA or
render-target binding. This is a deterministic reference contract, not an Adobe
pixel comparison. [Native regression](../tests/graphics_depth.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:37](../include/flashvm/graphics_stencil.h#L37) |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:47](../include/flashvm/graphics_stencil.h#L47) |
<!-- source-links:end -->
