# Date.getMilliseconds

[English](../en/Date.getMilliseconds.md)

Читает целые миллисекунды внутри секунды в местном календаре хоста. Диапазон 0–999.

## Синтаксис

```actionscript
getMilliseconds():Number
```

## Результат и поведение

Для недействительной даты результат равен NaN.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
trace(stamp.getMilliseconds());
```

## См. также

[Date](Date.md) · [Date.getUTCMilliseconds](Date.getUTCMilliseconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_FIELDS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#getMilliseconds%28%29)
