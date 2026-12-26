# Урок AS3: именованные параметры Graphics

[English](README.md) · [Исходник](GraphicsOptionsTutorial.as) · [API](../../../doc/AVM2_SWF10_GRAPHICS_OPTIONS.ru.md)

## По шагам

1. Разрешить токен GraphicsPathCommand динамически и проверить совпадение с прямым импортом.
2. Именованными селекторами перемещения/линии и NON_ZERO нарисовать левый треугольник.
3. Нарисовать правый треугольник с TriangleCulling.NEGATIVE; его площадь положительна, он остаётся.
4. Две внутренние точки должны попадать в фигуры.

## Сборка и запуск

Из корня репозитория, нужны CMake, Ninja, C и C++ компиляторы, Git, Java, Python 3; при наличии используйте уже загруженный ASC на закреплённой ревизии.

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
  flashVM/examples/actionscript/swf10_graphics_options/GraphicsOptionsTutorial.as
```


## Ожидаемый trace

```text
same class true
inside true true
```

## API

| API | Назначение |
|---|---|
| [GraphicsPathCommand, GraphicsPathWinding, TriangleCulling](../../../doc/AVM2_SWF10_GRAPHICS_OPTIONS.ru.md) | Именованные селекторы нативного Graphics API. |
| [Graphics.drawPath](../../../doc/AVM2_GRAPHICS_DRAWPATH.ru.md) | Рисовать путь типизированными командами и числами. |
| [Graphics.drawTriangles](../../../doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) | Индексированные/неиндексированные треугольники, локальное отсечение. |
| [getDefinitionByName](../../../doc/AVM2_TEXT_REFLECTION.ru.md) | Разрешать видимый токен класса. |
| [Shape.hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверять точную геометрию. |
