# XMLNode.nodeValue

[English](../en/XMLNode.nodeValue.md)

Читает или меняет буквальный текст текстового узла. Текст элемента находится в его дочерних узлах.

## Синтаксис

```actionscript
nodeValue:String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
item.firstChild.nodeValue = "Oolong";
trace(item.firstChild.nodeValue); // Oolong
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.nodeType](XMLNode.nodeType.md) · [XML.createTextNode](XML.createTextNode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#nodeValue)
