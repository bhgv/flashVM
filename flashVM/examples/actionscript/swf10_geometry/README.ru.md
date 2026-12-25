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
| Конструктор Matrix3D, appendScale, appendTranslation | Единичная матрица и композиция на месте, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d). |
| Конструктор Vector3D, x/y/z/w | Управляемая точка и числовые поля результата, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#vector3d). |
| transformVector | Новая точка, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d). |
| decompose, recompose, Orientation3D.QUATERNION, determinant | Новые компоненты, проверяемое восстановление и определитель, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d). |
| Конструктор PerspectiveProjection, focalLength, toMatrix3D | Автономная камера, установка расстояния и новая матрица, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#perspective). |
| Utils3D.projectVector | Новая спроецированная точка с однородной глубиной, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#perspective). |
| clone, invert | Независимая копия и проверяемое обращение, [контракт](../../../doc/AVM2_SWF10_GEOMETRY.ru.md#matrix3d). |
| Math.round, trace | Округление для вывода и передача трассы хосту, [Math](../../../src/avm2/math_members.cpp), [обработчик](../../../src/avm2/core_calls.inc). |
