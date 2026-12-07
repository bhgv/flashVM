# Function

[English](../en/Function.md)

Вызываемое значение с параметрами и захваченным лексическим окружением. Сохраните его для повторного вызова или установки в объект.

## Синтаксис

```actionscript
Function
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var twice = function(value) { return value * 2; };
trace(twice(21)); // 42
```

## См. также

[Function.call](Function.call.md) · [Function.apply](Function.apply.md) · [setTimeout](setTimeout.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_FUNCTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Function.html)
