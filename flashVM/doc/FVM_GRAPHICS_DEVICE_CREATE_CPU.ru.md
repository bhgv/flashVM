# fvm_graphics_device_create_cpu

[English](FVM_GRAPHICS_DEVICE_CREATE_CPU.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Создать детерминированное эталонное устройство в памяти.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create_cpu(const FVM_GraphicsDeviceConfig *config, FVM_GraphicsDevice **out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

config: пределы точного размера. out: записываемый указатель, неизменный при ошибке. Нет зависимости от ОС, GL или OpenCL.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT, FVM_OUT_OF_MEMORY.

[Объявление](../include/flashvm/graphics_device.h#L110).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:110](../include/flashvm/graphics_device.h#L110) |
<!-- source-links:end -->
