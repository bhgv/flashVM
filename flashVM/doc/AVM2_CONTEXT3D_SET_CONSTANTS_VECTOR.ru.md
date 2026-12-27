# Context3D.setProgramConstantsFromVector

[English](AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.md) · [Программы](AVM2_STAGE3D_PROGRAMS.ru.md) · [Пример](../examples/actionscript/swf13_stage3d/README.ru.md)

## Синтаксис

```actionscript
function setProgramConstantsFromVector(programType:String, firstRegister:int, data:Vector.<Number>, numRegisters:int = -1):void
```

Пакет: `flash.display3D`. Профиль FP11.0 / SWF13.

Копирует целые регистры float4 из начала `data` в выбранный банк контекста.
`programType` — vertex или fragment; базовый FP11.0 имеет 128 vc и 28 fc
регистров. `firstRegister` отсчитывается с нуля. Явный неотрицательный
`numRegisters` задаёт число регистров, лишние элементы игнорируются.
Значение -1 по умолчанию использует весь вектор; реализация отклоняет
неполный последний регистр, не придумывая отсутствующие компоненты.
Историческое поведение для неполного вектора ещё требует сопоставления.
Нулевое число допустимо до конца банка включительно. Каждый копируемый
Number должен представляться конечным binary32; неконечность/переполнение
дают ArgumentError 2004. Неизвестный тип программы — ArgumentError 2008,
неверный тип источника — TypeError 1034 (null — 2007), неверный диапазон,
число регистров или недостаточный источник — RangeError. Удалённый контекст
выдаёт Error. При отказе нет частичной записи. Выбранная программа,
настроенная поверхность и компиляция шейдера не требуются. Исходный вектор
неизменен; после вызова его можно удалить или изменить. Вызов только в
потоке владельца, без диспетчеризации в провайдер/GPU.

[C API](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.ru.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.ru.md) · [Реализация](../src/avm2/stage3d_constants.cpp).
