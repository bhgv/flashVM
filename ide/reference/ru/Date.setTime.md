# Date.setTime

[English](../en/Date.setTime.md)

Заменяет сохранённый момент числом миллисекунд от эпохи. Изменяет тот же объект Date.

## Синтаксис

```actionscript
setTime(millisecond:Number):Number
```

## Параметры

- `millisecond` — Миллисекунды эпохи. Отрицательные значения соответствуют времени до 1970 года.

## Результат и поведение

Возвращает сохранённое время или NaN для недопустимого значения. В загруженном SWF конечное дробное время округляется вниз.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(0);
trace(stamp.setTime(3000)); // 3000
trace(stamp.getUTCSeconds()); // 3
```

## См. также

[Date](Date.md) · [Date.getTime](Date.getTime.md) · [Date.UTC](Date.UTC.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setTime%28%29)
