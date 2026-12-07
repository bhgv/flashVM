# flash.geom.Point.normalize

[English](../en/flash.geom.Point.normalize.md)

Масштабирует вектор из начала координат до заданной длины. Для сохранения направления используйте ненулевой вектор.

## Синтаксис

```actionscript
normalize(length:Number):Void
```

## Параметры

- `length` — Нужная длина вектора в пикселях.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация FlashVM появилась в [0.32](../../../flashVM/doc/GEOMETRY_CLASSES.md). Доступна в SWF 8 в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var p = flash.geom.Point(2, 3);
var v = flash.geom.Point(3, 4);
v.normalize(10);
trace(v.x); // 6
```

## См. также

[flash.geom.Point](flash.geom.Point.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/flash/geom/Point.html#normalize%28%29)
