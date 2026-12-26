# fvm_graphics_clip_draw_triangles и fvm_graphics_clip_append_mesh

[English](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.md) · [Численный декодер](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Привязка AS3](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md)

Опубликовать треугольники с текущим стилем рисования нативного клипа. Интерпретатор, JIT и встраивающая программа используют один C ABI; вызовы не исполняют скриптовые обработчики.

```c
#include <flashvm/graphics_mesh.h>

FVM_Result fvm_graphics_clip_append_mesh(
    FVM_Context *context, FVM_Object *clip,
    const FVM_GraphicsMesh *mesh);
FVM_Result fvm_graphics_clip_draw_triangles(
    FVM_Context *context, FVM_Object *clip,
    const double *vertices, size_t coordinate_count,
    const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count,
    unsigned int culling, unsigned int swf_version);
```

| Функция | Объявление | Реализация |
|---|---|---|
| append_mesh | [Заголовок](../include/flashvm/graphics_mesh.h#L113) | [Исходник](../src/capi/graphics_path_clip.cpp#L278) |
| draw_triangles | [Заголовок](../include/flashvm/graphics_mesh.h#L118) | [Исходник](../src/capi/graphics_path_clip.cpp#L292) |

| Параметр | Контракт |
|---|---|
| context, clip | Существующий контекст и нативный клип для рисования из того же контекста; только поток-владелец. Удерживайте клип корнем GC согласно контракту хоста. |
| mesh | Заимствованный проверенный численный mesh; владелец не меняется. |
| vertices, coordinate_count | Пары x/y в локальных пикселях; количество чисел double, не вершин. |
| indices, index_count | Необязательные тройки знаковых индексов. Null — последовательные тройки; ненулевой указатель при нулевом размере — пустой набор. |
| uvt, uvt_count | Необязательные 2 или 3 числа на вершину (UV или UVT). Null — обычные координаты заливки. |
| culling, swf_version | Как в [декодере mesh](FVM_GRAPHICS_MESH_BUILD.ru.md): локальная ориентация при y вниз; SWF 10 и выше. |

Геометрия и индексы проверяются до публикации. Непустой допущенный mesh создаёт отдельную часть и сбрасывает активную часть, сохраняя курсор пера; пустой — ничего не меняет. При ошибке новая часть не публикуется. Для одноцветной или явно размеченной bitmap-заливки хранится численный снимок треугольников; ссылка на живой BitmapData подчиняется существующей модели владения стилем. Численный ввод можно освободить после вызова.

[FVM_OK](../include/flashvm/flashvm.h#L44) — сохранено либо пустой набор. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — некорректный контекст, клип или геометрия; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — недоступная численная возможность или стиль; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — выделение памяти или лимит сохраняемого состояния. До 21 845 допущенных треугольников при развернутом хранении; действуют и прежние лимиты путей/команд. Неопубликованные управляемые объекты позднее собирает GC.

Аффинный вид рисуется через [восстановление для устройства](../src/standard/movieclip_mesh.cpp#L73), [общий растр](FVM_GRAPHICS_MESH_DRAW.ru.md) и [независимую запись](FVM_MOVIE_RASTER_MESH.ru.md). Зеркальное отражение не меняет локальный отбор. Одноцветная или явная UV/UVT bitmap-заливка использует композицию по треугольникам; обычная bitmap/gradient без явных UV — удерживаемый контур. Градиент с явными UV не поддержан. Мировая перспектива явных bitmap mesh использует [проекцию устройства](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md); для одноцветной проекции и векторного sink используется контур вместо смешивания по треугольникам. Перспективная bitmap/gradient-заливка без mesh использует [обратное отображение](FVM_PROJECTIVE_PAINT.ru.md). Нет гарантии AA и идентичности исторических ошибок.

[Урок сохранения C89](../examples/embedding/graphics_triangles/README.ru.md) · [Урок AS3](../examples/actionscript/swf10_graphics_triangles/README.ru.md) · [Пиксельный тест прямого растра и записи](../tests/avm2_graphics_triangles_render.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:373](../src/core/runtime.hpp#L373) |
| `fvm_graphics_clip_append_mesh` | function | [include/flashvm/graphics_mesh.h:131](../include/flashvm/graphics_mesh.h#L131) |
| `fvm_graphics_clip_draw_triangles` | function | [include/flashvm/graphics_mesh.h:136](../include/flashvm/graphics_mesh.h#L136) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
