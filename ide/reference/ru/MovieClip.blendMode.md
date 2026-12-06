# MovieClip.blendMode

[English](../en/MovieClip.blendMode.md)

Выбирает способ смешивания растрового слоя клипа с уже нарисованным фоном. Начальный режим — `normal`.

## Синтаксис

```actionscript
clip.blendMode:Object
```

## Результат и ошибки

Задайте имя режима Flash, например `multiply`, или поддерживаемый числовой код. При чтении возвращается имя. Смешивание слоёв выполняет растровый движок.

## Доступность

Классический Flash Player 8+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `multiply`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.blendMode = "multiply";
trace(clip.blendMode);
```

[MovieClip](MovieClip.md) · [MovieClip.filters](MovieClip.filters.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_FILTERS.ru.md) · [Реализация](../../../flashVM/src/standard/movieclip_effects.cpp#L362) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#blendMode)
