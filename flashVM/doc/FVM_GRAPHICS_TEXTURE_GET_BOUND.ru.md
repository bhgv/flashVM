# fvm_graphics_texture_get_bound

[English](FVM_GRAPHICS_TEXTURE_GET_BOUND.md) · [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md) · [Example](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

```c
#include "flashvm/graphics_sampler.h"
FVM_Result fvm_graphics_texture_get_bound(FVM_GraphicsDevice *device, unsigned int slot, FVM_GraphicsHandle *out);
```

Запросить живой свой токен слота 0..7 в out вызывающего. [FVM_OK](../include/flashvm/flashvm.h#L44) копирует; [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) пустой слот, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) null устройство/out или неверный слот, [FVM_ERROR](../include/flashvm/flashvm.h#L45) потеря. Выход при отказе неизменен. Токен слабый, не новый ресурс/удержание; после удаления/потери недействителен. Только поток владельца, синхронно, без провайдера.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_texture_get_bound` | function | [include/flashvm/graphics_sampler.h:113](../include/flashvm/graphics_sampler.h#L113) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
