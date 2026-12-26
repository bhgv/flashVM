# fvm_graphics_mesh_copy_affine

[English](FVM_GRAPHICS_MESH_COPY_AFFINE.md) · [Владение mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Независимый mesh](FVM_MOVIE_RASTER_MESH.ru.md) · [Урок C89](../examples/embedding/graphics_mesh_transform/README.ru.md)

```c
FVM_Result fvm_graphics_mesh_copy_affine(
    const FVM_GraphicsMesh *mesh, const FVM_Affine *matrix,
    FVM_GraphicsMesh **out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L106) · [Реализация](../src/capi/graphics_mesh.cpp#L308) · [Регрессия](../tests/avm2_graphics_mesh_record.cpp)

Скопировать заимствованный проверенный mesh в новый собственный mesh. Применить матрицу к каждой паре x/y в double, сохранив UV, T, исходные индексы и порядковый номер исходного треугольника. Знаковая площадь вычисляется заново. Отражение меняет знак без повторного локального culling. Точно вырожденные преобразованные треугольники пропускаются. Коэффициенты матрицы и результат должны быть конечными в ±1 000 000.

FVM_OK публикует новый mesh, в том числе пустой; освободить fvm_graphics_mesh_destroy. FVM_INVALID_ARGUMENT при неверном входе или непредставимой координате; FVM_OUT_OF_MEMORY при ошибке выделения. Ошибка сохраняет out. Входы заимствуются на время вызова. VM, backend и контекст не нужны. Это affine, не перспективная/world-проекция.
