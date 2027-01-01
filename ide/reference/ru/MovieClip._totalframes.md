# MovieClip._totalframes

[English](../en/MovieClip._totalframes.md)

Читает число кадров в таймлайне клипа. У нового пустого клипа один кадр.

## Синтаксис

```actionscript
clip._totalframes:Number
```

## Результат и ошибки

Свойство доступно для чтения. У дочернего таймлайна может быть другое число кадров, чем у родителя.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
trace(clip._totalframes);
```

[MovieClip](MovieClip.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip._framesloaded](MovieClip._framesloaded.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L77) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_totalframes)
