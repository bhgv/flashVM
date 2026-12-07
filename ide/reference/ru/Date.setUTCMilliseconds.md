# Date.setUTCMilliseconds

[English](../en/Date.setUTCMilliseconds.md)

Меняет миллисекунду внутри секунды в UTC.

## Синтаксис

```actionscript
setUTCMilliseconds(millisecond:Number):Number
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
stamp.setUTCMilliseconds(500);
trace(stamp.getUTCMilliseconds()); // 500
```

## См. также

[Date](Date.md) · [Date.getUTCMilliseconds](Date.getUTCMilliseconds.md) · [Date.UTC](Date.UTC.md) · [Date.getTime](Date.getTime.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/DATE_LEGACY_FIELDS.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/Date.html#setUTCMilliseconds%28%29)
