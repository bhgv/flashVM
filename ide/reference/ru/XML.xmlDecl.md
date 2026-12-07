# XML.xmlDecl

[English](../en/XML.xmlDecl.md)

Читает декларацию XML, сохранённую при разборе, или задаёт её перед сериализацией.

## Синтаксис

```actionscript
xmlDecl:String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var document = new XML();
document.parseXML("<?xml version='1.0'?><root/>");
trace(document.xmlDecl);
```

## См. также

[XML](XML.md) · [XML.docTypeDecl](XML.docTypeDecl.md) · [XMLNode.toString](XMLNode.toString.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#xmlDecl)
