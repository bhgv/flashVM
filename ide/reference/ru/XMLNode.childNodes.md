# XMLNode.childNodes

[English](../en/XMLNode.childNodes.md)

Читает живой массив детей в порядке документа. Меняйте дерево специальными методами, чтобы все связи обновлялись согласованно.

## Синтаксис

```actionscript
childNodes:Array
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
var root = document.firstChild;
trace(root.childNodes.length); // 2
```

## См. также

[XMLNode](XMLNode.md) · [XMLNode.appendChild](XMLNode.appendChild.md) · [XMLNode.removeNode](XMLNode.removeNode.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#childNodes)
