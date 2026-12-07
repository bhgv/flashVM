# XMLNode.localName

[English](../en/XMLNode.localName.md)

Читает часть квалифицированного имени после двоеточия. Для элемента без префикса это всё имя.

## Синтаксис

```actionscript
localName:String
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет запросы пространств имён и свойства квалифицированных имён в SWF 8. Они работают с разобранным деревом без ввода-вывода.

## Пример

```actionscript
var document = new XML("<list xmlns:item='urn:items'><item:entry/></list>");
var item = document.firstChild.firstChild;
trace(item.localName); // entry
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.nodeName](XMLNode.nodeName.md) · [XMLNode.prefix](XMLNode.prefix.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#localName)
