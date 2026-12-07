# Number

[English](../en/Number.md)

Преобразует значение в число AVM1. Вызов Number(value) возвращает примитив, а new Number(value) создаёт объект-обёртку.

## Синтаксис

```actionscript
Number(num:Object)
```

## Параметры

- `num` — Входное значение. Вызов без аргумента даёт ноль. Явное undefined в SWF 4–6 преобразуется в ноль, в SWF 7–8 в NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.10. Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var wrapped = new Number("42");
trace(wrapped.valueOf()); // 42
```

## См. также

[Number.valueOf](Number.valueOf.md) · [isNaN](isNaN.md) · [parseInt](parseInt.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Number.html)
