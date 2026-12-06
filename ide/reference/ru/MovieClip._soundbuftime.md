# MovieClip._soundbuftime

[English](../en/MovieClip._soundbuftime.md)

Хранит общую для клипов контекста настройку звукового буфера AVM1. Начальное значение — 5 секунд.

## Синтаксис

```actionscript
clip._soundbuftime:Number
```

## Результат и ошибки

Значение контекста хранится в целых секундах со знаком. Реальной буферизацией управляет проигрыватель. При записи null, undefined или NaN значение сохраняется.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `3`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var saved = clip._soundbuftime;
clip._soundbuftime = 3;
trace(clip._soundbuftime);
clip._soundbuftime = saved;
```

[MovieClip](MovieClip.md) · [MovieClip._quality](MovieClip._quality.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_PROPERTIES.md) · [Реализация](../../../flashVM/src/standard/movieclip_legacy_options.cpp#L181) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_soundbuftime)
