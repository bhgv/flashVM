# XML.load

[English](../en/XML.load.md)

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

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

Положите catalog.xml рядом с роликом, например документ с корневым элементом catalog, и включите загрузку ресурсов.

```actionscript
var document = new XML();
document.onLoad = function(ok) { if (ok) { trace(document.firstChild.nodeName); } };
trace(document.load("catalog.xml"));
```

## См. также

[XML](XML.md) · [XML.getBytesLoaded](XML.getBytesLoaded.md) · [XML.getBytesTotal](XML.getBytesTotal.md) · [XML.sendAndLoad](XML.sendAndLoad.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#load%28%29)
