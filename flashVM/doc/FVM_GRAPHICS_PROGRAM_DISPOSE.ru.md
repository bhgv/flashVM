# fvm_graphics_program_dispose

[English](FVM_GRAPHICS_PROGRAM_DISPOSE.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_dispose(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Освобождает программу и возвращает её логические байты и слот устройству.

- `device`: живое устройство потока владельца.
- `handle`: токен программы этого устройства.

[FVM_OK](../include/flashvm/flashvm.h#L44) освобождает и аннулирует токен; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет чужой, истёкший, потерянный или токен другого типа. Без callback буфера и выделения. Последующее использование невозможно даже после restore. Удаление или потеря устройства освобождает не удалённые программы.

Только поток владельца; синхронный вызов, нет передачи прав владения вызывающему. Доступно в нативном C API v0.2690; не привязано к версии SWF.

## Пример

```c
fvm_graphics_program_dispose(device, program);
```

Полный пример проверяет код возврата и освобождает устройство.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_dispose` | function | [include/flashvm/graphics_program.h:127](../include/flashvm/graphics_program.h#L127) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
