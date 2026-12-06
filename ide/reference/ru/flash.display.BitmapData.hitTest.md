# flash.display.BitmapData.hitTest

[English](../en/flash.display.BitmapData.hitTest.md)

Проверяет перекрытие по альфа-каналу в общей системе пикселей. Помогает отличить прозрачные поля от видимого рисунка.

## Синтаксис

```actionscript
image.hitTest(firstPoint:Point, firstAlphaThreshold:Number, secondObject:Object, [secondBitmapPoint:Point], [secondAlphaThreshold:Number = 1]):Boolean
```

## Параметры

- `firstPoint` — Положение левого верхнего угла первого изображения в общей системе координат.
- `firstAlphaThreshold` — Минимальная альфа от 0 до 255. В форме с точкой FlashVM трактует ноль как единицу.
- `secondObject` — Point, Rectangle, BitmapData или объект с соответствующими полями геометрии. Правая и нижняя границы Rectangle не включаются.
- `secondBitmapPoint` — Положение левого верхнего угла второго растра в общей системе. Требуется при сравнении с BitmapData.
- `secondAlphaThreshold` — Минимальная альфа второго растра от 0 до 255. По умолчанию 1.

## Результат и ошибки

Возвращает Boolean для допустимых аргументов. FlashVM может вернуть −1 для недопустимого получателя, −2 для первой точки, −3 для сравниваемого объекта или −4 для точки второго bitmap. Запрос использует позиции растров в общей системе пикселей.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Поместите начало bitmap в (10, 20) и проверьте непрозрачный пиксель в (11, 21). В Output появится `true`.

```actionscript
var image = flash.display.BitmapData(4, 3, true, 0);
image.setPixel32(1, 1, 255 * 16777216 + 16711680);
var origin = flash.geom.Point(10, 20);
var probe = flash.geom.Point(11, 21);
trace(image.hitTest(origin, 1, probe));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.getPixel32](flash.display.BitmapData.getPixel32.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [flash.display.BitmapData.getColorBoundsRect](flash.display.BitmapData.getColorBoundsRect.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_HIT_TEST.md) · [Реализация](../../../flashVM/src/standard/bitmap_ops.cpp#L685) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#hitTest%28%29)
