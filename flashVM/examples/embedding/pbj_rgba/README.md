# Convert a PBJ grid to RGBA8

[Русский](README.ru.md)

1. Read [fvm_pbj_float_rgba8](../../../doc/FVM_PBJ_FLOAT_RGBA8.md).
2. Build the FlashVM embedding examples and target `flashvm_examples_embedding_pbj_rgba_main`.
3. Run the target. It prints two RGBA pixels: `255 0 255 255` and `128 255 0 255`.
4. Explore [main.c](main.c), changing each normalized channel and transparency mode. This helper needs neither a VM nor an OS-specific graphics backend.

See the [C grid tutorial](../pbj_grid/README.md) to produce the float values instead of using constants.


## Pitched input and clipped output

The second part snapshots two straight RGBA pixels from a one-column image
with an eight-byte stride using [fvm_pbj_rgba8_texture](../../../doc/FVM_PBJ_RGBA8_TEXTURE.md).
It then initializes a three-column, two-row destination with sentinel value 42
and a 14-byte stride. The region starts at source (0,0), destination (1,0),
size 1 × 2. Call [fvm_pbj_float_rgba8_region](../../../doc/FVM_PBJ_FLOAT_RGBA8_REGION.md);
the source cells are packed, the target need not be. Print the written pixel
and one neighbor/padding byte on each row:

```text
255 0 0 255 | 42 42
0 255 0 128 | 42 42
```

Change the source stride or destination rectangle to an invalid value.
The associated function returns [`FVM_INVALID_ARGUMENT`](../../../include/flashvm/flashvm.h#L47) and does not change
the destination; the program reports failure with exit code 2 or 3. All buffers
have automatic lifetime and require no cleanup. No guest or VM is needed.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../../../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../../../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../../../include/flashvm/pbj_rgba.h#L45) |
<!-- source-links:end -->
