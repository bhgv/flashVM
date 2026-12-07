# Math.floor

[English](../en/Math.floor.md)

Вернуть наибольшее целое число, меньшее либо равное x. Отрицательная дробь округляется в сторону минус бесконечности.

## Синтаксис

```actionscript
floor(x:Number):Number
```

## Параметры

- `x` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.floor(0 - 22 / 10)); // -3
```

## См. также

[Math](Math.md) · [Math.ceil](Math.ceil.md) · [Math.round](Math.round.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#floor%28%29)
