# parseFloat

[English](../en/parseFloat.md)

Читает десятичное дробное число в начале строки. Начальные пробелы допускаются. Чтение останавливается после числовой части, при её отсутствии возвращается NaN.

## Синтаксис

```actionscript
parseFloat(string:String) : Number
```

## Параметры

- `string` — Исходная строка, после числа может идти обозначение единицы.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
trace(parseFloat(" 12.5px")); // 12.5
```

## См. также

[parseInt](parseInt.md) · [isNaN](isNaN.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#parseFloat%28%29)
