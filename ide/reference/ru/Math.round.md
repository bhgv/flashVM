# Math.round

[English](../en/Math.round.md)

Вернуть ближайшее целое. При равном расстоянии до двух целых выбирается большее.

## Синтаксис

```actionscript
round(x:Number):Number
```

## Параметры

- `x` — Число для вычисления.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.round(0 - 3 / 2)); // -1
```

## См. также

[Math](Math.md) · [Math.floor](Math.floor.md) · [Math.ceil](Math.ceil.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#round%28%29)
