# Selection.removeListener

[English](../en/Selection.removeListener.md)

Снимает подписку ранее зарегистрированного объекта. Передайте тот же объект.

## Синтаксис

```actionscript
removeListener(listener:Object):Boolean
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Результат и поведение

Возвращает признак удаления. При последующей доставке этот получатель пропускается.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.594. Оба плеера используют уведомления фокуса текущего контекста FlashVM.

## Пример

```actionscript
var entry = new Object();
entry.onSetFocus = function(oldFocus, newFocus) { trace(Selection.getFocus()); };
Selection.addListener(entry);
trace(Selection.removeListener(entry));
```

## См. также

[Selection](Selection.md) · [Selection.addListener](Selection.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/INPUT_TEXT.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Selection.html#removeListener%28%29)
