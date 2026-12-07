# XML.status

[English](../en/XML.status.md)

Читает результат разбора XML. Ноль означает успех. Отрицательное значение сообщает о неверном входе или лимите парсера.

## Синтаксис

```actionscript
status:Number
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

```actionscript
var document = new XML();
document.parseXML("<root/>");
trace(document.status); // 0
```

## См. также

[XML](XML.md) · [XML.parseXML](XML.parseXML.md) · [XML.loaded](XML.loaded.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#status)
