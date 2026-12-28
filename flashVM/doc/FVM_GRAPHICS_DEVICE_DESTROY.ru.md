# fvm_graphics_device_destroy

[English](FVM_GRAPHICS_DEVICE_DESTROY.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Удалить буферы, поверхности, контекст провайдера и владение.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
void fvm_graphics_device_destroy(FVM_GraphicsDevice *device);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: живое устройство потока владельца или null. Вызывает lose, если устройство не потеряно, затем один dispose. После удаления токены использовать нельзя.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; см. частичную [привязку Stage3D](AVM2_STAGE3D.ru.md) для реально доступных операций гостя.

## Результат и ошибки

Без результата; синхронное освобождение провайдера может блокироваться.

[Объявление](../include/flashvm/graphics_device.h#L116).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:116](../include/flashvm/graphics_device.h#L116) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:41](../src/capi/graphics_device_internal.h#L41) |
<!-- source-links:end -->
