# fvm_graphics_program_upload_options

[Русский](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.ru.md) · [AGAL wrap](AVM2_STAGE3D_WRAP.md)

```c
FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags);
```

Flags are 0 or [FVM_GRAPHICS_PROGRAM_FP13_WRAP](../include/flashvm/graphics_program.h#L75) (1). Existing AGAL1 validation, varying linking and transactional publication remain unchanged. Admits 2D wrap nibbles 2 and 3 only; no cube/rectangle repeat, ignoresampler or AGAL2. Failure retains the accepted program pair.

[Source / Исходник](../src/capi/graphics_program.c) · [C90 test / Тест](../tests/graphics_program_wrap.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_PROGRAM_FP13_WRAP` | macro / define | [include/flashvm/graphics_program.h:75](../include/flashvm/graphics_program.h#L75) |
| `fvm_graphics_program_upload_options` | function | [include/flashvm/graphics_program.h:84](../include/flashvm/graphics_program.h#L84) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
