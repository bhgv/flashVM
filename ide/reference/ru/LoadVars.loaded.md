# LoadVars.loaded

[English](../en/LoadVars.loaded.md)

Читает состояние загрузки ответа формы. Установите обработчик завершения, чтобы отреагировать на результат.

## Синтаксис

```actionscript
loaded:Boolean
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- Доступно во FlashVM SWF 6–8 при подключённом провайдере внешних запросов.

## Пример

```actionscript
var form = new LoadVars();
form.onLoad = function(ok) { trace(form.loaded); };
form.load("message.txt");
```

## См. также

[LoadVars.load](LoadVars.load.md) · [LoadVars.getBytesLoaded](LoadVars.getBytesLoaded.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#loaded)
