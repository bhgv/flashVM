# Date.setMilliseconds

[English](../en/Date.setMilliseconds.md)

Меняет миллисекунду внутри секунды в местном календаре хоста.

## Синтаксис

```actionscript
setMilliseconds(millisecond:Number):Number
```

## Параметры

- `millisecond` — Миллисекунда внутри секунды, обычно 0–999.

## Результат и поведение

Изменяет этот Date и возвращает новые миллисекунды эпохи или NaN. Переполнение календарного компонента может изменить соседние поля.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- Работает в штатной библиотеке FlashVM в самостоятельном плеере и в связке с DisVM.

## Пример

```actionscript
var stamp = new Date(Date.UTC(2024, 0, 2, 3, 4, 5, 6));
stamp.setMilliseconds(500);
trace(stamp.getMilliseconds());
```

## См. также

[Date](Date.md) · [Date.getMilliseconds](Date.getMilliseconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_FIELDS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setMilliseconds%28%29)
