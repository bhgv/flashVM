# MovieClip.cacheAsBitmap

[English](../en/MovieClip.cacheAsBitmap.md)

Запрашивает повторно используемый растровый слой клипа. Подходит для сложной стабильной графики и масок по альфа-каналу.

## Синтаксис

```actionscript
clip.cacheAsBitmap:Boolean
```

## Результат и ошибки

По умолчанию false. Активный фильтр тоже включает кэширование. Растеризатор повторно использует допустимые слои в пределах бюджета памяти, остальные рисует обычным способом. Для альфа-маски задайте флаг у результата и источника.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `true`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.cacheAsBitmap = true;
trace(clip.cacheAsBitmap);
```

[MovieClip](MovieClip.md) · [MovieClip.filters](MovieClip.filters.md) · [MovieClip.setMask](MovieClip.setMask.md) · [MovieClip.snapshotBitmap](MovieClip.snapshotBitmap.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_effects.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#cacheAsBitmap)
