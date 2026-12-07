# updateAfterEvent

[English](../en/updateAfterEvent.md)

Запрашивает перерисовку после завершения поддерживаемого события ввода или обработчика интервала. FlashVM ставит запрос перерисовки в очередь хоста. Вызов действует внутри подходящего обработчика.

## Синтаксис

```actionscript
updateAfterEvent() : Void
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM поддерживает этот стандартный API в SWF версий 5–8. Самостоятельный плеер и плеер в связке с DisVM используют одну реализацию. Реализация появилась во FlashVM [0.623](../../../flashVM/doc/UPDATE_AFTER_EVENT.ru.md).

## Пример

```actionscript
this.onMouseMove = function() {
    cursor_mc._x = _xmouse;
    cursor_mc._y = _ymouse;
    updateAfterEvent();
};
```

## См. также

[Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#updateAfterEvent%28%29)
