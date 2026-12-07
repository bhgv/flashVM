# Date.getUTCMilliseconds

[English](../en/Date.getUTCMilliseconds.md)

Читает целые миллисекунды внутри секунды в UTC. Диапазон 0–999.

## Синтаксис

```actionscript
getUTCMilliseconds():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getUTCMilliseconds()); // 6
```

## См. также

[Date](Date.md) · [Date.getMilliseconds](Date.getMilliseconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_FIELDS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getUTCMilliseconds%28%29)
