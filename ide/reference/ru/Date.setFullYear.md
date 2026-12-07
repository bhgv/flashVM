# Date.setFullYear

[English](../en/Date.setFullYear.md)

Меняет полный год в местном календаре хоста.

## Синтаксис

```actionscript
setFullYear(year:Number, [month:Number], [date:Number]):Number
```

## Параметры

- `year` — Четырёхзначный год, например 2024.
- `month` — Номер месяца от 0 для января до 11 для декабря. При пропуске сохраняется прежний компонент.
- `date` — День месяца, начиная с 1. При пропуске сохраняется прежний компонент.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля. Для отрицательных отметок SWF 4–7 сохраняет остаток внутри суток со знаком. SWF 8 использует неотрицательный остаток.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setFullYear(2025);
trace(stamp.getFullYear());
```

## См. также

[Date](Date.md) · [Date.getFullYear](Date.getFullYear.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setFullYear%28%29)
