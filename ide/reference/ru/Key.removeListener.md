# Key.removeListener

[English](../en/Key.removeListener.md)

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
- Реализация появилась во FlashVM 0.590. Хост устанавливает Key и доставляет события клавиатуры. Плеер в связке с DisVM использует тот же механизм подписки в контексте.

## Пример

```actionscript
var entry = new Object();
entry.onKeyDown = function() { trace(Key.getCode()); };
Key.addListener(entry);
trace(Key.removeListener(entry));
```

## См. также

[Key](Key.md) · [Key.addListener](Key.addListener.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/KEYBOARD_LISTENERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Key.html#removeListener%28%29)
