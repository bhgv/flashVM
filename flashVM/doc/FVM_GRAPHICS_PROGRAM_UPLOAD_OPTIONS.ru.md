# fvm_graphics_program_upload_options

[English](FVM_GRAPHICS_PROGRAM_UPLOAD_OPTIONS.md) · [AGAL wrap](AVM2_STAGE3D_WRAP.ru.md)

```c
FVM_Result fvm_graphics_program_upload_options(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes,
    const void *fragment, size_t fragment_bytes, unsigned int flags);
```

Явные flags: 0 либо [FVM_GRAPHICS_PROGRAM_FP13_WRAP](../include/flashvm/graphics_program.h#L75) (1). Остальная проверка AGAL1, связка varying и транзакционная публикация прежние. Разрешает только нибблы wrap 2 и 3 2D, не разрешает cube/rectangle repeat, ignoresampler или AGAL2. Ошибка не меняет принятую пару.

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
