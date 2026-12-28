# fvm_graphics_atf_probe

[Русский](FVM_GRAPHICS_ATF_PROBE.ru.md) · [ATF](GRAPHICS_ATF.md) · [Header](../include/flashvm/graphics_atf.h) · [Source](../src/capi/graphics_atf_parse.c)

```c
#include <flashvm/graphics_atf.h>
FVM_Result fvm_graphics_atf_probe(const void *data, size_t available_bytes,
    FVM_GraphicsAtfInfo *out);
```

Call with stable nonnull input of accessible length available_bytes starting at ATF. Set out->struct_size to sizeof(*out). Success copies encoded_bytes (whole declared prefix), format, width/height in pixels, faces, levels and RGBA bytes. No allocation, no I/O, no device; thread-independent. Non-OK leaves out unchanged. INVALID_ARGUMENT: invalid signature, dimensions, framing, lengths or pointer. UNSUPPORTED: non-raw/unknown version, versioned cube, nonempty excluded mip tail or no complete DXT/ETC1/PVRTC1 or v3 ETC2 representation (tag 3 opaque, tag 5 alpha). format is the ATF wire tag, not the chosen codec. Probe validates lengths, not ETC1 differential endpoints; upload checks those. Bytes outside the prefix are ignored. Versioned v2/v3 2D validated with BE32 lengths; the public layout is unchanged. For explicit empty mip tails, levels refers only to the present prefix. See [versioned profile](GRAPHICS_ATF.md#versioned-raw-atf-v2v3-native-2d-only-02743).

[Runnable example](../examples/embedding/graphics_atf/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:60](../include/flashvm/graphics_atf.h#L60) |
| `FVM_GraphicsAtfInfo` | struct | [include/flashvm/graphics_atf.h:27](../include/flashvm/graphics_atf.h#L27) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
