# XMLNode.insertBefore

[English](../en/XMLNode.insertBefore.md)

Вставляет узел непосредственно перед известным ребёнком этого родителя. Порядок других детей сохраняется.

## Синтаксис

```actionscript
insertBefore(newChild:XMLNode, insertPoint:XMLNode):Void
```

## Параметры

- `newChild` — Узел, перемещаемый или добавляемый под этот узел.
- `insertPoint` — Ребёнок этого же родителя, перед которым выполняется вставка.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var marker = document.createElement("header");
root.insertBefore(marker, root.firstChild);
trace(root.firstChild.nodeName); // header
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [XMLNode.firstChild](XMLNode.firstChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#insertBefore%28%29)
