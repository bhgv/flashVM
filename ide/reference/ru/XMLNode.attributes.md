# XMLNode.attributes

[English](../en/XMLNode.attributes.md)

Читает или редактирует объект атрибутов элемента. Именованные свойства соответствуют именам атрибутов и хранят их значения.

## Синтаксис

```actionscript
attributes:Object
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var xml = new XML("<root/>");
var root = xml.firstChild;
root.attributes.role = "example";
trace(root.attributes.role); // example
```

## См. также

[XMLNode.nodeName](XMLNode.nodeName.md) · [XMLNode.toString](XMLNode.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XMLNode.html#attributes)
