# XMLNode.nodeType

[English](../en/XMLNode.nodeType.md)

Читает численный тип узла. Элемент имеет тип 1, текст — 3.

## Синтаксис

```actionscript
nodeType:Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.nodeType); // 1
trace(item.firstChild.nodeType); // 3
```

## См. также

[XMLNode](XMLNode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#nodeType)
