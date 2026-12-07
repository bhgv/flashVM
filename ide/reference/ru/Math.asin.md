# Math.asin

[English](../en/Math.asin.md)

Вернуть угол в радианах от −π/2 до π/2, синус которого равен x. Значения вне −1…1 дают NaN.

## Синтаксис

```actionscript
asin(x:Number):Number
```

## Параметры

- `x` — Число из замкнутого интервала от −1 до 1.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.asin(1));
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#asin%28%29)
