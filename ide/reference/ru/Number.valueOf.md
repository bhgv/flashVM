# Number.valueOf

[English](../en/Number.valueOf.md)

Возвращает числовой примитив Number из объекта-обёртки.

## Синтаксис

```actionscript
valueOf():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.10. Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var value = new Number(6);
trace(value.valueOf() * 7); // 42
```

## См. также

[Number](Number.md) · [Number.toString](Number.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/STANDARD_NUMBER.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#valueOf%28%29)
