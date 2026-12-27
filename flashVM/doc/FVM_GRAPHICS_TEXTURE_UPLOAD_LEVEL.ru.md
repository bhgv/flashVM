# fvm_graphics_texture_upload_level

[English](FVM_GRAPHICS_TEXTURE_UPLOAD_LEVEL.md) · [Текстуры](GRAPHICS_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

Заменить один mip/грань синхронным снимком строк RGBA8. Padding между строками не сохраняется. Вся проверка выполнена до загрузки провайдеру.

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_upload_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    const void *pixels, size_t stride, size_t bytes);
```

Библиотека: flashvm.

## Параметры, владение и пределы

- device, handle: Заимствованные живое устройство владельца и его токен текстуры.
- face, mip: Индексы выделенной грани и mip от нуля.
- pixels: Ненулевой заимствованный указатель на RGBA8 с прямой альфой, верхняя строка первая. Источник у вызывающего.
- stride: Расстояние между строками источника в байтах, не менее плотного row_bytes.
- bytes: Точный доступный объём (height-1)*stride+row_bytes; padding за последней строкой не нужен.

Только поток владельца; не входить рекурсивно из callback провайдера. Нет асинхронных операций, GPU-текстуры или сетевого ожидания. Лимит логических данных общий с поверхностями/буферами.

## Результат

[`FVM_OK`](../include/flashvm/flashvm.h#L44) копирует все строки до возврата одним вызовом провайдера. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверном владении, разметке, указателях, переполнении или длине. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) при отказе временной упаковки. Отказ провайдера передаётся без изменения прежних данных по договору ABI.

## Пример

```c
const unsigned char pixel[4] = {23, 45, 67, 255};
fvm_graphics_texture_upload_level(device, cube, 5, 1, pixel, 4, sizeof(pixel));
```

[Реализация](../src/capi/graphics_texture.c) · [Устройство](GRAPHICS_DEVICE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_upload_level` | function | [include/flashvm/graphics_texture.h:93](../include/flashvm/graphics_texture.h#L93) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
