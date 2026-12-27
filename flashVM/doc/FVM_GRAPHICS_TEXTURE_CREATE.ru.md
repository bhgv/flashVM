# fvm_graphics_texture_create

[English](FVM_GRAPHICS_TEXTURE_CREATE.md) · [Текстуры](GRAPHICS_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

Выделить нулевую текстуру RGBA8 с неизменяемой разметкой в общем реестре устройства. Все грани и уровни принадлежат одному токену.

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_create(FVM_GraphicsDevice *device,
    FVM_GraphicsTextureKind kind, unsigned int width, unsigned int height,
    unsigned int levels, FVM_GraphicsHandle *out);
```

Библиотека: flashvm.

## Параметры, владение и пределы

- device: Заимствованное живое устройство потока владельца.
- kind: [`FVM_GRAPHICS_TEXTURE_2D`](../include/flashvm/graphics_texture.h#L23) (одна грань) или [`FVM_GRAPHICS_TEXTURE_CUBE`](../include/flashvm/graphics_texture.h#L24) (шесть одинаковых квадратных граней).
- width, height: Положительные размеры уровня 0 в пикселях, каждый не более [`FVM_GRAPHICS_DEVICE_MAX_DIM`](../include/flashvm/graphics_device.h#L14). Куб требует равных размеров.
- levels: Положительное число mip-уровней, включая нулевой; не длиннее цепочки до 1x1.
- out: Выходной токен, неизменен при отказе. Устройство владеет данными до dispose/потери.

Только поток владельца; не входить рекурсивно из callback провайдера. Нет асинхронных операций, GPU-текстуры или сетевого ожидания. Лимит логических данных общий с поверхностями/буферами.

## Результат

[`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует токен. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверную топологию, размеры, уровни, указатели или чрезмерный объём. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — исчерпание ресурсов/бюджета. [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) возможен при потере устройства или отказе провайдера; его остальные ошибки передаются.

## Пример

```c
FVM_GraphicsHandle image;
FVM_Result result = fvm_graphics_texture_create(device, FVM_GRAPHICS_TEXTURE_2D, 3, 2, 2, &image);
```

[Реализация](../src/capi/graphics_texture.c) · [Устройство](GRAPHICS_DEVICE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_GRAPHICS_DEVICE_MAX_DIM` | macro / define | [include/flashvm/graphics_device.h:14](../include/flashvm/graphics_device.h#L14) |
| `FVM_GRAPHICS_TEXTURE_2D` | enum constant | [include/flashvm/graphics_texture.h:23](../include/flashvm/graphics_texture.h#L23) |
| `fvm_graphics_texture_create` | function | [include/flashvm/graphics_texture.h:63](../include/flashvm/graphics_texture.h#L63) |
| `FVM_GRAPHICS_TEXTURE_CUBE` | enum constant | [include/flashvm/graphics_texture.h:24](../include/flashvm/graphics_texture.h#L24) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureKind` | enum | [include/flashvm/graphics_texture.h:21](../include/flashvm/graphics_texture.h#L21) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
