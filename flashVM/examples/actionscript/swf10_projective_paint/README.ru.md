# Перспективные bitmap- и градиентные контуры

[English](README.md) · [Исходник](GraphicsProjectivePaintTutorial.as) · [C API](../../../doc/FVM_PROJECTIVE_PAINT.ru.md)

В отличие от явных UV-треугольников, обычный bitmap/gradient-стиль имеет локальную affine-матрицу. Matrix3D наклоняет и фигуру, и её заливку; растр отсекает контур и обратно проецирует центры пикселей в локальные координаты заливки.

## Сборка и запуск

Из корня репозитория по инструкции ASC фиксированной версии в [геометрии SWF10](../swf10_geometry/README.ru.md).

```sh
cmake -S flashVM -B build-r04 -G Ninja -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-r04 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_graphics_projective_paint_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_projective_paint/GraphicsProjectivePaintTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_projective_paint_render flashVM/tests/fixtures/avm2/graphics_projective_paint/GraphicsProjectivePaintMovie.as
```

1. Создать два текселя и локальную матрицу bitmap.
2. Применить камеру/Matrix3D к клипу; отрисовать прямоугольник bitmap-заливки.
3. Создать локальную область градиента; нарисовать ещё один прямоугольник на той же плоскости.
4. Timeline сверяет trace; независимый fixture проверяет проецируемый bitmap, отверстие, маску, середину градиента/цветовой фильтр, near-пересечение и скрытую заливку. Интерпретатор и JIT используют один C API отрисовки.

- [GraphicsBitmapFill](../../../doc/AVM2_SWF10_GRAPHICS_BITMAP_FILL.ru.md)
- [GraphicsGradientFill](../../../doc/AVM2_SWF10_GRAPHICS_GRADIENT_FILL.ru.md)
- [Пространственная отрисовка сцены](../../../doc/AVM2_SPATIAL_RENDER.ru.md)
- [Обратная карта и C ABI заливки](../../../doc/FVM_PROJECTIVE_PAINT.ru.md)

Только заливки обычной сцены; не Stage3D и не перспективные обводки.
