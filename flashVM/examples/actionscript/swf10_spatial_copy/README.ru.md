# Урок: копирование пространственного Transform

[English](README.md) · [SpatialCopyTutorial.as](SpatialCopyTutorial.as) · [Справочник](../../../doc/AVM2_DISPLAYOBJECT_TRANSFORM.ru.md)

Копирование локальной матрицы и цвета между двумя клипами SWF 10. Источник и назначение остаются независимыми; GPU и окно не нужны.

## По шагам

1. Создать и добавить два MovieClip. Задать источнику (10,20,80), масштаб X=-2, Y-поворот 90°, alpha=0.5.
2. У цели задать Z=100 и сохранить её живую матрицу. Назначить отдельную камеру с центром (77,88).
3. Присвоить цели Transform источника. Новая Matrix3D отлична от обеих прежних матриц; параметры позы и alpha скопированы.
4. Изменить Z источника и старую Matrix3D цели. Новая поза и заданный центр камеры цели не изменяются.
5. Вернуть источник в 2D с переносом (7,9); повторить присваивание. У цели matrix3D=null, z=0. Цвет сохраняется при копии.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
```

## Ожидаемые строки

```text
copy true true 10 20 80 -2 90 0.5
independent 80 77
flat true 7 9 0 0.5
```

Два режима ASC и оба движка; JIT должен выполнять машинный код без интерпретаторного fallback.

## API

| API | Назначение |
|---|---|
| [DisplayObject.transform](../../../doc/AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) | Атомарно скопировать локальные матрицу и цвет. |
| [DisplayObject.z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Перенос в пикселях, создание пространственной позы. |
| [scaleX, rotationY](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) | Масштаб со знаком и вращение в градусах. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.ru.md) | Живая матрица; независимое владение после копии. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.ru.md) | Установить локальную affine и убрать 3D-позу. |
| [Transform.perspectiveProjection](../../../doc/AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) | Локальная камера; не меняется при присваивании всего Transform. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d) | Изменить старую, уже независимую матрицу. |

Поток-владелец; не переносить объекты между контекстами. Не демонстрирует настоящий перспективный вывод. Для хоста см. [C89](../../embedding/scene3d_copy/README.ru.md).
