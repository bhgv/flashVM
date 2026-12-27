# Context3D.setProgramConstantsFromMatrix

[English](AVM2_CONTEXT3D_SET_CONSTANTS_MATRIX.md) · [Программы](AVM2_STAGE3D_PROGRAMS.ru.md) · [Пример](../examples/actionscript/swf13_stage3d/README.ru.md)

## Синтаксис

```actionscript
function setProgramConstantsFromMatrix(programType:String, firstRegister:int, matrix:Matrix3D, transposedMatrix:Boolean = false):void
```

Пакет: `flash.display3D`. Профиль FP11.0 / SWF13.

Копирует шестнадцать коэффициентов Matrix3D в четыре последовательных
регистра. `programType` выбирает vc или fc, `firstRegister` отсчитывается
с нуля, `matrix` — живая локальная Matrix3D. False (по умолчанию) копирует
порядок rawData по столбцам; true меняет индексы строки и столбца перед
копированием. Источник не меняется. Все четыре float4 должны помещаться в
128 регистров вершинного или 28 фрагментного банка. C API целиком проверяет
компоненты до записи. Неверный тип программы — ArgumentError 2008,
неконечные компоненты — ArgumentError 2004, неверный тип матрицы —
TypeError 1034 (null — 2007), выход диапазона — RangeError. Удалённый
контекст выдаёт Error. Те же требования потока владельца и GC, что при
загрузке вектора. Поверхность, выбранная программа и GPU не нужны.
Несимметричная матрица в SWF-тесте проверяет оба порядка относительно
нативного банка; отдельное сравнение с Adobe ещё требуется.

[C API](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.ru.md) · [Реализация](../src/avm2/stage3d_constants.cpp).
