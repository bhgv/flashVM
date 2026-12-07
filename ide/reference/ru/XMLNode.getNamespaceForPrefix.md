# XMLNode.getNamespaceForPrefix

[English](../en/XMLNode.getNamespaceForPrefix.md)

Определяет пространство для действующего префикса по элементу и его предкам. Ближайшее объявление имеет приоритет.

## Синтаксис

```actionscript
getNamespaceForPrefix(prefix:String):String
```

## Параметры

- `prefix` — Имя перед двоеточием. Для пространства по умолчанию задайте пустую строку.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет запросы пространств имён и свойства квалифицированных имён в SWF 8. Они работают с разобранным деревом без ввода-вывода.

## Пример

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.getNamespaceForPrefix("item")); // urn:items
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.namespaceURI](XMLNode.namespaceURI.md) · [XMLNode.getPrefixForNamespace](XMLNode.getPrefixForNamespace.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#getNamespaceForPrefix%28%29)
