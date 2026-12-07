# XMLNode.cloneNode

[English](../en/XMLNode.cloneNode.md)

Создаёт отделённую копию. При глубоком копировании дочерние узлы получают отдельные идентичности.

## Синтаксис

```actionscript
cloneNode(deep:Boolean):XMLNode
```

## Параметры

- `deep` — True копирует потомков. False копирует выбранный узел и его собственные атрибуты.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
var copy = item.cloneNode(true);
trace(copy.firstChild.nodeValue); // Tea
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#cloneNode%28%29)
