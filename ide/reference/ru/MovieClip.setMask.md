# MovieClip.setMask

[English](../en/MovieClip.setMask.md)

Ограничивает видимую и интерактивную часть MovieClip покрытием другого клипа.

## Синтаксис

```actionscript
clip.setMask(mask:Object):Void
```

## Параметры

- `mask` — Действующий клип того же контекста или разрешаемый путь. Для отсоединения передайте null. Векторная маска использует геометрию заливки.

## Результат и ошибки

Без возвращаемого значения. Маска скрывается из обычной отрисовки. Её перемещение меняет покрытие. В SWF 8 включите `cacheAsBitmap` у обоих клипов для маски по альфа-каналу. Недопустимые связи, включая циклы, отклоняются.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Маска оставляет видимой левую половину панели шириной 40 пикселей. Вызов `clip.setMask(null)` вернёт всю панель. В Output появится `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
var mask = _root.createEmptyMovieClip("windowShape", 11);
mask.beginFill(0);
mask.moveTo(0, 0);
mask.lineTo(20, 0);
mask.lineTo(20, 20);
mask.lineTo(0, 20);
mask.endFill();
clip.setMask(mask);
trace(clip.hitTest(32, 10, true));
```

[MovieClip](MovieClip.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [MovieClip.beginFill](MovieClip.beginFill.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_mask.cpp#L68) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#setMask%28%29)
