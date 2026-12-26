# Урок: масштабы и повороты локальной Matrix3D

[English](README.md) · [SpatialBasisTutorial.as](SpatialBasisTutorial.as) · [Справочник](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md)

Создаём нативный клип, переводим его из 2D в 3D и изменяем ту же матрицу скалярами. Урок проверяет числа, а не перспективную растеризацию.

## Пошаговый разбор

1. Создать MovieClip и добавить его в дерево. Записать x=10, y=20. Чтение scaleZ=1 не создаёт позу.
2. Записать scaleZ=1. Сохранить ссылку live на Matrix3D.
3. Записать scaleX=-2, затем 0. Задать rotationY=90 градусов и вернуть scaleX=-2. Проверить, что направление восстановлено.
4. Записать z=30. Прочитать независимый rawData: первый пространственный столбец после поворота равен приблизительно (0,0,2). Проверить идентичность матрицы.
5. Присвоить null в matrix3D. Убедиться, что позы нет, scaleZ=1 и rotationY=0. Отсоединить клип: сборщик мусора управляет временем жизни.

## Сборка и запуск

Из корня репозитория: CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git.
Компилятор ASC и декларации импортируются из зафиксированной ревизии Ruffle;
они не загружаются как классы VM.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Оба движка и обе настройки оптимизации ASC проверяют точный вывод.

## Ожидаемый вывод

```text
flat true 1
scalars -2 90 30
column 0 0 2
identity true
reset true 1 0
```

## API и реализация

| API | Назначение, владение и ограничения |
|---|---|
| [MovieClip()](../../../src/avm2/construct_value.inc), [addChild/removeChild](../../../src/avm2/display_list.cpp) | Управляемый нативный клип и связи родителя. |
| [scaleX/Y/Z](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) | Локальные масштабы со знаком (1 = 100%). |
| [rotation/X/Y/Z](../../../doc/AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) | Углы в градусах; поворот Rz*Ry*Rx. |
| [x/y/z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Перенос в пикселях. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.ru.md) | Живая ссылка, null удаляет позу. |
| [Matrix3D.rawData](../../../src/avm2/matrix3d.cpp) | Копия 16 коэффициентов по столбцам. |
| [Math.round](../../../src/avm2/core_calls.inc), [trace](../../../src/avm2/core_calls.inc) | Читаемая числовая диагностика. |

Только поток-владелец; не освобождать вручную. Точное поведение Flash при сдвиге осей и нулевых масштабах ещё не проверено.
