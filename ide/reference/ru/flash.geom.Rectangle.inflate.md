# flash.geom.Rectangle.inflate

[English](../en/flash.geom.Rectangle.inflate.md)

Раздвигает противоположные границы на одинаковую величину с сохранением центра. Положительные значения расширяют прямоугольник, отрицательные сужают.

## Синтаксис

```actionscript
inflate(dx:Number, dy:Number):Void
```

## Параметры

- `dx` — Величина по горизонтали в пикселях.
- `dy` — Величина по вертикали в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
r.inflate(3, 5);
trace(r.width); // 46
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.inflatePoint](flash.geom.Rectangle.inflatePoint.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#inflate%28%29)
