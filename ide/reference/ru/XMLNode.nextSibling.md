# XMLNode.nextSibling

[English](../en/XMLNode.nextSibling.md)

Читает следующего ребёнка того же родителя. У последнего ребёнка следующего соседа нет.

## Синтаксис

```actionscript
nextSibling:XMLNode
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.nextSibling.firstChild.nodeValue); // Coffee
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.previousSibling](XMLNode.previousSibling.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#nextSibling)
