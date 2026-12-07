# parseInt

[English](../en/parseInt.md)

Читает целое число в начале строки в заданной системе счисления. Передавайте основание явно для одинаковой интерпретации начальных нулей.

## Синтаксис

```actionscript
parseInt(expression:String, [radix:Number]) : Number
```

## Параметры

- `expression` — Текст, содержащий цифры для разбора.
- `radix` — Необязательное основание 2–36. При пропуске действуют правила префиксов и версии ролика.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
trace(parseInt("2a", 16)); // 42
```

## См. также

[parseFloat](parseFloat.md) · [Number.toString](Number.toString.md) · [isNaN](isNaN.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/NUMBER_LEGACY_CONVERSION.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#parseInt%28%29)
