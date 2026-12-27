# fvm_graphics_texture_info

[English](FVM_GRAPHICS_TEXTURE_INFO.md) · [Текстуры](GRAPHICS_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

Скопировать неизменяемую топологию, базовые размеры, число граней/уровней и полный объём без вызова провайдера.

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_info(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, FVM_GraphicsTextureInfo *out);
```

Библиотека: flashvm.

## Параметры, владение и пределы

- device: Заимствованное устройство владельца.
- handle: Живой токен текстуры данного устройства.
- out: Перед вызовом установить struct_size = sizeof. Размеры в пикселях, bytes — все грани и уровни. Вызывающий владеет метаданными, а не данными.

Только поток владельца; не входить рекурсивно из callback провайдера. Нет асинхронных операций, GPU-текстуры или сетевого ожидания. Лимит логических данных общий с поверхностями/буферами.

## Результат

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает метаданные. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверные размеры/указатели, другой тип ресурса, чужой, удалённый или потерянный токен; выход неизменен.

## Пример

```c
FVM_GraphicsTextureInfo meta;
meta.struct_size = sizeof(meta);
fvm_graphics_texture_info(device, image, &meta);
```

[Реализация](../src/capi/graphics_texture.c) · [Устройство](GRAPHICS_DEVICE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_info` | function | [include/flashvm/graphics_texture.h:72](../include/flashvm/graphics_texture.h#L72) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:30](../include/flashvm/graphics_texture.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
