# XML.contentType

[English](../en/XML.contentType.md)

Задаёт медиа-тип исходящего запроса XML. Заголовок описывает сериализованное тело XML.

## Синтаксис

```actionscript
contentType:String
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var document = new XML();
document.contentType = "text/xml";
trace(document.contentType); // text/xml
```

## См. также

[XML](XML.md) · [XML.sendAndLoad](XML.sendAndLoad.md) · [XML.addRequestHeader](XML.addRequestHeader.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#contentType)
