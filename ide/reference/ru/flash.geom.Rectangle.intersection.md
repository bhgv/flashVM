# flash.geom.Rectangle.intersection

[English](../en/flash.geom.Rectangle.intersection.md)

Возвращает новый прямоугольник для общей области. Если общая область не имеет положительной площади, результат пуст.

## Синтаксис

```actionscript
intersection(toIntersect:Rectangle):Rectangle
```

## Параметры

- `toIntersect` — Прямоугольник в той же системе координат.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.34](../../../flashVM/doc/RECTANGLE.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var r = flash.geom.Rectangle(10, 20, 40, 30);
var other = flash.geom.Rectangle(30, 25, 30, 20);
trace(r.intersection(other).width); // 20
```

## См. также

[flash.geom.Rectangle](flash.geom.Rectangle.md) · [flash.geom.Rectangle.intersects](flash.geom.Rectangle.intersects.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Rectangle.html#intersection%28%29)
