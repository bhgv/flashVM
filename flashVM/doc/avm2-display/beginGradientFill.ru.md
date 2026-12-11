# Graphics.beginGradientFill

[English](beginGradientFill.md) · [Сцена AVM2](README.ru.md)

```actionscript
beginGradientFill(type:String, colors:Array, alphas:Array, ratios:Array,
                  matrix:Matrix = null, spreadMethod:String = "pad",
                  interpolationMethod:String = "rgb", focalPointRatio:Number = 0):void
```

Выбирает градиентную заливку следующих контуров. Действует до следующего стиля заливки, [endFill](endFill.ru.md) или [clear](clear.ru.md). Цвета, позиции и матрица копируются при вызове, уже созданные контуры сохраняют свой стиль.

- `type` принимает `GradientType.LINEAR` или `GradientType.RADIAL`.
- `colors` содержит от 1 до 15 значений RGB в младших 24 битах. Массивы `alphas` и `ratios` должны иметь ту же длину. Непрозрачность ограничивается диапазоном 0–1. Конечные позиции 0–255 округляются вниз и идут в порядке неубывания. Совпадающие позиции образуют резкий переход.
- `matrix` преобразует координаты градиента в локальные пиксели. FlashVM применяет единичную матрицу при `null`. [createGradientBox](createGradientBox.ru.md) задаёт размер и положение области. Коэффициенты конечны, их модуль не превышает 1 000 000. Матрица должна быть обратимой.
- `spreadMethod` принимает `SpreadMethod.PAD` для продолжения крайних цветов, `SpreadMethod.REFLECT` для отражения или `SpreadMethod.REPEAT` для повтора.
- `interpolationMethod` принимает `InterpolationMethod.RGB` для смешивания в кодированных RGB и `InterpolationMethod.LINEAR_RGB` для смешивания в линейном свете.
- `focalPointRatio` задаёт смещение фокуса радиального градиента. В этой версии FlashVM поддерживает строго внутренние значения от −1 до +1. Для линейного градиента фокус неприменим.

FlashVM выдаёт `ArgumentError` № 2004 при неверных параметрах градиента. Аргументы неподходящих типов дают `TypeError`. Установка стиля синхронна в интерпретаторе и JIT.

```actionscript
var m:Matrix = new Matrix();
m.createGradientBox(16, 8, 0, 6, 50);
pen.beginGradientFill(GradientType.LINEAR, [0xff0000, 0x0000ff], [1, 1], [0, 255], m);
pen.drawRect(2, 50, 24, 8);
pen.endFill();
```

[Обводка](lineGradientStyle.ru.md) · [Реализация](../../src/avm2/graphics_gradient.cpp)
