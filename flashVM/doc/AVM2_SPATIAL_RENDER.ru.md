# SWF10: пространственный вывод одноцветных, bitmap-, градиентных заливок и mesh

**0.3056.** [CTest](../cmake/tests/NativeAs3.cmake) сверяет пиксели сетки, [заливок](../tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as) и [обводок](../tests/fixtures/avm2/graphics_projective_stroke/GraphicsProjectiveStrokeMovie.as) для каждой версии SWF от 10 до 43. В каталоге нативной сборки с тестами запустите `ctest -R avm2_graphics_projective_`. Каждый исходник собирается с оптимизацией и без неё. Проверяются оба режима выполнения. Результат относится к трём сценам и не доказывает полноту API этих версий.

[MeshCamera](../examples/actionscript/swf10_projective_mesh/MeshCamera.as) использует Matrix3D, UVT, маску и изменение текстуры после передачи геометрии. [Проверка пикселей](../tests/avm2_graphics_projective_mesh_render.cpp) сверяет 14 точек при двух преобразованиях вида, напрямую и по записи после сборки мусора. Штатный компилятор собирает оба варианта оптимизации для интерпретатора и JIT. Отдельно сохранён [независимый исходник ASC](../tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as).

[English](AVM2_SPATIAL_RENDER.md) · [Урок AS3](../examples/actionscript/swf10_spatial_render/README.ru.md) · [Урок C89](../examples/embedding/scene3d_path_device/README.ru.md)

## Штатная сцена

При наличии Matrix3D на узле или предке числовой снимок world/camera получают через [fvm_scene3d_clip_projection_state](../include/flashvm/scene3d.h#L348). Обычные 2D цепочки сохраняют прежний affine-путь. Преобразование хоста входит в числители до деления и отсечения. Общий [C ABI](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) формирует путь заливки в координатах устройства; обход контуров и правило заливки сохраняются.

[Снимок и проекция](../src/standard/movieclip_spatial_render.inc#L22) · [Передача пути растру](../src/standard/movieclip_spatial_render.inc#L65) · [Общий render](../src/standard/movieclip_clip_renderer.inc#L8) · [Контуры](../src/standard/movieclip_vector_paints.inc) · [Viewport](../src/standard/movieclip_viewport_render.inc).

Поддерживаются одноцветные заливки путей, геометрические маски, scrollRect и непрозрачный прямоугольный фон узла; порядок отрисовки прежний. Прямой растр и detached recording используют тот же контур, не требуют отдельного рендерера JIT. Допуск 0.125 в единицах устройства; порог глубины 1e-6 выбран реализацией, не является доказанным near plane Flash Player.

Треугольники с явными bitmap UV/UVT используют общий [C ABI проекции mesh](FVM_GRAPHICS_MESH_PROJECT_DEVICE.ru.md) с отсечением по положительной глубине/viewport и интерполяцией с обратной глубиной. Штатный вывод и независимая запись используют одну геометрию. [Пиксельный fixture](../tests/fixtures/avm2/graphics_projective_mesh/GraphicsProjectiveMeshMovie.as).

Обычные bitmap/gradient-контуры используют [C ABI обратной перспективной выборки](FVM_PROJECTIVE_PAINT.ru.md) с тем же проецированным покрытием. Локальные матрицы заливки сохраняют смысл. Независимый replay плитки копирует карту и учитывает её начало.

Обводки normal с положительной толщиной и без pixelHinting разворачиваются до проекции в [единое покрытие](FVM_PATH_STROKE_OUTLINE.ru.md), затем рисуются как сплошной, bitmap или градиентный контур.

## BitmapData.draw

AVM2 рисует поддерево источника без авторской позы корня и внешних предков. [C API проекции поддерева](FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md) подготавливает каждого потомка; корень и плоские потомки сохраняют аффинный путь. Локальные камеры задают проекцию, а Matrix вызова draw служит преобразованием устройства после перспективы. clipRect получателя, смешивание цвета и транзакционный scratch-буфер остаются в [пути draw](BITMAP_DRAW.md). Тот же backend вызывается нативными методами интерпретатора и JIT. Источник, снятый со Stage, продолжает рисовать удерживаемых потомков; проверка отсоединения ограничена корнем рисования. AVM1 и внутреннее legacy-рисование не изменены.

См. [урок AS3](../examples/actionscript/swf10_spatial_bitmap_draw/README.ru.md) и [тест](../tests/fixtures/avm2/swf10/SpatialBitmapDrawMovie.as). Это правило реализации, требующее сверки выбора камеры с эталонным плеером.

Когда script mask принадлежит поддереву рисования, цель и маска используют общий базис проекции источника; affine-цепочка родителей маски композируется без обращения матрицы корня. Взаимные связи видимости маски ограничены удерживаемым поддеревом даже после снятия источника со Stage. Внешнее отображение масок и группы alpha coverage сохраняют прежние ограничения. См. [урок маски](../examples/actionscript/swf10_spatial_bitmap_mask/README.ru.md).

## Ограничения

- Не Stage3D: нет z-буфера, AGAL и программируемых шейдеров.
- Одноосевые или hinted-обводки, текст, внешние группы script masks при draw и некоторые специальные пути остаются affine; полная визуальная совместимость в смешанных сценах не утверждается.
- Пространственная Scale9-деформация пока не выполняется; захват путей sink без размеров поверхности возвращает UNSUPPORTED для пространственного узла.
- Эффекты на краях поверхности, пространственный drag, специальные состояния кнопок, смешанные Loader и полная совместимость клиппинга требуют отдельных тестов.
- Кривая приближается прямыми отрезками до отсечения; крайне мелкие детали могут исчезать.

[Нативный пиксельный runner](../tests/avm2_scene3d_render.cpp) · [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as) · [Пространственный ввод](AVM2_SPATIAL_INPUT.ru.md).

Экранные none и hairline без pixelHinting используют [проекцию открытой оси](FVM_SCENE3D_PROJECT_CENTERLINE_DEVICE.ru.md) с последующим построением экранного покрытия.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_clip_projection_state` | function | [include/flashvm/scene3d.h:348](../include/flashvm/scene3d.h#L348) |
<!-- source-links:end -->
