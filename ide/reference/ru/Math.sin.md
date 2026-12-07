# Math.sin

[English](../en/Math.sin.md)

Вернуть синус угла в радианах. Умножение на радиус даёт вертикальную составляющую.

## Синтаксис

```actionscript
sin(x:Number):Number
```

## Параметры

- `x` — Угол в радианах.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.sin(Math.PI / 2)); // 1
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#sin%28%29)
