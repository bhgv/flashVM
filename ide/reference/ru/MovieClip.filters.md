# MovieClip.filters

[English](../en/MovieClip.filters.md)

Читает или заменяет упорядоченный массив растровых фильтров клипа. Растеризатор применяет их к слою по порядку.

## Синтаксис

```actionscript
clip.filters:Array
```

## Результат и ошибки

При записи копируются параметры поддерживаемых типизированных фильтров. Для правки присвойте массив заново. Пустой массив снимает эффекты. Покрытие и пределы памяти определяет растеризатор.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне очистите список фильтров и прочитайте его. В Output появится `0`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.filters = [];
var applied = clip.filters;
trace(applied.length);
```

[Виды фильтров](flash.filters.md) · [MovieClip](MovieClip.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [MovieClip.blendMode](MovieClip.blendMode.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/clip_filters.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#filters)
