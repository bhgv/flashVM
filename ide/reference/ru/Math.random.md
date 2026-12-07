# Math.random

[English](../en/Math.random.md)

Вернуть псевдослучайное число из интервала [0, 1). Масштабируйте и округлите его для выбора индекса от нуля.

## Синтаксис

```actionscript
random():Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Во FlashVM 0.194 уточнён порядок преобразования операндов в загруженном SWF. Операция доступна в обоих режимах плеера.

## Пример

```actionscript
trace(Math.floor(Math.random() * 6));
```

## См. также

[Math](Math.md) · [Math.floor](Math.floor.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/MATH_LEGACY_ARGUMENTS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Math.html#random%28%29)
