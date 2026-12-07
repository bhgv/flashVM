# Math.tan

[English](../en/Math.tan.md)

Вернуть тангенс угла в радианах. Вблизи нечётного кратного π/2 малая погрешность может дать большое конечное значение.

## Синтаксис

```actionscript
tan(x:Number):Number
```

## Параметры

- `x` — Угол в радианах.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.tan(Math.PI / 4));
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#tan%28%29)
