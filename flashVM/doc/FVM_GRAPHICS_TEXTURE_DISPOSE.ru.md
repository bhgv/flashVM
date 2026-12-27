# fvm_graphics_texture_dispose

[English](FVM_GRAPHICS_TEXTURE_DISPOSE.md) · [Текстуры](GRAPHICS_TEXTURE.ru.md) · [Пример](../examples/embedding/graphics_textures/README.ru.md)

Освободить живую текстуру, все грани/уровни и её логический бюджет. Токен не переиспользуется данным устройством.

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_dispose(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle);
```

Библиотека: flashvm.

## Параметры, владение и пределы

- device: Заимствованное устройство владельца.
- handle: Живой токен своей текстуры.

Только поток владельца; не входить рекурсивно из callback провайдера. Нет асинхронных операций, GPU-текстуры или сетевого ожидания. Лимит логических данных общий с поверхностями/буферами.

## Результат

[`FVM_OK`](../include/flashvm/flashvm.h#L44) немедленно освобождает данные. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) для другого типа, чужого, истёкшего, потерянного токена или null device. Повторный dispose на нативном слое отклоняется. Потеря/удаление устройства освобождает остаток.

## Пример

```c
FVM_Result result = fvm_graphics_texture_dispose(device, image);
```

[Реализация](../src/capi/graphics_texture.c) · [Устройство](GRAPHICS_DEVICE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_texture_dispose` | function | [include/flashvm/graphics_texture.h:102](../include/flashvm/graphics_texture.h#L102) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:35](../src/capi/graphics_device_internal.h#L35) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
