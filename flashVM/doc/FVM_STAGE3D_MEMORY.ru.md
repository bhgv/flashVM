# fvm_stage3d_memory

[English](FVM_STAGE3D_MEMORY.md) · [fvm_graphics_device_memory](FVM_GRAPHICS_DEVICE_MEMORY.ru.md) · [fvm_stage3d_info](FVM_STAGE3D_INFO.ru.md) · [FP21](SWF32_SUBSET.ru.md#targets)

```c
#include "flashvm/stage3d.h"

FVM_Result fvm_stage3d_memory(FVM_Context *context, unsigned int index, FVM_GraphicsMemory *out);
```

Снимок живого устройства Stage3D в потоке владельца заимствованного
контекста. Индекс с нуля должен быть меньше числа плоскостей. Вызывайте
вне исполнения гостя, загрузки, GC и уничтожения. При отсутствии устройства
на допустимой плоскости возвращается [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Каждая плоскость
опрашивается отдельно.

Скомпонуйте с FlashVM. Задайте точный размер структуры в
`out->struct_size`. При [`FVM_OK`](../include/flashvm/flashvm.h#L44) вызывающий получает независимую копию.
Все объёмы в байтах. `limit` задаёт бюджет. В `used` входят буферы без
типа, вершин и индексов, все грани и уровни текстур, программы, обе
поверхности, пробы цвета, глубина с трафаретом и временные буферы цвета
и глубины целей рендера. Накладные расходы аллокатора, внутренние копии
драйвера, дескрипторы и рабочая память вне бюджета исключены.
Измерение физической видеопамяти не выполняется.

Ошибка аргументов даёт [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47), несовпадение с учётом
устройства даёт [`FVM_ERROR`](../include/flashvm/flashvm.h#L45). Ошибки сохраняют выход. Синхронный вызов
просматривает ограниченную таблицу ресурсов без выделений памяти,
вызовов провайдера, ввода-вывода и ожидания.

```c
FVM_Result current_usage(FVM_Context *context, unsigned int index, unsigned long *bytes)
{
    FVM_GraphicsMemory state;
    FVM_Result status;
    if (!bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.struct_size = sizeof(state);
    status = fvm_stage3d_memory(context, index, &state);
    if (status == FVM_OK)
    {
        *bytes = state.used;
    }
    return status;
}
```

[graphics_memory.c](../tests/graphics_memory.c) · [avm2_stage3d_zoom.cpp](../tests/avm2_stage3d_zoom.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `FVM_GraphicsMemory` | struct | [include/flashvm/graphics_device.h:56](../include/flashvm/graphics_device.h#L56) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->
