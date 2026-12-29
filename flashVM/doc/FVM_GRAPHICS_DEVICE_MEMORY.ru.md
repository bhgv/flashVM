# fvm_graphics_device_memory

[English](FVM_GRAPHICS_DEVICE_MEMORY.md) · [fvm_stage3d_memory](FVM_STAGE3D_MEMORY.ru.md) · [fvm_graphics_device_info](FVM_GRAPHICS_DEVICE_INFO.ru.md) · [FP21](SWF32_SUBSET.ru.md#targets)

```c
#include "flashvm/graphics_device.h"

FVM_Result fvm_graphics_device_memory(const FVM_GraphicsDevice *device, FVM_GraphicsMemory *out);
```

Передайте заимствованное устройство в потоке владельца вне обратных
вызовов провайдера. При потере устройства лимит сохраняется, расход нулевой.
После уничтожения передавать указатель нельзя.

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
FVM_Result current_usage(const FVM_GraphicsDevice *device, unsigned long *bytes)
{
    FVM_GraphicsMemory state;
    FVM_Result status;
    if (!bytes)
    {
        return FVM_INVALID_ARGUMENT;
    }
    state.struct_size = sizeof(state);
    status = fvm_graphics_device_memory(device, &state);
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
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:141](../include/flashvm/graphics_device.h#L141) |
| `fvm_graphics_device_memory` | function | [include/flashvm/graphics_device.h:148](../include/flashvm/graphics_device.h#L148) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsMemory` | struct | [include/flashvm/graphics_device.h:56](../include/flashvm/graphics_device.h#L56) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->
