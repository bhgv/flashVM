# fvm_graphics_texture_level

[English](FVM_GRAPHICS_TEXTURE_LEVEL.md) · [Текстуры](GRAPHICS_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

Найти плотный подресурс; вычислить точные размеры строк и объём до загрузки. У каждой грани своя выделенная цепочка mip.

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_level(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, unsigned int face, unsigned int mip,
    FVM_GraphicsTextureLevel *out);
```

Библиотека: flashvm.

## Параметры, владение и пределы

- device: Заимствованное устройство владельца.
- handle: Живая текстура данного устройства.
- face: Индекс грани от нуля: 0 для 2D; 0..5 для куба. Только числовой порядок хранения.
- mip: Индекс выделенного уровня от нуля. Каждая сторона делится на два с округлением вниз, минимум 1.
- out: Точный struct_size; width/height в пикселях, offset, row_bytes и bytes в байтах. Без нативного указателя.

Только поток владельца; не входить рекурсивно из callback провайдера. Нет асинхронных операций, GPU-текстуры или сетевого ожидания. Лимит логических данных общий с поверхностями/буферами.

## Результат

[`FVM_OK`](../include/flashvm/flashvm.h#L44) копирует разметку. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверный токен, выход, грань или mip; выход неизменен.

## Пример

```c
FVM_GraphicsTextureLevel level;
level.struct_size = sizeof(level);
fvm_graphics_texture_level(device, cube, 5, 1, &level);
```

[Реализация](../src/capi/graphics_texture.c) · [Устройство](GRAPHICS_DEVICE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_level` | function | [include/flashvm/graphics_texture.h:80](../include/flashvm/graphics_texture.h#L80) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureLevel` | struct | [include/flashvm/graphics_texture.h:44](../include/flashvm/graphics_texture.h#L44) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
