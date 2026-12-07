# XML.sendAndLoad

[English](../en/XML.sendAndLoad.md)

Сериализует XML-документ в запрос и доставляет ответ указанному объекту XML.

## Синтаксис

```actionscript
sendAndLoad(url:String, resultXML:XML, [method:String]):Boolean
```

## Параметры

- `url` — Адрес относительно вызывающего ролика. Хост применяет политику ресурсов и источников.
- `resultXML` — Объект-получатель ответа и событий загрузки.
- `method` — Переключатель метода классического Flash. Профиль XML во FlashVM отправляет сериализованный XML через POST.

## Результат и поведение

True означает принятие в очередь. Статус HTTP и разобранные данные приходят получателю.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

Отдавайте SWF с разрешённым обработчиком submit в том же каталоге. Верните URL-кодированные поля для LoadVars или корректный XML для получателя XML.

```actionscript
var document = new XML("<message>Ready</message>");
var reply = new XML();
reply.onLoad = function(ok) { if (ok) { trace(reply.firstChild.nodeName); } };
document.sendAndLoad("submit", reply);
```

## См. также

[XML](XML.md) · [XML.addRequestHeader](XML.addRequestHeader.md) · [XML.load](XML.load.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#sendAndLoad%28%29)
