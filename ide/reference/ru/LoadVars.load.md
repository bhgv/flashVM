# LoadVars.load

[English](../en/LoadVars.load.md)

Ставит получение документа или формы в очередь. Сначала установите обработчик завершения для разбора результата или ошибки.

## Синтаксис

```actionscript
load(url:String):Boolean
```

## Параметры

- `url` — Адрес относительно вызывающего ролика. Хост применяет политику ресурсов и источников.

## Результат и поведение

Возвращает true при принятии в очередь. Итог сообщает onLoad. При переопределении onData обработчик сам разбирает исходный ответ.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

Положите рядом с роликом message.txt с URL-кодированными полями, например message=Hello+world, и включите загрузку ресурсов.

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { if (ok) { trace(form.message); } };
trace(form.load("message.txt"));
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [LoadVars.getBytesTotal](LoadVars.getBytesTotal.md) · [LoadVars.sendAndLoad](LoadVars.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#load%28%29)
