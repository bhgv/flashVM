# fvm_graphics_mesh_outline

[English](FVM_GRAPHICS_MESH_OUTLINE.md) · [API mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Урок C89](../examples/embedding/graphics_mesh/README.ru.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.ru.md)

```c
FVM_Result fvm_graphics_mesh_outline(
    const FVM_GraphicsMesh *mesh, FVM_Path **out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L86) · [Реализация](../src/capi/graphics_mesh.cpp#L261)

По заимствованному корректному mesh вернуть новый собственный путь по четыре команды на оставшийся треугольник: MOVE, LINE, LINE, CLOSE. Нормировать отрицательный обход на положительный в экранных координатах, сохранив порядок треугольников. Заливка nonzero представляет одноцветное объединение, в том числе перекрытия с противоположным исходным обходом. UVT в путь не переносится.

FVM_OK: вызывающий владеет путём, mesh сохраняется. FVM_INVALID_ARGUMENT при неверном входе, FVM_OUT_OF_MEMORY при ошибке выделения; out сохраняется при ошибке. Освободить через fvm_path_destroy. Подходит для одноцветных масок и hit-геометрии. Покомпонентная альфа-композиция треугольников, растеризация текстур, сглаживание общих рёбер и семантика обводок не заявляются.
