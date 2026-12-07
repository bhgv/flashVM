# XMLNode.toString

[English](../en/XMLNode.toString.md)

Сериализует этот узел и потомков. Элементы записываются с открывающим и закрывающим тегами или пустым тегом. Символы текста и атрибутов экранируются.

## Синтаксис

```actionscript
toString():String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.toString()); // <item>Tea</item>
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.nodeValue](XMLNode.nodeValue.md) · [XML.parseXML](XML.parseXML.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#toString%28%29)
