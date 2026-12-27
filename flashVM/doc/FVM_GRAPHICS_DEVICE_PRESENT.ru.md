# fvm_graphics_device_present

[English](FVM_GRAPHICS_DEVICE_PRESENT.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Опубликовать back-изображение для readback.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_present(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное активное устройство. Синхронный вызов; CPU-провайдер сохраняет back. present_id растёт только при успехе, переход 4294967295 к 1; счётчик показов за время жизни устройства.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT для null, FVM_ERROR при потере/без настройки, отказ провайдера.

[Объявление](../include/flashvm/graphics_device.h#L139).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:139](../include/flashvm/graphics_device.h#L139) |
<!-- source-links:end -->
