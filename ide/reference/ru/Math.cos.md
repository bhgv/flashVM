# Math.cos

[English](../en/Math.cos.md)

Вернуть косинус угла в радианах. Для перевода градусов умножьте угол на Math.PI / 180.

## Синтаксис

```actionscript
cos(x:Number):Number
```

## Параметры

- `x` — Угол в радианах.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.cos(60 * Math.PI / 180));
```

## См. также

[Math](Math.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#cos%28%29)
