# fvm_pbj_float_rgba8

[Русский](FVM_PBJ_FLOAT_RGBA8.ru.md) · [PBJ grid](PBJ_GRID.md) · [Example](../examples/embedding/pbj_rgba/README.md)

Header: [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h).

Convert a packed finite float grid with three (RGB) or four (RGBA) channels to straight RGBA8. Provide positive sample_count, exactly sample_count × channels input cells and exactly sample_count × 4 destination bytes. Source and destination must not overlap. transparent=0 forces an opaque result; RGB always uses alpha 255.

Each finite cell is clamped to [0,1] and quantized to the nearest byte, halfway upward. Invalid shape, overflow or a nonfinite cell returns [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) before changing the destination. No allocation, VM, rendering backend or operating system dependency. A BitmapData adapter applies its existing alpha-rounding and presentation rules separately.

See [implementation](../src/capi/pbj_rgba.c), [native tests](../tests/pbj_rgba.c) and [SWF 10 ShaderJob](AVM2_SWF10_SHADER_JOB.md). PBJ/GPU rounding and premultiplied-alpha compatibility are not claimed for arbitrary historical programs.

For pitched input and clipped output, see [fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.md) and [fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
<!-- source-links:end -->
