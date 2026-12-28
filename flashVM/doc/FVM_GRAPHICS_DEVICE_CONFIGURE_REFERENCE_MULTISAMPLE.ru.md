# fvm_graphics_device_configure_reference_multisample

[English](FVM_GRAPHICS_DEVICE_CONFIGURE_REFERENCE_MULTISAMPLE.md) · [Концепция](GRAPHICS_MULTISAMPLE.ru.md)

```c
#include <flashvm/graphics_multisample.h>
FVM_Result fvm_graphics_device_configure_reference_multisample(
    FVM_GraphicsDevice *device, unsigned int width, unsigned int height,
    unsigned int samples, int with_depth);
```

Настроить backbuffer с 1, 2, 4 или 8 пробами. `device` — живое устройство
потока владельца, `width` и `height` положительны до [FVM_GRAPHICS_DEVICE_MAX_DIM](../include/flashvm/graphics_device.h#L14),
`samples` — [FVM_GRAPHICS_REFERENCE_SAMPLE_1](../include/flashvm/graphics_multisample.h#L11), [FVM_GRAPHICS_REFERENCE_SAMPLE_2](../include/flashvm/graphics_multisample.h#L12)
[FVM_GRAPHICS_REFERENCE_SAMPLE_4](../include/flashvm/graphics_multisample.h#L13) или [FVM_GRAPHICS_REFERENCE_SAMPLE_8](../include/flashvm/graphics_multisample.h#L14); `with_depth` — строго 0 либо 1.

CPU-эталон выделяет обнулённые цветовые пробы (для multisample),
инициализирует D24S8: depth=1 и stencil=0, сохраняет обычную пару front/back
и учитывает массивы в общем лимите. При успехе прежняя цель/поверхность
удаляется, pipeline/stencil сбрасываются; токены буферов и программ остаются.
Число 1 соответствует старой настройке с глубиной или без неё.

Результаты: [FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверных параметрах,
[FVM_ERROR](../include/flashvm/flashvm.h#L45) для потерянного устройства, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при лимите или
ошибке выделения, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для multisampling вне встроенного CPU
или отсутствия depth. При отказе прежняя конфигурация, цель и пробы
сохраняются. Нет буфера вызывающего, передачи владения или асинхронного
выполнения. Поток владельца; повторный вход из callback запрещён.

[Пример](../examples/embedding/graphics_multisample/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_configure_reference_multisample` | function | [include/flashvm/graphics_multisample.h:31](../include/flashvm/graphics_multisample.h#L31) |
| `FVM_GRAPHICS_DEVICE_MAX_DIM` | macro / define | [include/flashvm/graphics_device.h:14](../include/flashvm/graphics_device.h#L14) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_1` | macro / define | [include/flashvm/graphics_multisample.h:11](../include/flashvm/graphics_multisample.h#L11) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_2` | macro / define | [include/flashvm/graphics_multisample.h:12](../include/flashvm/graphics_multisample.h#L12) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_4` | macro / define | [include/flashvm/graphics_multisample.h:13](../include/flashvm/graphics_multisample.h#L13) |
| `FVM_GRAPHICS_REFERENCE_SAMPLE_8` | macro / define | [include/flashvm/graphics_multisample.h:14](../include/flashvm/graphics_multisample.h#L14) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
