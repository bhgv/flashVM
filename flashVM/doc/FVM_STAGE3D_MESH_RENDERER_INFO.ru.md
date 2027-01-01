# fvm_stage3d_mesh_renderer_info

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.ru.md)

[English](FVM_STAGE3D_MESH_RENDERER_INFO.md) · [API](API_INDEX.ru.md) · [Stage3D](STAGE3D_RUNTIME_RENDERERS.ru.md)

Прочитать состояние устройства [BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) / [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md) в данной VM, в том числе в просмотрщике IDE. У этого устройства нет номера слоя Stage3D. Для обычного Context3D используйте [fvm_stage3d_renderer_info](FVM_STAGE3D_RENDERER_INFO.ru.md).

```c
#include <flashvm/stage3d_renderer.h>
FVM_Result fvm_stage3d_mesh_renderer_info(FVM_Context *context,
                                         FVM_Stage3DRendererInfo *out);
```

Компонуйте с `flashvm`. Передайте живой `context` в свободном потоке владельца вне сценария, загрузки, GC и завершения. Подготовьте запись `out` с полем `struct_size = sizeof(*out)`. Вызов копирует снимок без проверки оборудования или ожидания GPU. Он не выделяет память и не удерживает указатели.

- [`FVM_OK`](../include/flashvm/flashvm.h#L44) копирует действующий режим, признаки GLES и аппаратного ускорения, renderer и status (до 159 байт плюс NUL каждый) и счётчики выполненных пакетов. Сравните `cpu_draws` и `gles_draws` до и после перерисовки. Они сохраняются при смене режима и насыщаются на ULONG_MAX.
- [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) означает, что отдельное устройство ещё не выделено.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает ошибку аргумента, размера записи или фазы исполнения. При любом отказе выходные данные сохраняются.

[Измените режим](FVM_STAGE3D_SET_RENDERER.ru.md) до следующего вывода сетки. Чтение диагностики не вызывает перерисовку и не применяет отложенный выбор.

## Пример

```c
#include <stdio.h>
#include <flashvm/stage3d_renderer.h>

FVM_Result log_mesh(FVM_Context *vm)
{
    FVM_Stage3DRendererInfo info;
    FVM_Result rc;
    info.struct_size = sizeof(info);
    rc = fvm_stage3d_mesh_renderer_info(vm, &info);
    if (rc == FVM_OK)
    {
        printf("%s GLES=%lu CPU=%lu %s\n", info.renderer,
               info.gles_draws, info.cpu_draws, info.status);
    }
    return rc;
}
```

[Реализация](../src/capi/stage3d_c.cpp) · [Проверка смены режима](../tests/avm2_viewer3d.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
<!-- source-links:end -->
