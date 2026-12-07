# LoadVars.contentType

[English](../en/LoadVars.contentType.md)

Выбирает медиа-тип тела запроса от этого объекта. По умолчанию для данных формы используется application/x-www-form-urlencoded.

## Синтаксис

```actionscript
contentType:String
```

## Результат и поведение

Смена метки сохраняет способ кодирования формы. Медиа-тип запроса также можно задать заголовком Content-Type.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

```actionscript
var form = new LoadVars();
form.contentType = "application/x-www-form-urlencoded";
trace(form.contentType); // application/x-www-form-urlencoded
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.addRequestHeader](LoadVars.addRequestHeader.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#contentType)
