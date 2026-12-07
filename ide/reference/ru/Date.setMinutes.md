# Date.setMinutes

[English](../en/Date.setMinutes.md)

Меняет минуту часа в местном календаре хоста.

## Синтаксис

```actionscript
setMinutes(minute:Number):Number
```

## Параметры

- `minute` — Минута часа, обычно 0–59.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setMinutes(30);
trace(stamp.getMinutes());
```

## См. также

[Date](Date.md) · [Date.getMinutes](Date.getMinutes.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setMinutes%28%29)
