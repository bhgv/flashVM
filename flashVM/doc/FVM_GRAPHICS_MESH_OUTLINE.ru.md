# fvm_graphics_mesh_outline

[English](FVM_GRAPHICS_MESH_OUTLINE.md) · [API mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Урок C89](../examples/embedding/graphics_mesh/README.ru.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.ru.md)

```c
FVM_Result fvm_graphics_mesh_outline(
    const FVM_GraphicsMesh *mesh, FVM_Path **out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L86) · [Реализация](../src/capi/graphics_mesh.cpp#L272)

По заимствованному корректному mesh вернуть новый собственный путь по четыре команды на оставшийся треугольник: MOVE, LINE, LINE, CLOSE. Нормировать отрицательный обход на положительный в экранных координатах, сохранив порядок треугольников. Заливка nonzero представляет одноцветное объединение, в том числе перекрытия с противоположным исходным обходом. UVT в путь не переносится.

[FVM_OK](../include/flashvm/flashvm.h#L44): вызывающий владеет путём, mesh сохраняется. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном входе, [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при ошибке выделения; out сохраняется при ошибке. Освободить через [fvm_path_destroy](../include/flashvm/path.h#L64). Подходит для одноцветных масок и hit-геометрии. Покомпонентная альфа-композиция треугольников, растеризация текстур, сглаживание общих рёбер и семантика обводок не заявляются.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_outline` | function | [include/flashvm/graphics_mesh.h:88](../include/flashvm/graphics_mesh.h#L88) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Path` | struct | [src/capi/path_c.cpp:33](../src/capi/path_c.cpp#L33) |
| `fvm_path_destroy` | function | [include/flashvm/path.h:64](../include/flashvm/path.h#L64) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
