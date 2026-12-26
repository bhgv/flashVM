# Урок AS3: индексированные треугольники и culling

[English](README.md) · [Исходник](GraphicsTrianglesTutorial.as) · [API](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md)

## По шагам

1. Задайте четыре угла и шесть индексов: первый треугольник имеет положительную площадь при y вниз, второй — отрицательную.
2. Разместите две фигуры в 100 пикселях друг от друга. Нарисуйте оба обхода в первой; во второй исключите положительный обход.
3. Измените входные векторы. Сохранённая геометрия не должна измениться.
4. Проверьте два внутренних положения в треугольниках каждой фигуры. В первой попадают обе точки, справа — только вторая.

## Сборка и запуск

Из корня репозитория, нужны CMake, Ninja, C/C++ toolchain, Git, Java и Python 3. При наличии используйте уже загруженный ruffle-asc на закреплённой ревизии.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline \
  flashVM/examples/actionscript/swf10_graphics_triangles/GraphicsTrianglesTutorial.as
```

## Ожидаемый trace

```text
both true true
culled false true
```


Runner проверяет обе настройки ASC, интерпретатор и JIT.

## API

| API | Назначение |
|---|---|
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) | Индексированные грани, отбор по обходу. |
| [Graphics.beginFill, endFill](../../../src/avm2/graphics.cpp) | Текущая одноцветная заливка. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверка силуэта mesh. |
| [Vector](../swf10_typed_data/README.ru.md) | Типизированные числа и индексы. |

[Урок C mesh](../../embedding/graphics_mesh/README.ru.md) · [Урок C растра UV](../../embedding/graphics_mesh_draw/README.ru.md) · [Тест UV/UVT и живого bitmap](../../../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as)
