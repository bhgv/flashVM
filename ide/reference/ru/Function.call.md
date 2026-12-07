# Function.call

[English](../en/Function.call.md)

Вызывает функцию с явным получателем и отдельными аргументами.

## Синтаксис

```actionscript
call(thisObject:Object, [...parameters]):Object
```

## Параметры

- `thisObject` — Объект, используемый как this во время вызова.
- `parameters` — Необязательные позиционные аргументы в порядке передачи.

## Результат и поведение

Возвращает результат функции. FlashVM передаёт исключения вызывающему коду.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var state = new Object();
state.base = 40;
var addToBase = function(delta) { return this.base + delta; };
trace(addToBase.call(state, 2)); // 42
```

## См. также

[Function](Function.md) · [Function.apply](Function.apply.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_FUNCTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Function.html#call%28%29)
