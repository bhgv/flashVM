# Math.sqrt

[English](../en/Math.sqrt.md)

Вернуть неотрицательный квадратный корень. Отрицательные значения, кроме отрицательного нуля, дают NaN.

## Синтаксис

```actionscript
sqrt(x:Number):Number
```

## Параметры

- `x` — Неотрицательное число для вещественного результата.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.sqrt(81)); // 9
```

## См. также

[Math](Math.md) · [Math.pow](Math.pow.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#sqrt%28%29)
