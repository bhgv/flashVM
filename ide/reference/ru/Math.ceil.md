# Math.ceil

[English](../en/Math.ceil.md)

Вернуть наименьшее целое число, большее либо равное x. Отрицательная дробь округляется в сторону нуля.

## Синтаксис

```actionscript
ceil(x:Number):Number
```

## Параметры

- `x` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.ceil(0 - 22 / 10)); // -2
```

## См. также

[Math](Math.md) · [Math.floor](Math.floor.md) · [Math.round](Math.round.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#ceil%28%29)
