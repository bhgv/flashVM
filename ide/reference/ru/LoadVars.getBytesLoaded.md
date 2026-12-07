# LoadVars.getBytesLoaded

[English](../en/LoadVars.getBytesLoaded.md)

Возвращает число байтов ответа, полученных этим объектом.

## Синтаксис

```actionscript
getBytesLoaded():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

Положите рядом с роликом message.txt с URL-кодированными полями, например message=Hello+world, и включите загрузку ресурсов.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.getBytesLoaded()); };
form.load("message.txt");
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesTotal](LoadVars.getBytesTotal.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#getBytesLoaded%28%29)
