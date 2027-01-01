# MovieClip.gotoAndStop

[English](../en/MovieClip.gotoAndStop.md)

Выбирает кадр таймлайна получателя и оставляет таймлайн на паузе.

## Синтаксис

```actionscript
clip.gotoAndStop(frame:Object):Void
```

## Параметры

- `frame` — Метка кадра этого таймлайна или числовой номер. Строка ищется как метка. Число округляется вниз и ограничивается диапазоном от 1 до `_totalframes`.

## Результат и ошибки

Без возвращаемого значения. Номер выбранного кадра доступен сразу. Список объектов и сценарий кадра обрабатываются при входе в кадр. Неизвестная метка в FlashVM даёт ошибку поиска.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Вызовите переход по номеру. В собранном ролике можно передать метку, заданную в том же таймлайне. В журнале появится `1`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.gotoAndStop(1);
trace(clip._currentframe);
```

[MovieClip](MovieClip.md) · [MovieClip.gotoAndPlay](MovieClip.gotoAndPlay.md) · [MovieClip._currentframe](MovieClip._currentframe.md) · [MovieClip.play](MovieClip.play.md) · [MovieClip.stop](MovieClip.stop.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_TICKS.md) · [Реализация](../../../flashVM/src/standard/movieclip_playhead.inc#L173) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#gotoAndStop%28%29)
