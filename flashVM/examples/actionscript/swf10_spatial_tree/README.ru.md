# Урок: пространственная поза дерева MovieClip

[English](README.md) · [SpatialTreeTutorial.as](SpatialTreeTutorial.as) · [Руководство](../../../doc/SCENE3D_CLIP.ru.md)

Этот исполняемый класс документа AS3 показывает, как создать родителя и потомка,
задать пространственную позу, получить матрицу относительно документа и
вернуться к 2D. Это числовой урок без GPU и перспективной растеризации.

## Пошаговый разбор

1. Создать группу и потомка MovieClip и добавить оба в дерево. Потомок имеет (5,7).
2. Создать Matrix3D, задать перенос (50,20,100) и присвоить transform.matrix3D.
   Привязывается тот же объект, синхронизируется XY прежнего affine-вывода.
3. Изменить переданный Matrix3D: клип получает (80,20,100). Проверить ===.
   Копия clone() независима: её identity() не меняет клип. Для второго
   клипа нужна копия, иначе при привязке возникает #2189.
4. Записать group.x=90 и group.z=110, проверить, что pose сохраняет
   идентичность. getRelativeMatrix3D(this) возвращает преобразование потомка в систему документа:
   (95,27,110). Проверить null перед чтением результата.
5. Присвоить обычную Matrix, удалив пространственную позу. Записать group.z=0,
   чтобы снова перевести (10,20,0) в пространственную форму; присвоить
   null в matrix3D, чтобы получить единичную 2D-матрицу. Отсоединить потомков.
   Правка прежней позы после отвязки не перемещает клип. GC собирает недостижимые значения.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_tree/SpatialTreeTutorial.as
```

Оба движка и обе настройки оптимизации ASC проверяют точный вывод.

## Ожидаемый вывод

```text
group Vector3D(80, 20, 100)
same true
clone 80 0
scalar Vector3D(90, 20, 110) true
item 95 27 110
flat true 10 20
promoted Vector3D(10, 20, 0)
reset true 0 0
```

## API и реализация

| API | Назначение, владение и ограничения |
|---|---|
| [MovieClip()](../../../src/avm2/construct_value.inc) | Создаёт управляемый нативный узел. |
| [addChild](../../../src/avm2/display_list.cpp) | Добавляет удерживаемую связь родителя. |
| [removeChild](../../../src/avm2/display_list.cpp) | Отсоединяет потомка без ручного удаления. |
| [DisplayObject.x, y, z](../../../doc/AVM2_DISPLAYOBJECT_Z.ru.md) | Чтение/запись локальных пикселей; z=0 создаёт позу. |
| [Matrix3D()](../../../doc/AVM2_MATRIX3D_CONSTRUCTOR.ru.md) | Новая независимая единичная матрица. |
| [Matrix3D.clone](../../../doc/AVM2_MATRIX3D_CLONE.ru.md) | Создаёт независимую матрицу. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_MATRIX3D_APPENDTRANSLATION.ru.md) | Изменяет координаты получателя. |
| [DisplayObject.transform](../../../src/avm2/display_transform.cpp) | Связанная обёртка удерживает узел. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.ru.md) | Привязка и получение того же объекта. |
| [Transform.getRelativeMatrix3D](../../../doc/AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md) | Новая относительная матрица либо null; без ожидания GPU. |
| [Matrix3D.position](../../../src/avm2/matrix3d.cpp) | Независимый Vector3D переноса. |
| [Vector3D.x, y, z](../../../src/avm2/vector3d.cpp) | Чтение числовой копии. |
| [Matrix()](../../../src/avm2/matrix.cpp) | Создаёт управляемую GC affine. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.ru.md) | Копирует affine и удаляет позу; null переводит её в 3D. |
| [trace](../../../src/avm2/core_calls.inc) | Передаёт диагностику хосту теста. |

Только поток-владелец VM; нет ручного освобождения. [Масштабы и повороты 3D](../swf10_spatial_basis/README.ru.md) описаны в отдельном уроке. Камера, перспективный вывод, границы и попадание ввода ещё не подключены.

С 0.2514 отдельный [урок привязки камеры](../swf10_attached_projection/README.ru.md) показывает настройки камеры, не растеризацию.

С 0.2515 отдельный [урок копирования всего Transform](../swf10_spatial_copy/README.ru.md) показывает независимую матрицу, цвет и сохранение камеры назначения.
