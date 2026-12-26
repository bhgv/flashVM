# Урок: проекция точки в геометрии SWF 10

Это программа AS3 с классом документа. Она составляет преобразование, разбирает, восстанавливает его и проецирует дробную точку. В конце проверяет восстановление исходной точки обращением.

## Шаги

1. Создать единичную Matrix3D, добавить масштаб (2,3,1) и перенос (10,-5,2). Из точки (1.25,2.5,3) получается (12.5,2.5,5).
2. Разложить в кватернионном представлении и восстановить новую матрицу. Определитель равен 6. Вектор компонент — независимая копия.
3. Создать автономную камеру с фокусным расстоянием 100. Utils3D делит спроецированные координаты на глубину 5, давая x=250 и y=50.
4. Обратить восстановленную матрицу. При false сообщить о вырождении, при true преобразовать мировую точку обратно и округлить небольшую погрешность binary32 в y.

MovieClip и значения геометрии управляются VM. Явное освобождение, callback и межпоточный доступ не нужны. Урок не отображает сцену и не демонстрирует прикреплённую камеру или GPU.

[English](README.md) · [Исходник](GeometryTutorial.as) · [Руководство](../../../doc/AVM2_SWF10_GEOMETRY.ru.md)

## Сборка и запуск

Из корня репозитория, нужны CMake, Ninja, компиляторы C/C++, Java, Python 3 и Git. Указанная ревизия предоставляет ASC и декларации для компиляции. Runner оборачивает ABC в SWF 10 и загружает его в FlashVM.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.as
```

Runner сверяет трассы в обоих движках с оптимизацией ASC и без неё. При наличии JIT проверяются нативные входы. Временные файлы компилятора очищаются автоматически.

## Ожидаемый вывод каждого режима

```text
world 12.5 2.5 5
restore true 6
screen 250 50 5
local 1.25 2.5 3
```

## API и реализация

| API | Роль в программе |
|---|---|
| [Matrix3D()](../../../doc/AVM2_MATRIX3D_CONSTRUCTOR.ru.md) | Создание независимой единичной матрицы. |
| [Matrix3D.appendScale](../../../doc/AVM2_MATRIX3D_APPENDSCALE.ru.md) | Композиция масштаба на месте. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_MATRIX3D_APPENDTRANSLATION.ru.md) | Композиция переноса в координатах родителя. |
| [Vector3D()](../../../doc/AVM2_VECTOR3D_CONSTRUCTOR.ru.md) | Создание управляемой точки. |
| [Matrix3D.transformVector](../../../doc/AVM2_MATRIX3D_TRANSFORMVECTOR.ru.md) | Возврат новой преобразованной точки. |
| [Matrix3D.decompose](../../../doc/AVM2_MATRIX3D_DECOMPOSE.ru.md) | Возврат независимых снимков компонент. |
| [Matrix3D.recompose](../../../doc/AVM2_MATRIX3D_RECOMPOSE.ru.md) | Восстановление на месте; проверить Boolean-результат. |
| [PerspectiveProjection()](../../../doc/AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.ru.md) | Создание отдельной числовой камеры. |
| [PerspectiveProjection.toMatrix3D](../../../doc/AVM2_PERSPECTIVEPROJECTION_TOMATRIX3D.ru.md) | Возврат независимой матрицы проекции. |
| [Utils3D.projectVector](../../../doc/AVM2_UTILS3D_PROJECTVECTOR.ru.md) | Возврат новой спроецированной точки с однородной глубиной. |
| [Matrix3D.clone](../../../doc/AVM2_MATRIX3D_CLONE.ru.md) | Копирование матрицы без общего состояния. |
| [Matrix3D.invert](../../../doc/AVM2_MATRIX3D_INVERT.ru.md) | Обращение на месте только при успехе. |
| Vector3D.x, y, z, w | Чтение числовых координат. [Контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#vector3d); [исходник](../../../src/avm2/vector3d.cpp#L190). |
| Matrix3D.determinant | Чтение определителя без изменения матрицы. [Контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d); [исходник](../../../src/avm2/matrix3d.cpp#L180). |
| Orientation3D.QUATERNION | Выбор кватернионного представления. [Контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d); [исходник](../../../src/avm2/display_options.cpp#L175). |
| PerspectiveProjection.focalLength | Задание фокусного расстояния в пикселях. [Контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#perspective); [исходник](../../../src/avm2/perspective.cpp#L272). |
| [Math.round](../../../src/avm2/math_members.cpp) | Округление для трассы. |
| [trace](../../../src/avm2/core_calls.inc) | Передача трассы хосту. |

[Полный пофункциональный справочник геометрии](../../../doc/AVM2_SWF10_GEOMETRY_REFERENCE.ru.md).

С 0.2514 см. также [урок привязанной камеры](../swf10_attached_projection/README.ru.md).
