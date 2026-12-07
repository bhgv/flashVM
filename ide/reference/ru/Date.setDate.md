# Date.setDate

[English](../en/Date.setDate.md)

Меняет день месяца в местном календаре хоста.

## Синтаксис

```actionscript
setDate(date:Number):Number
```

## Параметры

- `date` — День месяца, начиная с 1.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля. Для отрицательных отметок SWF 4–7 сохраняет остаток внутри суток со знаком. SWF 8 использует неотрицательный остаток.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setDate(14);
trace(stamp.getDate());
```

## См. также

[Date](Date.md) · [Date.getDate](Date.getDate.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setDate%28%29)
