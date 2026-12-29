# fvm_graphics_program_create

[English](FVM_GRAPHICS_PROGRAM_CREATE.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_create(FVM_GraphicsDevice *device, FVM_GraphicsHandle *out);
```

Создаёт пустую пару AGAL1; шейдер ещё не готов.

- `device`: живое устройство потока владельца, не lost.
- `out`: записываемый токен, неизменный при отказе.

[FVM_OK](../include/flashvm/flashvm.h#L44) выдаёт новый токен; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при null; [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при исчерпании слотов/байтов или отказе выделения; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при исчерпании токенов. Заголовок учтён сразу; с 0.2802 upload учитывает массивы точной длины. Callback и настроенная поверхность не нужны.

Только поток владельца; синхронный вызов, нет передачи прав владения вызывающему. Доступно в нативном C API v0.2690; не привязано к версии SWF.

## Пример

```c
fvm_graphics_program_create(device, &program);
```

Полный пример проверяет код возврата и освобождает устройство.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_create` | function | [include/flashvm/graphics_program.h:58](../include/flashvm/graphics_program.h#L58) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
