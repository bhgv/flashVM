# fvm_graphics_device_config_init

[English](FVM_GRAPHICS_DEVICE_CONFIG_INIT.md) · [Устройство и провайдер](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

Задать пределы устройства до создания.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_config_init(FVM_GraphicsDeviceConfig *config);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

config: записываемая структура. Устанавливает точный размер, byte_limit=32 МиБ, buffer_limit=256; после успеха можно изменить положительные пределы.

Вызывать только из потока владельца, без повторного входа из callback. Доступно в нативных сборках FlashVM, независимо от исторической версии SWF; привязка Stage3D пока отсутствует.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для null.

[Объявление](../include/flashvm/graphics_device.h#L95).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:115](../include/flashvm/graphics_device.h#L115) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
