# MovieClip._y

[English](../en/MovieClip._y.md)

Положение начала клипа по вертикали в пикселях в системе координат родителя. У нового клипа оно равно 0.

## Синтаксис

```actionscript
clip._y:Number
```

## Результат и ошибки

Задайте конечное число пикселей. Перенос сдвигает клип и его потомков.

## Доступность

Классический Flash Player 3+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `32`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._y = 32;
trace(clip._y);
```

[MovieClip](MovieClip.md) · [MovieClip._x](MovieClip._x.md) · [MovieClip.localToGlobal](MovieClip.localToGlobal.md) · [MovieClip._height](MovieClip._height.md) · [Реализация](../../../flashVM/src/standard/movieclip_local_transform.inc#L36) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_y)
