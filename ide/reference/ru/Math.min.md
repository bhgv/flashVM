# Math.min

[English](../en/Math.min.md)

Вернуть меньшее из первых двух чисел. Результат можно использовать для ограничения значения сверху.

## Синтаксис

```actionscript
min(x:Number, y:Number):Number
```

## Параметры

- `x` — Число для вычисления.
- `y` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.min(15, 10)); // 10
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#min%28%29)
