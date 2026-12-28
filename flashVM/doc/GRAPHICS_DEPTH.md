# Reference D24S8 attachment (R16)

[Русский](GRAPHICS_DEPTH.ru.md) · [Color draw](GRAPHICS_DRAW.md) ·
[AS3 depth API](AVM2_CONTEXT3D_DEPTH.md) · [C90 tutorial](../examples/embedding/graphics_depth/README.md)

An optional common back attachment stores D24 unorm as three little-endian
bytes, plus one S8 byte, per sample (one per pixel or [2/4 reference samples](GRAPHICS_MULTISAMPLE.md)). It shares the device's retained budget
with two RGBA8 surfaces and buffers. Configure initializes all depth to 1
and stencil to zero. The old surface configure releases D24S8; context loss
releases it along with other resources. Allocation and provider admission
are transactional, including dimension and budget changes.

Depth testing compares quantized incoming depth and stored depth using the
eight compare selectors. Incoming z/w is affine in screen barycentrics,
unlike shader varying interpolation. The chosen native reference rule
rounds to nearest 24-bit sample, with endpoints clamped. Depth writes can
be enabled independently; discard does not update depth. Color and depth
scratch images publish only when the entire indexed submission succeeds.
Stencil is retained, independently clearable and used by the [reference stencil pipeline](GRAPHICS_STENCIL.md) when configured; default operations preserve it.

## API

- [fvm_graphics_device_configure_reference_depth](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_DEPTH.md)
- [fvm_graphics_device_has_reference_depth](FVM_GRAPHICS_DEVICE_HAS_REFERENCE_DEPTH.md)
- [fvm_graphics_device_clear_reference](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.md)
- [fvm_graphics_device_read_reference_depth](FVM_GRAPHICS_DEVICE_READ_REFERENCE_DEPTH.md)
- [fvm_graphics_device_set_depth_state](FVM_GRAPHICS_DEVICE_SET_DEPTH_STATE.md)

The reference surface provider ABI remains unchanged; common device owns the
attachment, so old providers may reject unavailable depth state.
Scratch adds a copy of color and active D24S8, plus a resolved color buffer
for a multisample backbuffer. Metered draw charges copies and resolve.
No GPU depth/stencil, multisampled RTT, physical device or independent Adobe raster comparison yet.
[Native depth regression](../tests/graphics_depth.c).

The clear/read/has operations address D24S8 of the [active target](GRAPHICS_RENDER_TARGET.md), not just back.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_clear_reference` | function | [include/flashvm/graphics_depth.h:44](../include/flashvm/graphics_depth.h#L44) |
| `fvm_graphics_device_configure_reference_depth` | function | [include/flashvm/graphics_depth.h:27](../include/flashvm/graphics_depth.h#L27) |
| `fvm_graphics_device_has_reference_depth` | function | [include/flashvm/graphics_depth.h:33](../include/flashvm/graphics_depth.h#L33) |
| `fvm_graphics_device_read_reference_depth` | function | [include/flashvm/graphics_depth.h:54](../include/flashvm/graphics_depth.h#L54) |
| `fvm_graphics_device_set_depth_state` | function | [include/flashvm/graphics_depth.h:61](../include/flashvm/graphics_depth.h#L61) |
<!-- source-links:end -->
