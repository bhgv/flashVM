# Math.atan2

[English](../en/Math.atan2.md)

Вернуть направление вектора в радианах с учётом квадранта по обеим координатам. Сначала передайте y, затем x.

## Синтаксис

```actionscript
atan2(y:Number, x:Number):Number
```

## Параметры

- `y` — Вертикальная составляющая.
- `x` — Горизонтальная составляющая.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.round(Math.atan2(1, 0 - 1) * 180 / Math.PI)); // 135
```

## См. также

[Math](Math.md) · [Math.atan](Math.atan.md) · [Math.PI](Math.PI.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#atan2%28%29)
