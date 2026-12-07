# XML.ignoreWhite

[English](../en/XML.ignoreWhite.md)

Определяет, пропускает ли следующий разбор текстовые узлы только с пробелами. По умолчанию FlashVM сохраняет их.

## Синтаксис

```actionscript
ignoreWhite:Boolean
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML("<root> <a/> </root>");
trace(document.firstChild.childNodes.length); // 1
```

## См. также

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XMLNode.childNodes](XMLNode.childNodes.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#ignoreWhite)
