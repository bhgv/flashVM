# Key.addListener

[English](../en/Key.addListener.md)

Подписывает объект на onKeyDown и onKeyUp. Подписка сохраняется до удаления или завершения контекста.

## Синтаксис

```actionscript
addListener(listener:Object):Void
```

## Параметры

- `listener` — Объект-получатель в том же контексте. Передайте этот же объект для снятия подписки.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.590. Хост устанавливает Key и доставляет события клавиатуры. Плеер в связке с DisVM использует тот же механизм подписки в контексте.

## Пример

```actionscript
var entry = new Object();
entry.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(entry);
```

## См. также

[Key](Key.md) · [Key.removeListener](Key.removeListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD_LISTENERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#addListener%28%29)
