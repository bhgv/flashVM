# MovieClip._currentframe

[English](../en/MovieClip._currentframe.md)

Читает номер выбранного кадра собственного таймлайна клипа. Нумерация начинается с 1.

## Синтаксис

```actionscript
clip._currentframe:Number
```

## Результат и ошибки

Свойство доступно для чтения. После перехода показывает выбранный кадр, даже если его сценарий ожидает следующего входа в кадр.

## Доступность

Классический Flash Player 4+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

На пробном таймлайне создайте дочерний клип и проверьте значение в Output. В журнале появится `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.gotoAndStop(1);
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [Реализация](../../../flashVM/src/standard/movieclip_display_names.inc#L66) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#_currentframe)
