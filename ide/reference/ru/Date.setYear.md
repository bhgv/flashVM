# Date.setYear

[English](../en/Date.setYear.md)

Меняет год по старому правилу коротких годов в местном календаре хоста.

## Синтаксис

```actionscript
setYear(year:Number):Number
```

## Параметры

- `year` — Значения 0–99 обозначают 1900–1999. Для абсолютного года используйте setFullYear.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля. Для отрицательных отметок SWF 4–7 сохраняет остаток внутри суток со знаком. SWF 8 использует неотрицательный остаток.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setYear(2025);
trace(stamp.getFullYear());
```

## См. также

[Date](Date.md) · [Date.getFullYear](Date.getFullYear.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setYear%28%29)
