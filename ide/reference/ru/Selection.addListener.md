# Selection.addListener

[English](../en/Selection.addListener.md)

Подписывает объект на onSetFocus(oldFocus, newFocus). Подписка сохраняется до удаления или завершения контекста.

## Синтаксис

```actionscript
addListener(listener:Object):Void
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.594. Оба плеера используют уведомления фокуса текущего контекста FlashVM.

## Пример

```actionscript
var entry = new Object();
entry.onSetFocus = function(oldFocus, newFocus) { trace(Selection.getFocus()); };
Selection.addListener(entry);
```

## См. также

[Selection](Selection.md) · [Selection.removeListener](Selection.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#addListener%28%29)
