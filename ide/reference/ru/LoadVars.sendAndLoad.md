# LoadVars.sendAndLoad

[English](../en/LoadVars.sendAndLoad.md)

Отправляет кодированную форму и доставляет ответ отдельному объекту LoadVars или XML.

## Синтаксис

```actionscript
sendAndLoad(url:String, target:Object, [method:String]):Boolean
```

## Параметры

- `url` — Адрес относительно вызывающего ролика. Хост применяет политику ресурсов и источников.
- `target` — Объект-получатель ответа и событий загрузки.
- `method` — GET добавляет поля формы в запрос, POST отправляет тело и используется по умолчанию.

## Результат и поведение

True означает принятие в очередь. Статус HTTP и разобранные данные приходят получателю.

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет LoadVars в SWF 6–8. Декодирование выполняется локально. Для ввода-вывода плееру нужен провайдер данных хоста.

## Пример

Отдавайте SWF с разрешённым обработчиком submit в том же каталоге. Верните URL-кодированные поля для LoadVars или корректный XML для получателя XML.

```actionscript
var form = new LoadVars();
form.item = "coffee";
var reply = new LoadVars();
reply.onLoad = function(ok) { if (ok) { trace(reply.accepted); } };
form.sendAndLoad("submit", reply);
```

## См. также

[LoadVars](LoadVars.md) · [LoadVars.addRequestHeader](LoadVars.addRequestHeader.md) · [LoadVars.load](LoadVars.load.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/LoadVars.html#sendAndLoad%28%29)
