# fvm_movie_raster_mesh

[English](FVM_MOVIE_RASTER_MESH.md) · [Растр устройства](FVM_GRAPHICS_MESH_DRAW.ru.md) · [Affine-копия mesh](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) · [Урок C++98](../examples/embedding/graphics_mesh_record/README.ru.md)

```c
FVM_Result fvm_movie_raster_mesh(
    FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Внутреннее C-объявление](../src/render/movie_raster.h#L24) · [Реализация](../src/render/movie_raster.cpp#L287) · [Пиксельный тест](../tests/avm2_graphics_mesh_record.cpp)

Добавить mesh устройства в существующую нативную запись movie raster. job — запись, созданная владельцем; mesh заимствуется; solid — цвет без bitmap. Необязательный bitmap содержит заимствованную RGBA-поверхность и параметры выборки/цвета; матрица игнорируется. max_work — лимит отсечённых проверяемых пикселей на вывод, как в [fvm_graphics_mesh_draw](../include/flashvm/graphics_mesh.h#L98).

При приёме проверяются mesh/стиль, выделяются собственные геометрия и контур, общий бюджет копированных команд учитывает mesh и пиксели, копируются активные строки текстуры. Ошибка приёма не публикует команду. Пустой mesh ничего не меняет. Управляемые объекты VM не удерживаются. После вызова исходные mesh и bitmap можно освобождать или менять. Запись силуэта использует непрозрачное покрытие mesh. Повторный вывод вызывает тот же raster C API, копируя и сдвигая геометрию при выводе в отсечённой/локальной плитке.

Неверный вход — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); исчерпание бюджета записи или ошибка выделения — [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Исчерпание объёма работы и отсутствие графики обнаруживаются при выводе. Это внутренний C-вход рендерера, не публичный самостоятельный конструктор job. Контур нужен для измерения; прежние ключи кэша контура и предпросмотр только сплошных контуров отключены для mesh. [Сохраняемый AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) записывает через этот API аффинную bitmap/solid заливку.

[Перспективные явные bitmap mesh](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) также записываются через этот API.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_BitmapPaint` | struct | [include/flashvm/bitmap_paint.h:10](../include/flashvm/bitmap_paint.h#L10) |
| `fvm_graphics_mesh_draw` | function | [include/flashvm/graphics_mesh.h:98](../include/flashvm/graphics_mesh.h#L98) |
| `FVM_GraphicsMesh` | struct | [src/capi/graphics_mesh_storage.hpp:11](../src/capi/graphics_mesh_storage.hpp#L11) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_movie_raster_mesh` | function | [src/render/movie_raster.cpp:299](../src/render/movie_raster.cpp#L299) |
| `FVM_MovieRaster` | struct | [src/render/movie_raster.cpp:110](../src/render/movie_raster.cpp#L110) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_RasterColor` | struct | [include/flashvm/raster.h:33](../include/flashvm/raster.h#L33) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
