# fvm_graphics_texture_read

[English](FVM_GRAPHICS_TEXTURE_READ.md) · [RGBA8](GRAPHICS_TEXTURE.ru.md) · [RTT](GRAPHICS_RENDER_TEXTURE.ru.md)

```c
#include "flashvm/graphics_texture.h"
FVM_Result fvm_graphics_texture_read(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, unsigned int face, unsigned int level, void *rgba, size_t bytes);
```

Копирует ровно одну грань/mip живой своей RGBA8 в доступную на запись память вызывающего. face/level от нуля, bytes точно равен объёму подресурса. Без padding, передачи владения и выделения. Только поток владельца, синхронно, без повторного входа. [FVM_OK](../include/flashvm/flashvm.h#L44) копирует плотный RGBA8; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — токен, диапазон, null или объём; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) если нет callback чтения. Ошибка провайдера возвращается без изменения. При отказе выход сохраняется по договору callback. Не делает выборку, рисование, present, конверсию или обновление.

RGBA16F требует [fvm_graphics_texture_read_half](FVM_GRAPHICS_TEXTURE_READ_HALF.ru.md); передача точного half-диапазона старому read возвращает [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../include/flashvm/graphics_texture.h#L143) |
| `fvm_graphics_texture_read_half` | function | [include/flashvm/graphics_texture_half.h:48](../include/flashvm/graphics_texture_half.h#L48) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
