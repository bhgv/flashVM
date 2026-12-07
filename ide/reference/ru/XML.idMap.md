# XML.idMap

[English](../en/XML.idMap.md)

Находит элементы по разобранным атрибутам id. Повторный разбор заменяет запись при совпадении идентификатора.

## Синтаксис

```actionscript
idMap:Object
```

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML.idMap в SWF 8.

## Пример

```actionscript
var document = new XML();
document.parseXML("<root><item id='chosen'/></root>");
trace(document.idMap.chosen.nodeName); // item
```

## См. также

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XMLNode.attributes](XMLNode.attributes.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#idMap)
