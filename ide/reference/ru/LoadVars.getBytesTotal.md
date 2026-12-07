# LoadVars.getBytesTotal

[English](../en/LoadVars.getBytesTotal.md)

Возвращает ожидаемый размер ответа в байтах, когда он известен. Ноль может означать, что длина ещё неизвестна.

## Синтаксис

```actionscript
getBytesTotal():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

Положите рядом с роликом message.txt с URL-кодированными полями, например message=Hello+world, и включите загрузку ресурсов.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.getBytesTotal()); };
form.load("message.txt");
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#getBytesTotal%28%29)
