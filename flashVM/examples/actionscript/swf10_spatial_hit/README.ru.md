# Урок AS3: попадание в пространственную форму

[English](README.md) · [SpatialHitTutorial.as](SpatialHitTutorial.as) · [Справка](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md)

## По шагам

1. Создать MovieClip и закрасить локальный прямоугольник 100×100 в положении (220,270). Проверить точки сцены (180,230) и (240,300).
2. Задать z=250, камеру с фокусом 250 и центром (100,150). Те же точки поменяются ролями.
3. Установить scrollRect=(10,20,30,40), проверить две соседние точки в проекции области.
4. Удалить scrollRect и назначить 2D Matrix. Возвращается исходная проверка.

## Сборка и запуск

Из корня репозитория. Нужны CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. ASC и объявления из закреплённой версии Ruffle используются только для компиляции.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

## Ожидаемая трасса

```text
flat false true
projected true false
viewport true false
reset true
```

Runner проверяет ASC с оптимизацией и без, затем интерпретатор и JIT.

## API

| API | Назначение |
|---|---|
| [hitTestPoint](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) | Проверка формы при true. |
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Глубина. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Параметры камеры. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.ru.md) | Возврат к affine. |
| [Graphics, scrollRect](../../../src/standard/movieclip.cpp) | Обычная заливка и область содержимого. |

Урок проверяет геометрию, не изображение. См. [урок C89](../../embedding/scene3d_hit/README.ru.md).
