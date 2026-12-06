# MovieClip._quality

[English](../en/MovieClip._quality.md)

Настройка качества растра для всего контекста. По умолчанию `HIGH`. В `LOW` покрытие вектора двоичное, при `MEDIUM`, `HIGH` и `BEST` FlashVM применяет сглаживание растеризатора.

## Синтаксис

```actionscript
clip._quality:String
```

## Результат и ошибки

Чтение даёт название в верхнем регистре. При записи регистр ASCII не важен. Неизвестная строка сохраняет прежнюю настройку.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `LOW`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._quality;
clip._quality = "low";
trace(clip._quality);
clip._quality = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._highquality](MovieClip._highquality.md) · [MovieClip.cacheAsBitmap](MovieClip.cacheAsBitmap.md) · [Руководство по реализации](../../../flashVM/doc/STAGE_QUALITY.md) · [Реализация](../../../flashVM/src/standard/movieclip_quality.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_quality)
