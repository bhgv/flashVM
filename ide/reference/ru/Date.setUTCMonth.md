# Date.setUTCMonth

[English](../en/Date.setUTCMonth.md)

Меняет месяц года в UTC.

## Синтаксис

```actionscript
setUTCMonth(month:Number, [date:Number]):Number
```

## Параметры

- `month` — Номер месяца от 0 для января до 11 для декабря.
- `date` — День месяца, начиная с 1. При пропуске сохраняется прежний компонент.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля. Для отрицательных отметок SWF 4–7 сохраняет остаток внутри суток со знаком. SWF 8 использует неотрицательный остаток. В загруженном SWF месяц NaN трактуется как январь.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setUTCMonth(3);
trace(stamp.getUTCMonth()); // 3
```

## См. также

[Date](Date.md) · [Date.getUTCMonth](Date.getUTCMonth.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_MONTH.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCMonth%28%29)
