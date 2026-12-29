# fvm_graphics_program_bind

[English](FVM_GRAPHICS_PROGRAM_BIND.md) · [Программы](GRAPHICS_PROGRAM.ru.md) · [Учебный пример](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_bind(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle);
```

Выбирает загруженную живую программу в потоке владельца. Оба поля
`handle` должны указывать на программу своего `device`; полностью
нулевой токен снимает привязку. Пустая программа, чужой, сырой, устаревший
или частично нулевой токен дают [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) без изменения
прежней привязки. Потерянное устройство возвращает [`FVM_ERROR`](../include/flashvm/flashvm.h#L45).
Привязка — слабый нативный токен: удаление программы или потеря
контекста снимают её. Повторная загрузка заменяет план, но не токен.
Нет callback провайдера; наличие поверхности не обязательно.

См. также: [fvm_graphics_program_get_bound](FVM_GRAPHICS_PROGRAM_GET_BOUND.ru.md) · [fvm_graphics_program_set_constants](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) · [fvm_graphics_program_run_bound](FVM_GRAPHICS_PROGRAM_RUN_BOUND.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_bind` | function | [include/flashvm/graphics_program.h:160](../include/flashvm/graphics_program.h#L160) |
| `fvm_graphics_program_get_bound` | function | [include/flashvm/graphics_program.h:166](../include/flashvm/graphics_program.h#L166) |
| `fvm_graphics_program_run_bound` | function | [include/flashvm/graphics_program.h:201](../include/flashvm/graphics_program.h#L201) |
| `fvm_graphics_program_set_constants` | function | [include/flashvm/graphics_program.h:179](../include/flashvm/graphics_program.h#L179) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
