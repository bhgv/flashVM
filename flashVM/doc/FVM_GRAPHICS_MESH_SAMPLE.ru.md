# fvm_graphics_mesh_sample

[English](FVM_GRAPHICS_MESH_SAMPLE.md) · [Владение mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Урок C89](../examples/embedding/graphics_mesh/README.ru.md) · [Draw API](FVM_GRAPHICS_MESH_DRAW.ru.md)

## Запрос

```c
FVM_Result fvm_graphics_mesh_sample(
    const FVM_GraphicsMesh *mesh, size_t triangle,
    double x, double y, FVM_GraphicsMeshSample *out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L79) · [Реализация](../src/capi/graphics_mesh.cpp#L187)

mesh — заимствованный корректный mesh, triangle — индекс оставшегося треугольника, x и y — ограниченные конечные локальные пиксели, out — ненулевой выходной указатель. Для внешней точки [FVM_OK](../include/flashvm/flashvm.h#L44) с inside=0 и нулями остальных полей. Для покрытой точки inside=1, веса в исходном порядке вершин и u,v,t. Граница включена; это геометрический запрос, а не правило растеризации top-left.

При барицентрических весах w0,w1,w2 вычислить T = sum(wi*ti), U = sum(wi*ti*ui)/T, V = sum(wi*ti*vi)/T. Двухкомпонентный UV имеет ti=1 и аффинную интерполяцию. Без UV U=V=0, T=1. UVT остаётся в пространстве текстурных координат; выборка текселей, повтор и фильтрация — отдельная работа.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном mesh/индексе/позиции/out либо непредставимой арифметике; сохраняет out. O(1), без VM/GC и выделения памяти. Тесты независимо вычисляют сетку 13×13 на прямоугольном треугольнике при двух направлениях обхода.

Точные предикаты для почти вырожденных фигур и полуоткрытые рёбра растра не сертифицированы. Семантика Stage3D не заявляется.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_mesh_sample` | function | [include/flashvm/graphics_mesh.h:81](../include/flashvm/graphics_mesh.h#L81) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_GraphicsMeshSample` | struct | [include/flashvm/graphics_mesh.h:47](../include/flashvm/graphics_mesh.h#L47) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
