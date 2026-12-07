# Function.apply

[English](../en/Function.apply.md)

Вызывает функцию с явным получателем и массивом аргументов. Если значения уже известны по отдельности, используйте call.

## Синтаксис

```actionscript
apply(thisObject:Object, [argArray:Array]):Object
```

## Параметры

- `thisObject` — Объект, используемый как this во время вызова.
- `argArray` — Необязательный массив аргументов по порядку. При пропуске передаётся ноль аргументов.

## Результат и поведение

Возвращает значение функции. Пустые позиции массива передаются как undefined.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var state = new Object();
state.scale = 6;
var scaled = function(n) { return n * this.scale; };
trace(scaled.apply(state, [7])); // 42
```

## См. также

[Function](Function.md) · [Function.call](Function.call.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_FUNCTIONS.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Function.html#apply%28%29)
