# Math.abs

[English](../en/Math.abs.md)

Вернуть модуль x. Результат неотрицателен, поэтому положительные и отрицательные расстояния можно сравнивать одинаково.

## Синтаксис

```actionscript
abs(x:Number):Number
```

## Параметры

- `x` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.abs(0 - 5)); // 5
```

## См. также

[Math](Math.md) · [Math.sqrt](Math.sqrt.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#abs%28%29)
