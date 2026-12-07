# Number.toString

[English](../en/Number.toString.md)

Форматирует Number как текст. Для шестнадцатеричной записи целого числа выберите основание 16.

## Синтаксис

```actionscript
toString([radix:Number]):String
```

## Параметры

- `radix` — Необязательное основание 2–36. По умолчанию 10. FlashVM отбрасывает дробную часть основания и выбирает 10 для значения вне диапазона.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Реализация появилась во FlashVM 0.10. Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var value = new Number(255);
trace(value.toString(16)); // ff
```

## См. также

[Number](Number.md) · [parseInt](parseInt.md) · [Number.valueOf](Number.valueOf.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/NUMBER_LEGACY_RADIX.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Number.html#toString%28%29)
