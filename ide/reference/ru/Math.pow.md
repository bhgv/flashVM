# Math.pow

[English](../en/Math.pow.md)

Вернуть x в степени y. Отрицательное основание с нецелым показателем может дать NaN в вещественной арифметике.

## Синтаксис

```actionscript
pow(x:Number, y:Number):Number
```

## Параметры

- `x` — Основание.
- `y` — Показатель степени.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.pow(2, 8)); // 256
```

## См. также

[Math](Math.md) · [Math.sqrt](Math.sqrt.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#pow%28%29)
