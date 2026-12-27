# Туториал AS3: перспективные Shader-заливки и обводки

[English](README.md) · [Справка Shader-стилей](../../../doc/AVM2_SWF10_GRAPHICS_SHADER_FILL.ru.md) · [C ABI отображаемой сетки](../../../doc/FVM_PBJ_NUMBER_GRID_RUN_MAPPED_RANGE.ru.md)

Плоскость координат Shader должна следовать за формой при Matrix3D и
PerspectiveProjection: нельзя просто интерполировать координаты текстуры
по экранным границам. Два ролика из исходников используют геометрию и независимые
пиксельные пробы [перспективных заливок](../swf10_projective_paint/README.ru.md)
и [обводок](../swf10_projective_stroke/README.ru.md). Вместо нативных
bitmap/gradient-стилей краской служит ближайшая выборка PBJ, созданная в конструкторе.

## Сборка и запуск

Подготовьте закреплённый ASC и растровый профиль с нативным JIT как в
[туториале геометрии](../swf10_geometry/README.ru.md). Из корня репозитория:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_projective_paint_render
cmake --build build-r04 --target flashvm_tests_avm2_graphics_projective_stroke_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-r04/flashvm_tests_avm2_graphics_projective_paint_render --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_shader_projective/GraphicsShaderProjectivePaintMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --runner build-r04/flashvm_tests_avm2_graphics_projective_stroke_render --ruffle ruffle-asc --swf-version 10 flashVM/examples/actionscript/swf10_shader_projective/GraphicsShaderProjectiveStrokeMovie.as
```

Два runner проверяют прямой растр Stage, отдельное воспроизведение после GC,
неединичные преобразования хоста и пиксельные пробы в интерпретаторе и нативном
JIT, при двух режимах оптимизации ASC. Отказ или несовпадение пикселя — ошибка.

## Порядок действий

1. В [ролике заливок](GraphicsShaderProjectivePaintMovie.as) `shaderFromBitmap`
   создаёт версию PBJ, объявления, один SAMPLE_NEAREST, привязывает RGBA-изображение.
   Транспонированная текстура 2 × 4 и несимметричная Matrix задают четыре
   локальные области цвета проецируемого контура с отверстием и маской.
2. Двухцветный Shader заполняет вторую проецируемую форму из индексированных треугольников без UVT; ColorMatrixFilter
   меняет каналы местами. Полупрозрачная текстура преобразуется смещениями цвета/альфы в оранжевую
   непрозрачную и пересекает near-плоскость; скрытый клип не появляется даже со смещением альфы.
3. В [ролике обводок](GraphicsShaderProjectiveStrokeMovie.as) используется
   lineShaderStyle и вложенная GraphicsShaderFill в GraphicsStroke.
   Изменение записи после публикации не меняет прежний стиль.
   Пересечение near, обычные стили, экранные Shader-обводки и hairline проверяют соседние пути.
4. FlashVM отображает центр каждого видимого пикселя через общую обратную карту
   и матрицу шейдера; маска скрытых отсчётов нулевая, смещение альфы их не открывает.
   Отдельная запись хранит готовый тайл.

См. [trace заливок](GraphicsShaderProjectivePaintMovie.trace.txt),
[trace линий](GraphicsShaderProjectiveStrokeMovie.trace.txt),
нативные [пиксельные пробы](../../../tests/avm2_graphics_projective_paint_render.cpp) /
[пробы обводок](../../../tests/avm2_graphics_projective_stroke_render.cpp).

Явные UVT, одноосевые или hinted перспективные обводки вне существующего
профиля проекции контура, GPU и историческая совместимость открыты.
