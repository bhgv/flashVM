# XMLNode.removeNode

[English](../en/XMLNode.removeNode.md)

Отсоединяет узел от родителя. При наличии сохранённой ссылки скрипт может продолжить работу с узлом.

## Синтаксис

```actionscript
removeNode():Void
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
var item = root.firstChild;
item.removeNode();
trace(root.childNodes.length); // 1
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.parentNode](XMLNode.parentNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#removeNode%28%29)
