# XMLNode.appendChild

[English](../en/XMLNode.appendChild.md)

Добавляет узел последним ребёнком родителя. Уже присоединённый узел перемещается с прежней позиции.

## Синтаксис

```actionscript
appendChild(newChild:XMLNode):Void
```

## Параметры

- `newChild` — Узел, перемещаемый или добавляемый под этот узел.

## Результат и поведение

Списки детей, соседние и родительские связи меняются вместе. Вставка предка создала бы цикл и отклоняется.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var extra = document.createElement("more");
root.appendChild(extra);
trace(root.lastChild.nodeName); // more
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.insertBefore](XMLNode.insertBefore.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#appendChild%28%29)
