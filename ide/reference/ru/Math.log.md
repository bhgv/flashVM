# Math.log

[English](../en/Math.log.md)

Вернуть натуральный логарифм по основанию e. Ноль даёт минус бесконечность, отрицательное значение — NaN.

## Синтаксис

```actionscript
log(x:Number):Number
```

## Параметры

- `x` — Положительное число для вещественного результата.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.log(Math.E)); // 1
```

## См. также

[Math](Math.md) · [Math.exp](Math.exp.md) · [Math.LN10](Math.LN10.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#log%28%29)
