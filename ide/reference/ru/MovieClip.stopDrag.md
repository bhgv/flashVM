# MovieClip.stopDrag

[English](../en/MovieClip.stopDrag.md)

Завершает активное перетаскивание в контексте FlashVM.

## Синтаксис

```actionscript
clip.stopDrag():Void
```

## Результат и ошибки

Без возвращаемого значения. Перетаскивание может завершить любой действующий MovieClip контекста. Клип остаётся в достигнутом положении.

## Доступность

Классический Flash Player 5+ · AVM1 FlashVM до SWF 8 · FlashVM отдельно и в связке с DisVM.

## Пример

Запустите код на пробном таймлайне. Начните и сразу завершите перетаскивание. В интерактивном ролике второй вызов поместите в обработчик отпускания. В Output появится `Drag ended`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.startDrag(false);
clip.stopDrag();
trace("Drag ended");
```

[MovieClip](MovieClip.md) · [MovieClip.startDrag](MovieClip.startDrag.md) · [MovieClip._xmouse](MovieClip._xmouse.md) · [Руководство по реализации](../../../flashVM/doc/MOVIECLIP_DRAG.md) · [Реализация](../../../flashVM/src/standard/movieclip_stop_drag.cpp) · [Официальный справочник](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#stopDrag%28%29)
