# flash.display.BitmapData.pixelDissolve

[English](../en/flash.display.BitmapData.pixelDissolve.md)

Выбирает и обновляет порцию пикселей в повторяемой последовательности растворения. Вызывайте по кадрам для постепенной замены области.

## Синтаксис

```actionscript
target.pixelDissolve(sourceBitmap:BitmapData, sourceRect:Rectangle, destPoint:Point, [randomSeed:Number = 0], [numberOfPixels:Number], [fillColor:Number = 0]):Number
```

## Параметры

- `sourceBitmap` — Действующий BitmapData того же контекста. Может совпадать с получателем.
- `sourceRect` — Прямоугольник источника в пикселях. Передайте Rectangle или объект с числовыми x, y, width и height.
- `destPoint` — Пиксель назначения для совмещения с левым верхним углом запрошенной области. При отсечении относительное смещение сохраняется.
- `randomSeed` — Начальное зерно или продолжение из предыдущего вызова с той же геометрией. По умолчанию 0.
- `numberOfPixels` — Конечное неотрицательное количество на шаг. FlashVM округляет вниз и ограничивает отсечённой площадью. По умолчанию берётся одна тридцатая отсечённой площади с округлением вниз.
- `fillColor` — Слово ARGB для растворения внутри одного bitmap, когда источник совпадает с назначением.

## Результат и ошибки

Возвращает зерно продолжения. Для разных растров выбранные пиксели копируются, внутри одного они заливаются и прочитанная точка назначения не используется. Пустая область даёт ноль. Порядок выбирается детерминированной перестановкой FlashVM.

## Доступность

Flash Player 8 · AVM1 FlashVM, автономно и в связке с DisVM. Пиксельные буферы принадлежат своему контексту FlashVM.

## Пример

Обновите четыре пикселя за один шаг. Для анимации передавайте возвращённое зерно на следующий вызов. В Output появится `16711680`.

```actionscript
var source = flash.display.BitmapData(2, 2, false, 16711680);
var target = flash.display.BitmapData(4, 3, false, 0);
var point = flash.geom.Point(1, 1);
var next = target.pixelDissolve(source, source.rectangle, point, 0, 4);
trace(target.getPixel(1, 1));
```

[flash.display.BitmapData](flash.display.BitmapData.md) · [flash.display.BitmapData.copyPixels](flash.display.BitmapData.copyPixels.md) · [flash.display.BitmapData.noise](flash.display.BitmapData.noise.md) · [flash.display.BitmapData.threshold](flash.display.BitmapData.threshold.md) · [Руководство по реализации](../../../flashVM/doc/BITMAP_DISSOLVE.md) · [Реализация](../../../flashVM/src/standard/bitmap_dissolve.cpp#L59) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/flash/display/BitmapData.html#pixelDissolve%28%29)
