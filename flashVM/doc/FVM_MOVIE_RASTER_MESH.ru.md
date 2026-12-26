# fvm_movie_raster_mesh

[English](FVM_MOVIE_RASTER_MESH.md) · [Растр устройства](FVM_GRAPHICS_MESH_DRAW.ru.md) · [Affine-копия mesh](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) · [Урок C++98](../examples/embedding/graphics_mesh_record/README.ru.md)

```c
FVM_Result fvm_movie_raster_mesh(
    FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
    unsigned long max_work);
```

[Внутреннее C-объявление](../src/render/movie_raster.h#L24) · [Реализация](../src/render/movie_raster.cpp#L287) · [Пиксельный тест](../tests/avm2_graphics_mesh_record.cpp)

Добавить mesh устройства в существующую нативную запись movie raster. job — запись, созданная владельцем; mesh заимствуется; solid — цвет без bitmap. Необязательный bitmap содержит заимствованную RGBA-поверхность и параметры выборки/цвета; матрица игнорируется. max_work — лимит отсечённых проверяемых пикселей на вывод, как в fvm_graphics_mesh_draw.

При приёме проверяются mesh/стиль, выделяются собственные геометрия и контур, общий бюджет копированных команд учитывает mesh и пиксели, копируются активные строки текстуры. Ошибка приёма не публикует команду. Пустой mesh ничего не меняет. Управляемые объекты VM не удерживаются. После вызова исходные mesh и bitmap можно освобождать или менять. Запись силуэта использует непрозрачное покрытие mesh. Повторный вывод вызывает тот же raster C API, копируя и сдвигая геометрию при выводе в отсечённой/локальной плитке.

Неверный вход — FVM_INVALID_ARGUMENT; исчерпание бюджета записи или ошибка выделения — FVM_OUT_OF_MEMORY. Исчерпание объёма работы и отсутствие графики обнаруживаются при выводе. Это внутренний C-вход рендерера, не публичный самостоятельный конструктор job. Контур нужен для измерения; прежние ключи кэша контура и предпросмотр только сплошных контуров отключены для mesh. [Сохраняемый AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) записывает через этот API аффинную bitmap/solid заливку.
