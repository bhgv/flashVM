# flash.geom.Rectangle

[English](../en/flash.geom.Rectangle.md)

Описывает прямоугольник, стороны которого параллельны осям. Положение и размер задаются в пикселях. Вызов без аргументов обнуляет все четыре поля. При нулевой или отрицательной ширине либо высоте прямоугольник пуст.

## Синтаксис

```actionscript
Rectangle(x:Number, y:Number, width:Number, height:Number)
```

## Параметры

- `x` — Левая граница в пикселях.
- `y` — Верхняя граница в пикселях.
- `width` — Ширина в пикселях.
- `height` — Высота в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

Компилятор FlashVM принимает вызов фабрики, показанный ниже. В классическом ActionScript используйте `new flash.geom.Rectangle(...)`.

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
trace(r.right); // 50
trace(r.bottom); // 50
```

## См. также

[flash.geom.Rectangle.contains](flash.geom.Rectangle.contains.md) · [flash.geom.Rectangle.intersection](flash.geom.Rectangle.intersection.md) · [flash.geom.Rectangle.union](flash.geom.Rectangle.union.md) · [flash.geom.Rectangle.isEmpty](flash.geom.Rectangle.isEmpty.md) · [flash.geom.Transform](flash.geom.Transform.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html)
