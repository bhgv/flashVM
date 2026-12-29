# fvm_graphics_program_run_bound_vertex2

[English](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX2.md) · [AGAL2](GRAPHICS_AGAL2.ru.md#varyings-02804) · [Implementation / Реализация](../src/capi/graphics_program_execute.c)

## Синтаксис

```c
#include <flashvm/graphics_program2.h>
FVM_Result fvm_graphics_program_run_bound_vertex2(FVM_GraphicsDevice *device, size_t vertex, FVM_GraphicsShaderOutputs2 *out);
```

Получает и вычисляет одну вершину выбранной программы с текущими живыми
привязками типизированных буферов вершин. В отличие от старого выхода
может вернуть десять строк varying.

- `device`: живое устройство потока владельца с привязанной загруженной программой.
- `vertex`: номер вершины с нуля (элементы, не байты и не смещение в индексном буфере). Требуемые атрибуты определяет план. Если атрибуты не используются, геометрия не нужна.
- `out`: записываемая [FVM_GraphicsShaderOutputs2](../include/flashvm/graphics_program2.h#L32); точный struct_size. Полная позиция и varying при успехе.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует результат. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) — нет программы либо привязки атрибута, [FVM_ERROR](../include/flashvm/flashvm.h#L45) — потеря/неготовность, [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — неверный размер, диапазон или арифметика. Ошибки чтения буфера/провайдера передаются, выход неизменен. Константы устройства; без обхода индексов, фрагмента, растра или GPU.

Доступно с 0.2804, заголовок C89, библиотека FlashVM. Синхронно в потоке владельца; устройство/токен не передаются, записи не удерживаются. Callback не может повторно входить в устройство. Допуск Standard и GPU остаётся отдельным.

## Пример

```c
FVM_GraphicsShaderOutputs2 out;
out.struct_size = sizeof(out);
if (fvm_graphics_program_run_bound_vertex2(device, 0, &out) != FVM_OK)
{
    /* Handle invocation error. / Обработать ошибку вызова. */
}
```

[Исполняемые тесты](../tests/graphics_program_agal2_varyings.c) создают, загружают, привязывают программу и проверяют полные записи.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_program_run_bound_vertex2` | function | [include/flashvm/graphics_program2.h:103](../include/flashvm/graphics_program2.h#L103) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsShaderOutputs2` | struct | [include/flashvm/graphics_program2.h:32](../include/flashvm/graphics_program2.h#L32) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
