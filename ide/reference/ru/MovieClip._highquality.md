# MovieClip._highquality

[English](../en/MovieClip._highquality.md)

Старый числовой переключатель качества для всего контекста FlashVM.

## Синтаксис

```actionscript
clip._highquality:Number
```

## Результат и ошибки

Чтение даёт 0 для LOW или MEDIUM, 1 для HIGH и 2 для BEST. При записи 0 выбирает LOW, значение выше 1.5 — BEST, остальные ненулевые числа — HIGH. Именованная запись null, undefined или NaN сохраняет настройку.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `BEST`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._quality;
clip._highquality = 2;
trace(clip._quality);
clip._quality = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._quality](MovieClip._quality.md) · [Руководство по реализации](../../../flashVM/doc/STAGE_QUALITY.md) · [Реализация](../../../flashVM/src/standard/movieclip_quality.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_highquality)
