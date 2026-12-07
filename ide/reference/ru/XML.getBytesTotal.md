# XML.getBytesTotal

[English](../en/XML.getBytesTotal.md)

Возвращает ожидаемый размер ответа в байтах, когда он известен. Ноль может означать, что длина ещё неизвестна.

## Синтаксис

```actionscript
getBytesTotal():Number
```

## Доступность

- Классический Flash Player 6–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

Положите catalog.xml рядом с роликом, например документ с корневым элементом catalog, и включите загрузку ресурсов.

```actionscript
var document = new XML();
document.onLoad = function(ok) { trace(document.getBytesTotal()); };
document.load("catalog.xml");
```

## См. также

[XML](XML.md) · [XML.load](XML.load.md) · [XML.getBytesLoaded](XML.getBytesLoaded.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#getBytesTotal%28%29)
