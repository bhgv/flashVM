# MovieClip.play

[English](../en/MovieClip.play.md)

Продолжает этот таймлайн с текущего кадра.

## Синтаксис

```actionscript
clip.play():Void
```

## Результат и ошибки

Без возвращаемого значения. Вызов включает воспроизведение на следующих шагах таймлайна. Вложенные клипы имеют собственные таймлайны.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. У пустого клипа один кадр. Для проверки перехода вызовите команду у клипа с несколькими кадрами. В журнале появится `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.play();
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndPlay](MovieClip.gotoAndPlay.md) · [MovieClip.gotoAndStop](MovieClip.gotoAndStop.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip._totalframes](MovieClip._totalframes.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_TICKS.md) · [Реализация](../../../flashVM/src/standard/movieclip_playhead.inc#L25) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#play%28%29)
