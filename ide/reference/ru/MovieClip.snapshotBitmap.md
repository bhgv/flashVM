# MovieClip.snapshotBitmap

[English](../en/MovieClip.snapshotBitmap.md)

Создаёт независимую растровую миниатюру MovieClip в локальных координатах. Её можно разместить на обычной глубине bitmap.

## Синтаксис

```actionscript
clip.snapshotBitmap(width:Number, height:Number, scaleX:Number, scaleY:Number, translateX:Number, translateY:Number, [deferred:Boolean = false]):BitmapData
```

## Параметры

- `width, height` — Целые размеры растра от 1 до 2880 пикселей каждый. Рисунок обрезается по указанному прямоугольнику.
- `scaleX, scaleY` — Конечные ненулевые коэффициенты масштаба локальных координат. 1 соответствует исходному масштабу.
- `translateX, translateY` — Конечные смещения в пикселях результата, применяемые после масштабирования.
- `deferred` — При false по умолчанию растеризация происходит сразу в потоке владельца. True создаёт независимый ресурс, который растеризуется по запросу, в том числе в рабочем потоке парного проигрывателя.

## Результат и ошибки

Возвращает BitmapData с исходным прозрачным фоном. Клип снимается в своём пространстве даже скрытым, а его потомки сохраняют преобразования и видимость. Для последующих правок сделайте новый снимок. В сборке без AGG и Cairo корректный вызов даёт undefined.

## Доступность

Расширение AVM1 FlashVM · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. В проигрывателе с растеризацией снимите рисунок 40 × 20 в половинном масштабе. В Output появится `20`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var preview = clip.snapshotBitmap(20, 10, 1 / 2, 1 / 2, 0, 0);
trace(preview.width);
```

[MovieClip](MovieClip.md) · [MovieClip.attachBitmap](MovieClip.attachBitmap.md) · [MovieClip.getRect](MovieClip.getRect.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_SNAPSHOT_BITMAP.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_snapshot.inc)
