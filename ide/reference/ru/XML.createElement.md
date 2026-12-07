# XML.createElement

[English](../en/XML.createElement.md)

Создаёт отделённый узел-элемент. Чтобы добавить его в документ, присоедините к родителю.

## Синтаксис

```actionscript
createElement(name:String):XMLNode
```

## Параметры

- `name` — Квалифицированное имя элемента, например item или ns:item.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML();
var item = document.createElement("item");
document.appendChild(item);
trace(document.toString());
```

## См. также

[XML](XML.md) · [XML.createTextNode](XML.createTextNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#createElement%28%29)
