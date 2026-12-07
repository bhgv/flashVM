# XMLNode

[English](../en/XMLNode.md)

Представляет элемент или текстовый узел и его положение в дереве XML. Отделённые узлы можно собрать перед вставкой.

## Синтаксис

```actionscript
XMLNode(type:Number, value:String)
```

## Параметры

- `type` — 1 для элемента или 3 для текста.
- `value` — Квалифицированное имя элемента или буквальное содержимое текстового узла.

## Доступность

- Классический Flash Player 8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var element = new XMLNode(1, "item");
var label = new XMLNode(3, "Tea");
element.appendChild(label);
trace(element.toString());
```

## См. также

[XMLNode.nodeType](XMLNode.nodeType.md) · [XML.createElement](XML.createElement.md) · [XML.createTextNode](XML.createTextNode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html)
