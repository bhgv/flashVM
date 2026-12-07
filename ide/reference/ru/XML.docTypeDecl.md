# XML.docTypeDecl

[English](../en/XML.docTypeDecl.md)

Читает или задаёт декларацию типа документа. FlashVM сохраняет разметку и отдельно применяет собственные ограничения разбора.

## Синтаксис

```actionscript
docTypeDecl:String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var document = new XML();
document.parseXML("<!DOCTYPE root><root/>");
trace(document.docTypeDecl);
```

## См. также

[XML](XML.md) · [XML.xmlDecl](XML.xmlDecl.md) · [XML.parseXML](XML.parseXML.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#docTypeDecl)
