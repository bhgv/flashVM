# XML.loaded

[English](../en/XML.loaded.md)

Читает состояние последнего запроса данных, доставленного объекту XML. Завершение обрабатывайте через onLoad.

## Синтаксис

```actionscript
loaded:Boolean
```

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет парсер и дерево XML в SWF 5–8. Плеер в связке с DisVM использует тот же парсер.

## Пример

Запустите с провайдером данных и корректным catalog.xml.

```actionscript
var document = new XML();
document.onLoad = function(ok) { trace(document.loaded); };
document.load("catalog.xml");
```

## См. также

[XML](XML.md) · [XML.load](XML.load.md) · [XML.status](XML.status.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#loaded)
