# XML.createTextNode

[English](../en/XML.createTextNode.md)

Создаёт отделённый текстовый узел из буквального содержимого. Служебные символы XML экранируются при сериализации.

## Синтаксис

```actionscript
createTextNode(value:String):XMLNode
```

## Параметры

- `value` — Текст до экранирования XML.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML();
var item = document.createElement("item");
item.appendChild(document.createTextNode("Tea & milk"));
document.appendChild(item);
trace(document.toString());
```

## См. также

[XML](XML.md) · [XML.createElement](XML.createElement.md) · [XMLNode.nodeValue](XMLNode.nodeValue.md) · [XMLNode.toString](XMLNode.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#createTextNode%28%29)
