# Урок AS3: пространственные границы

[English](README.md) · [SpatialBoundsTutorial.as](SpatialBoundsTutorial.as) · [Справочник](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md)

## Шаги

1. Нарисовать квадрат 100×100 в клипе (220,270).
2. Задать глубину 250, фокус 250 и центр (100,150): ширина на сцене уменьшается вдвое.
3. Сравнить getRect(stage) с getRect(panel) и выполнить hitTestPoint с false.
4. Вернуть affine-матрицу.

## Сборка и запуск

Из корня репозитория: CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. ASC используется только для компиляции.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

## Ожидаемая трасса

```text
flat 220 270 100 100
stage 160 210 50 50
local 0 0 100 100
bounds-hit true false
reset 220 270 100 100
```

Runner проверяет обе настройки ASC, интерпретатор и JIT.

## API

| API | Назначение |
|---|---|
| [getRect, hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) | Пространственные границы. |
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Глубина. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Камера. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.ru.md) | Сброс 3D. |

[Урок C89](../../embedding/scene3d_bounds/README.ru.md)
