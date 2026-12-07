# Date.setSeconds

[English](../en/Date.setSeconds.md)

Меняет секунду минуты в местном календаре хоста.

## Синтаксис

```actionscript
setSeconds(second:Number):Number
```

## Параметры

- `second` — Секунда минуты, обычно 0–59.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setSeconds(45);
trace(stamp.getSeconds());
```

## См. также

[Date](Date.md) · [Date.getSeconds](Date.getSeconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_CALENDAR.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setSeconds%28%29)
