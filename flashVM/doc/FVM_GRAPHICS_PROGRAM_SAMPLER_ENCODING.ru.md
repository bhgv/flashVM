# fvm_graphics_program_sampler_encoding

[English](FVM_GRAPHICS_PROGRAM_SAMPLER_ENCODING.md)

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_sampler_encoding(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int slot,
    FVM_GraphicsTextureEncoding *out);
```

Поток владельца. Программа handle — живой локальный токен, slot — 0..7, out — результат RGBA/DXT1/DXT5 для используемого слота фрагментного плана. INVALID_ARGUMENT — неверный токен, слот или null; ERROR — программа не загружена; NOT_FOUND — слот не используется. При отказе out неизменен. Дополняет [fvm_graphics_program_sampler](FVM_GRAPHICS_PROGRAM_SAMPLER.ru.md). Перед выполнением кодировка связанной текстуры обязана совпасть; CPU и текст GLSL используют развёрнутые RGBA-значения.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_sampler` | function | [include/flashvm/graphics_program.h:139](../include/flashvm/graphics_program.h#L139) |
| `fvm_graphics_program_sampler_encoding` | function | [include/flashvm/graphics_program.h:148](../include/flashvm/graphics_program.h#L148) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureEncoding` | enum | [include/flashvm/graphics_texture.h:59](../include/flashvm/graphics_texture.h#L59) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
