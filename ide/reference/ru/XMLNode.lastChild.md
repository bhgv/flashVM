# XMLNode.lastChild

[English](../en/XMLNode.lastChild.md)

Читает последнего ребёнка или null, если детей нет.

## Синтаксис

```actionscript
lastChild:XMLNode
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
trace(root.lastChild.firstChild.nodeValue); // Coffee
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#lastChild)
