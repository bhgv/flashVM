# flash.geom.Matrix

[English](../en/flash.geom.Matrix.md)

Хранит двумерное аффинное преобразование. Для точки `(x, y)` результат равен `(a*x + c*y + tx, b*x + d*y + ty)`. Вызов без аргументов создаёт единичную матрицу. Для явного преобразования передайте все шесть чисел.

## Синтаксис

```actionscript
Matrix([a:Number], [b:Number], [c:Number], [d:Number], [tx:Number], [ty:Number])
```

## Параметры

- `a` — Вклад X в новую координату X. Для единичной матрицы равен 1.
- `b` — Вклад X в новую координату Y. Для единичной матрицы равен 0.
- `c` — Вклад Y в новую координату X. Для единичной матрицы равен 0.
- `d` — Вклад Y в новую координату Y. Для единичной матрицы равен 1.
- `tx` — Сдвиг по горизонтали в пикселях.
- `ty` — Сдвиг по вертикали в пикселях.

![Точка перемещается из (2, 3) в (12, 7)](../images/matrix-translation.svg)

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

Компилятор FlashVM принимает вызов фабрики, показанный ниже. В классическом ActionScript используйте `new flash.geom.Matrix(...)`.

```actionscript
var m = flash.geom.Matrix();
var p = flash.geom.Point(2, 3);
m.translate(10, 4);
trace(m.transformPoint(p).x); // 12
```

## См. также

[flash.geom.Matrix.concat](flash.geom.Matrix.concat.md) · [flash.geom.Matrix.transformPoint](flash.geom.Matrix.transformPoint.md) · [flash.geom.Matrix.deltaTransformPoint](flash.geom.Matrix.deltaTransformPoint.md) · [flash.geom.Transform](flash.geom.Transform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Matrix.html) · [Учебник по ActionScript 2.0](https://open-flash.github.io/mirrors/learning-as2.pdf#page=384)
