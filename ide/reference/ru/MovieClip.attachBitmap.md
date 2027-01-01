# MovieClip.attachBitmap

[English](../en/MovieClip.attachBitmap.md)

Размещает живой BitmapData в списке отображения родителя. Пиксели получают те же преобразования и порядок отрисовки, что и другие потомки.

## Синтаксис

```actionscript
parent.attachBitmap(bitmap:BitmapData, depth:Number, [pixelSnapping:String = "auto"], [smoothing:Boolean = false]):Void
```

## Параметры

- `bitmap` — BitmapData из контекста клипа. Правки пикселей будут видны при следующей отрисовке.
- `depth` — Целая глубина у этого родителя, от −16384 до 1048575 в FlashVM. Для динамической графики используйте неотрицательные глубины.
- `pixelSnapping` — Необязательное `auto` (по умолчанию), `always` или `never`. В автоматическом режиме перенос округляется при единичной линейной части матрицы. `always` действует также при масштабе и вращении.
- `smoothing` — Необязательный флаг, по умолчанию false. Значение true включает интерполяцию при выборке пикселей.

## Результат и ошибки

Без возвращаемого значения. Глубина участвует в габаритах и порядке отрисовки, но узел анонимный и `getInstanceAtDepth` возвращает для него undefined. Очистка рисования родителя сохраняет узел. Чтобы убрать его, замените объект на этой глубине или снимите контейнер.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. В FlashVM с растеризацией снимите синюю плашку и прикрепите изображение на глубину 1. В журнале появится `24`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var swatch = _root.createEmptyMovieClip("swatch", 11);
swatch.beginFill(3434393);
swatch.moveTo(0, 0);
swatch.lineTo(24, 0);
swatch.lineTo(24, 16);
swatch.lineTo(0, 16);
swatch.endFill();
var pixels = swatch.snapshotBitmap(24, 16, 1, 1, 0, 0);
swatch.removeMovieClip();
clip.attachBitmap(pixels, 1, "never", true);
trace(clip._width);
```

[MovieClip](MovieClip.md) · [MovieClip.beginBitmapFill](MovieClip.beginBitmapFill.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_ATTACH_BITMAP.md) · [Реализация](../../../flashVM/src/standard/movieclip_method_bindings.inc#L34) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#attachBitmap%28%29)
