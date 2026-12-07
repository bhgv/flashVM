# XML

[English](../en/XML.md)

Разбирает, редактирует и сериализует дерево документа. Для обхода элементов, текста и соседних узлов используйте свойства XMLNode.

## Синтаксис

```actionscript
XML([text:String])
```

## Параметры

- `text` — Необязательный текст XML. При пропуске создаётся пустой документ.

## Результат и поведение

Парсер FlashVM ограничивает вход 1 МиБ и 128 уровнями. Для внешних DTD или пользовательских сущностей нужны другие средства.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML("<list><item>Tea</item><item>Coffee</item></list>");
trace(document.firstChild.nodeName); // list
```

## См. также

[XML.parseXML](XML.parseXML.md) · [XMLNode](XMLNode.md) · [XML.createElement](XML.createElement.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html)
