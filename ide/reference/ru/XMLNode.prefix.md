# XMLNode.prefix

[English](../en/XMLNode.prefix.md)

Читает часть имени до двоеточия. Используйте её для поиска действующего объявления xmlns.

## Синтаксис

```actionscript
prefix:String
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет запросы пространств имён и свойства квалифицированных имён в SWF 8. Они работают с разобранным деревом без ввода-вывода.

## Пример

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.prefix); // item
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.localName](XMLNode.localName.md) · [XMLNode.getNamespaceForPrefix](XMLNode.getNamespaceForPrefix.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#prefix)
