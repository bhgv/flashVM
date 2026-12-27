# fvm_graphics_device_finish

[English](FVM_GRAPHICS_DEVICE_FINISH.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Синхронизировать работу нативного провайдера.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_finish(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: активное живое устройство. Backbuffer не нужен. CPU синхронен; другие провайдеры могут ждать незавершённую работу, не входя в VM.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT для null, FVM_ERROR при потере, статус провайдера.

[Объявление](../include/flashvm/graphics_device.h#L165).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_finish` | function | [include/flashvm/graphics_device.h:165](../include/flashvm/graphics_device.h#L165) |
<!-- source-links:end -->
