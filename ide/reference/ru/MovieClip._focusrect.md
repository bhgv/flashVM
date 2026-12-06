# MovieClip._focusrect

[English](../en/MovieClip._focusrect.md)

Управляет настройкой рамки фокуса. У дочернего клипа может быть своё значение или унаследованная настройка.

## Синтаксис

```actionscript
clip._focusrect:Boolean
```

## Результат и ошибки

Укажите true или false. Значение null сбрасывает настройку дочернего клипа, а при чтении унаследованная настройка даёт null. У верхнего уровня по умолчанию true. Старые индексные чтения SWF 4/5 возвращают число.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip._focusrect = false;
trace(clip._focusrect);
```

[MovieClip](MovieClip.md) · [MovieClip.enabled](MovieClip.enabled.md) · [Руководство по реализации](../../../flashVM/doc/AVM1_DISPLAY_PROPERTIES.md) · [Реализация](../../../flashVM/src/standard/movieclip_legacy_options.cpp#L125) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_focusrect)
