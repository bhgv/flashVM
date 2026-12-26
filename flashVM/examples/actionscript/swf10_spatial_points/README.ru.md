# Урок: проецируемые координаты DisplayObject

[English](README.md) · [SpatialPointTutorial.as](SpatialPointTutorial.as) · [Справка](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md)

Плоский потомок может находиться в пространственном дереве. Переведём координату плоскости в пиксели сцены, восстановим её по лучу и спроецируем точку другой глубины. Пример выводит трассу, а не изображение.

## Пошагово

1. Вставить родителя и потомка MovieClip. Родитель z=250, потомок (220,270).
2. Привязать PerspectiveProjection к родителю, установить focalLength=250 и projectionCenter=(100,150).
3. Локальная точка (40,-20,0) становится мировой (260,250,250). При коэффициенте глубины 2 пиксель равен (180,200).
4. Обратный луч пересекает локальную плоскость потомка в (40,-20,0). Произвольную глубину он не восстанавливает.
5. Локальная точка (0,0,250) имеет мировую глубину 500; коэффициент 3 даёт (140,190).

## Сборка и запуск

Из корня репозитория, нужны CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. ASC и объявления из закреплённой ревизии Ruffle используются только при компиляции.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

## Ожидаемая трасса

```text
screen 180 200
local 40 -20 0
deeper 140 190
```

Runner компилирует с оптимизацией ASC и без неё, проверяет интерпретатор и JIT.

## API

| API | Назначение |
|---|---|
| [z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Задать глубину родителя. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Копировать и изменить локальную камеру. |
| [localToGlobal, globalToLocal3D, local3DToGlobal](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) | Перевод координат между сценой и локальным пространством. |
| [Vector3D](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#vector3d) | Передать локальные xyz или получить пересечение плоскости. |

Клип, вход и результаты управляются в том же контексте. GPU и перспективная растеризация не нужны. Для встраивания — [C89](../../embedding/scene3d_points/README.ru.md).
