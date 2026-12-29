# CPU baselineExtended reference — R24

Since v0.2778 FlashVM lets a host explicitly opt into a software implementation
of part of the FP11.8/SWF21+ profile. This is a portability/testing extension,
not a GPU claim or an exact reproduction of Adobe's hardware requirement.
Without opt-in the request still fails asynchronously.

```c
fvm_stage3d_configure_extended_reference(context, 128UL * 1024UL * 1024UL);
```

The runtime must have a corresponding configured memory limit. Per-device
budget: 96..256 MiB (a full 4096² mip chain costs 89,478,484 bytes, plus other
resources). Zero disables admission, not live generations. The policy applies
at the request-service boundary. A repeated request with the same budget
retains its generation; a changed budget creates a new generation. Loss
repeats the original profile request; if disabled, it fails.
`requestContext3DMatchingProfiles` still requires GPU hardware.

- `createTexture`: RGBA8 POT up to 4096×4096, 13 levels; 4096 admission requires a SWF21/FP11.8 caller.
- `createRectangleTexture`: RGBA8 NPOT up to 4096×4096, one level, clamp/no-mip.
- The 2048 side cap remains for baseline, cube and DXT/ATF; packed formats are open.
- Older callers cannot allocate, upload or bind a borrowed large texture.
- The provider and driverInfo remain software; hardware-specific limits, AGAL2 and exact historical compatibility remain open.

Verification: [C90 4096](../tests/graphics_texture_extended.c), [ABC textures](../tests/avm2_stage3d_rectangle.cpp), [ABC profiles](../tests/avm2_stage3d_profile_matching.cpp).

[FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED](FVM_GRAPHICS_TEXTURE_LAYOUT_EXTENDED.md) · [FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED](FVM_GRAPHICS_TEXTURE_CREATE_EXTENDED.md) · [FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE](FVM_STAGE3D_CONFIGURE_EXTENDED_REFERENCE.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_configure_extended_reference` | function | [include/flashvm/stage3d.h:88](../include/flashvm/stage3d.h#L88) |
<!-- source-links:end -->
