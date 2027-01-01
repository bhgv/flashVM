# Выбор рендерера Stage3D при запуске

[BitmapData.drawModelWire3D](AVM2_BITMAPDATA_DRAW_MODEL_WIRE_3D.ru.md)

[English](STAGE3D_RUNTIME_RENDERERS.md) · [Реализация GPU](STAGE3D_GLES.ru.md) · [Указатель API](API_INDEX.ru.md)

[BitmapData.drawMesh3D](AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) · [fvm_stage3d_mesh_renderer_info](FVM_STAGE3D_MESH_RENDERER_INFO.ru.md)

Просмотрщик IDE использует отдельное внеэкранное устройство. Смена режима по умолчанию действует со следующего прохода. Заливка и каркас используют сохранённую модель GLES при допуске. Кости и резервный вывод рисует Graphics. Просмотрщик показывает путь последнего пакета.

Обычная сборка включает эталонный CPU и, на поддерживаемых платформах, динамическую загрузку провайдера EGL/GLES 3. Режим выбирается не при компиляции, а при запуске.

```sh
flashvm --list-renderers
flashvm --renderer auto movie.swf
flashvm --renderer cpu movie.swf
flashvm --renderer gles3 movie.swf
flashvm --renderer gles3-software movie.swf
```

| Режим | Политика |
|---|---|
| auto | Проверенный аппаратный GLES при наличии, иначе CPU. По умолчанию. |
| cpu | CPU FlashVM без опроса GPU. |
| gles3 | Явный аппаратный GLES; при отсутствии GPU запуск отклоняется. |
| gles3-software | Допускает программный GL, например Mesa llvmpipe; при отсутствии — CPU. |

Проверка исполняет шейдеры и читает результат отрисовки. Наличия библиотеки недостаточно. Неподдерживаемые отдельные пакеты рисования всё ещё обрабатывает CPU; строгий запуск не гарантирует ускорения каждого вызова. Extended остаётся CPU; включённый Standard допускает явную диагностику GLES с fallback отдельных вызовов на CPU. Сейчас аппаратный провайдер один: EGL/GLES3, в том числе через совместимый ANGLE. Отдельные Vulkan, D3D, bgfx и выбор нескольких физических адаптеров пока не реализованы.

## API C

```c
#include <flashvm/stage3d_renderer.h>

FVM_Stage3DRendererInfo probe;
int policy;
probe.struct_size = sizeof(probe);
fvm_stage3d_probe_renderer(FVM_STAGE3D_ALLOW_SOFTWARE_GL, &probe);
/* Проверить probe.gles, probe.hardware, probe.renderer и probe.status. */
fvm_stage3d_set_renderer(vm, FVM_STAGE3D_AUTO);
fvm_stage3d_get_renderer(vm, &policy);

/* После context3DCreate, на свободном потоке владельца: */
fvm_stage3d_switch_renderer(vm, 0, FVM_STAGE3D_CPU);
fvm_stage3d_renderer_info(vm, 0, &probe);
```

`probe_renderer` не требует VM и SWF; проверяйте CPU и ALLOW_SOFTWARE_GL для двух провайдеров. Укажите struct_size. При неверных параметрах запись не меняется. `set_renderer` влияет на будущие запросы AUTO, явное software гостя сохраняет приоритет. `get_renderer` читает режим будущих запросов. `switch_renderer` — ручное переопределение одного живого слоя хостом: буферы, текстуры, программы и счётчики сохраняются, другие слои и очередь не меняются. Без живого слоя возвращается [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49); при недоступности явно запрошенного GLES3 — [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) без смены предыдущего устройства. Extended не переходит на GL; Standard допускает CPU или ALLOW_SOFTWARE_GL. Hardware-only не переходит на CPU. Не вызывайте операции VM внутри гостевого callback.

[Регрессии](../tests/avm2_stage3d_models.cpp) сопоставляют цвет и глубину CPU/GLES и переключают один живой контекст. Проверка на физическом GPU отделена от прогона Mesa software.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_STAGE3D_ALLOW_SOFTWARE_GL` | macro / define | [include/flashvm/stage3d_renderer.h:16](../include/flashvm/stage3d_renderer.h#L16) |
| `FVM_STAGE3D_AUTO` | macro / define | [include/flashvm/stage3d_renderer.h:14](../include/flashvm/stage3d_renderer.h#L14) |
| `FVM_STAGE3D_CPU` | macro / define | [include/flashvm/stage3d_renderer.h:15](../include/flashvm/stage3d_renderer.h#L15) |
| `fvm_stage3d_get_renderer` | function | [include/flashvm/stage3d_renderer.h:55](../include/flashvm/stage3d_renderer.h#L55) |
| `fvm_stage3d_mesh_renderer_info` | function | [include/flashvm/stage3d_renderer.h:72](../include/flashvm/stage3d_renderer.h#L72) |
| `fvm_stage3d_probe_renderer` | function | [include/flashvm/stage3d_renderer.h:52](../include/flashvm/stage3d_renderer.h#L52) |
| `fvm_stage3d_renderer_info` | function | [include/flashvm/stage3d_renderer.h:47](../include/flashvm/stage3d_renderer.h#L47) |
| `fvm_stage3d_set_renderer` | function | [include/flashvm/stage3d_renderer.h:40](../include/flashvm/stage3d_renderer.h#L40) |
| `fvm_stage3d_switch_renderer` | function | [include/flashvm/stage3d_renderer.h:65](../include/flashvm/stage3d_renderer.h#L65) |
| `FVM_Stage3DRendererInfo` | struct | [include/flashvm/stage3d_renderer.h:23](../include/flashvm/stage3d_renderer.h#L23) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
