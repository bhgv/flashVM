# fvm_graphics_mesh_copy_affine

[English](FVM_GRAPHICS_MESH_COPY_AFFINE.md) · [Владение mesh](FVM_GRAPHICS_MESH_BUILD.ru.md) · [Независимый mesh](FVM_MOVIE_RASTER_MESH.ru.md) · [Урок C89](../examples/embedding/graphics_mesh_transform/README.ru.md)

```c
FVM_Result fvm_graphics_mesh_copy_affine(
    const FVM_GraphicsMesh *mesh, const FVM_Affine *matrix,
    FVM_GraphicsMesh **out);
```

[Объявление](../include/flashvm/graphics_mesh.h#L106) · [Реализация](../src/capi/graphics_mesh.cpp#L319) · [Регрессия](../tests/avm2_graphics_mesh_record.cpp)

Скопировать заимствованный проверенный mesh в новый собственный mesh. Применить матрицу к каждой паре x/y в double, сохранив UV, T, исходные индексы и порядковый номер исходного треугольника. Знаковая площадь вычисляется заново. Отражение меняет знак без повторного локального culling. Точно вырожденные преобразованные треугольники пропускаются. Коэффициенты матрицы и результат должны быть конечными в ±1 000 000.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует новый mesh, в том числе пустой; освободить [fvm_graphics_mesh_destroy](../include/flashvm/graphics_mesh.h#L72). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном входе или непредставимой координате; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при ошибке выделения. Ошибка сохраняет out. Входы заимствуются на время вызова. VM, backend и контекст не нужны. Это affine, не перспективная/world-проекция.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `fvm_graphics_mesh_copy_affine` | function | [include/flashvm/graphics_mesh.h:108](../include/flashvm/graphics_mesh.h#L108) |
| `fvm_graphics_mesh_destroy` | function | [include/flashvm/graphics_mesh.h:72](../include/flashvm/graphics_mesh.h#L72) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
