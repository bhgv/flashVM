# Math.atan

[English](../en/Math.atan.md)

Вернуть главное значение угла в радианах по тангенсу. Если известны обе координаты вектора, используйте atan2.

## Синтаксис

```actionscript
atan(tangent:Number):Number
```

## Параметры

- `tangent` — Отношение противолежащего катета к прилежащему.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.atan(1));
```

## См. также

[Math](Math.md) · [Math.atan2](Math.atan2.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#atan%28%29)
