# XMLNode.getPrefixForNamespace

[English](../en/XMLNode.getPrefixForNamespace.md)

Находит действующий префикс указанного URI пространства. Объявление по умолчанию представлено пустым префиксом.

## Синтаксис

```actionscript
getPrefixForNamespace(nsURI:String):String
```

## Параметры

- `nsURI` — URI пространства для сравнения с действующими объявлениями.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет запросы пространств имён и свойства квалифицированных имён в SWF 8. Они работают с разобранным деревом без ввода-вывода.

## Пример

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.getPrefixForNamespace("urn:items")); // item
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.prefix](XMLNode.prefix.md) · [XMLNode.getNamespaceForPrefix](XMLNode.getNamespaceForPrefix.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#getPrefixForNamespace%28%29)
