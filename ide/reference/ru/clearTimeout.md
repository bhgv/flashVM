# clearTimeout

[English](../en/clearTimeout.md)

Отменяет ожидающий вызов по идентификатору таймера. Пропущенный, неизвестный или неправильный идентификатор не меняет очередь.

## Синтаксис

```actionscript
clearTimeout(id:Number) : Void
```

## Параметры

- `id` — Положительный идентификатор, выданный при регистрации в том же контексте.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.621. Использует тот же планировщик контекста в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var pending = setTimeout(function() { trace("late"); }, 500);
clearTimeout(pending);
```

## См. также

[setTimeout](setTimeout.md) · [clearInterval](clearInterval.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/TIMERS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#clearTimeout%28%29)
