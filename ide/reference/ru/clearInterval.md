# clearInterval

[English](../en/clearInterval.md)

Отменяет ожидающий вызов по идентификатору таймера. Пропущенный, неизвестный или неправильный идентификатор не меняет очередь.

## Синтаксис

```actionscript
clearInterval(intervalID:Number) : Void
```

## Параметры

- `intervalID` — Положительный идентификатор, выданный при регистрации в том же контексте.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.621. Использует тот же планировщик контекста в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var pending = setInterval(function() { trace("late"); }, 500);
clearInterval(pending);
```

## См. также

[setInterval](setInterval.md) · [clearTimeout](clearTimeout.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/TIMERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#clearInterval%28%29)
