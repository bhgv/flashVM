# XMLNode.hasChildNodes

[English](../en/XMLNode.hasChildNodes.md)

Возвращает true, если у узла есть хотя бы один ребёнок. Текстовые узлы тоже учитываются.

## Синтаксис

```actionscript
hasChildNodes():Boolean
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
trace(item.hasChildNodes()); // true
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#hasChildNodes%28%29)
