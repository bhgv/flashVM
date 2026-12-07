# Math.max

[English](../en/Math.max.md)

Вернуть большее из первых двух чисел. Чтобы сравнить три числа в загруженном AVM1, вызовите функцию дважды.

## Синтаксис

```actionscript
max(x:Number, y:Number):Number
```

## Параметры

- `x` — Число для вычисления.
- `y` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.max(Math.max(2, 8), 3)); // 8
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#max%28%29)
