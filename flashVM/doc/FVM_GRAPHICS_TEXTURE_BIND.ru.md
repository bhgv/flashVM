# fvm_graphics_texture_bind

[English](FVM_GRAPHICS_TEXTURE_BIND.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md) · [Example](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_texture_bind(FVM_GraphicsDevice *device, unsigned int slot, FVM_GraphicsHandle texture);
```

Привязка: устройство потока владельца, слот 0..7, живая своя текстура (1 или 6 граней) либо нулевой токен. [FVM_OK](../include/flashvm/flashvm.h#L44) изменяет слабый слот. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null устройства, неверного слота/токена/типа, чужой или старой текстуры; [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере. Слот при отказе неизменен. Нет callback, выделения и удержания ресурса; удаление/потеря очищает. Перенастройка/смена программы сохраняет.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
