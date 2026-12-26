# fvm_graphics_mesh_build

[English](FVM_GRAPHICS_MESH_BUILD.md) · [Выборка UVT](FVM_GRAPHICS_MESH_SAMPLE.ru.md) · [Контур](FVM_GRAPHICS_MESH_OUTLINE.ru.md) · [Affine-копия](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.ru.md) · [Урок C89](../examples/embedding/graphics_mesh/README.ru.md)

## Назначение

Скопировать и проверить численный вход моста AS3 Graphics.drawTriangles. Mesh содержит только оставшиеся невырожденные треугольники с собственным хранилищем вершин и текстурных координат. Координаты — локальные пиксели, y направлена вниз; положительная знаковая площадь означает обход по часовой стрелке. Графическое устройство, контекст и AVM не нужны.

```c
#include <flashvm/graphics_mesh.h>

FVM_Result fvm_graphics_mesh_build(
    const double *vertices, size_t coordinate_count,
    const long *indices, size_t index_count,
    const double *uvt, size_t uvt_count,
    unsigned int culling, unsigned int swf_version,
    FVM_GraphicsMesh **out);
void fvm_graphics_mesh_destroy(FVM_GraphicsMesh *mesh);
size_t fvm_graphics_mesh_count(const FVM_GraphicsMesh *mesh);
FVM_Result fvm_graphics_mesh_get(
    const FVM_GraphicsMesh *mesh, size_t triangle,
    FVM_GraphicsMeshTriangle *out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L64) · [Реализация](../src/capi/graphics_mesh.cpp#L59) · [Регрессия](../tests/avm2_graphics_mesh.cpp)

## Параметры

| Параметр | Контракт |
|---|---|
| vertices, coordinate_count | Непрерывные пары xy, максимум 65 536 вершин. Размер в double, не вершинах. Координаты в ±1 000 000. Null только при нулевом размере. |
| indices, index_count | Необязательные тройки типа long со знаком, индекс в [0, vertex_count). Null и размер 0 выбирают последовательные тройки; ненулевой указатель и размер 0 — ни одного треугольника. Максимум 65 535 входных треугольников. |
| uvt, uvt_count | Null и размер 0 означают отсутствие разметки. Иначе ровно 2 или 3 double на вершину (u,v[,t]), конечные в ±1 000 000, t строго положительно. |
| culling | NONE=0, POSITIVE=1 (убрать обход по часовой стрелке), NEGATIVE=2 (убрать обход против часовой). |
| swf_version | Не ниже SWF 10. |
| out | Адрес выходного указателя; сохраняется при ошибке. |

Все координаты и индексы проверяются до отсечения даже вырожденных треугольников. Точно нулевая знаковая площадь пропускается. Сохраняется порядок оставшихся исходных треугольников. UVT не ограничивается диапазоном [0,1], что позволяет повторяемую выборку текстуры.

## Результат и владение

[FVM_OK](../include/flashvm/flashvm.h#L44) возвращает новый собственный mesh. Вызывать [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72) даже для пустого. [fvm_graphics_mesh_count](../include/flashvm/graphics_mesh.h#L73) возвращает число сохранившихся (0 для null); [fvm_graphics_mesh_get](../include/flashvm/graphics_mesh.h#L74) копирует треугольник по индексу оставшегося списка. В нём порядковый номер исходного треугольника, три исходных индекса, удвоенная знаковая площадь и uv_components (0, 2 или 3). Без UV u=v=0, t=1; с двумя компонентами UV t=1.

Ошибки: [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном входе/индексе/размере/лимите, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) при SWF ниже 10, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при выделении памяти. Ошибки build/get сохраняют выход. Заимствованные входы нужны только на время build.

Положительный T, диапазоны, точная длина и нулевая площадь — политика безопасности численного API FlashVM; поведение исторического Player на неверных данных требует отдельного эталона. Это не mesh Stage3D, standalone API построения не исполняет AS3; метод [drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) вызывает его через [C API клипа](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md). Отдельный [эталонный растр](FVM_GRAPHICS_MESH_DRAW.ru.md) рисует в пикселях устройства.

Исторический контракт обхода: [Adobe AS3 Developer's Guide, Using triangles for 3D effects](https://help.adobe.com/en_US/as3/dev/as3_devguide.pdf#page=383).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_build` | function | [include/flashvm/graphics_mesh.h:66](../include/flashvm/graphics_mesh.h#L66) |
| `fvm_graphics_mesh_count` | function | [include/flashvm/graphics_mesh.h:73](../include/flashvm/graphics_mesh.h#L73) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `fvm_graphics_mesh_get` | function | [include/flashvm/graphics_mesh.h:74](../include/flashvm/graphics_mesh.h#L74) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_GraphicsMeshTriangle` | struct | [include/flashvm/graphics_mesh.h:37](../include/flashvm/graphics_mesh.h#L37) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
