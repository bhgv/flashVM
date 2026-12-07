# Date.setHours

[English](../en/Date.setHours.md)

Меняет час суток в местном календаре хоста.

## Синтаксис

```actionscript
setHours(hour:Number):Number
```

## Параметры

- `hour` — Час суток, обычно 0–23.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setHours(11);
trace(stamp.getHours());
```

## См. также

[Date](Date.md) · [Date.getHours](Date.getHours.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setHours%28%29)
