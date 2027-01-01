# MovieClip.useHandCursor

[English](../en/MovieClip.useHandCursor.md)

Хранит настройку курсора-руки у интерактивного клипа. Начальное значение — true.

## Синтаксис

```actionscript
clip.useHandCursor:Boolean
```

## Результат и ошибки

FlashVM хранит свойство в экземпляре. Отображением системного указателя управляет проигрыватель или встраивающее приложение.

## Доступность

Классический Flash Player 6+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `false`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.useHandCursor = false;
trace(clip.useHandCursor);
```

[MovieClip](MovieClip.md) · [MovieClip.enabled](MovieClip.enabled.md) · [Реализация](../../../flashVM/src/standard/movieclip_factory.inc#L277) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#useHandCursor)
