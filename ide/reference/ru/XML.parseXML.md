# XML.parseXML

[English](../en/XML.parseXML.md)

Заменяет дерево после разбора XML. Перед использованием нового дерева проверьте status.

## Синтаксис

```actionscript
parseXML(value:String):Void
```

## Параметры

- `value` — Исходный текст XML. Новый разбор заменяет прежние дочерние узлы.

## Результат и поведение

Status равен нулю при успехе и отрицателен при неверном XML или превышении лимита. При ignoreWhite=true узлы только с пробелами отбрасываются.

## Доступность

- Классический Flash Player 5–8 в диапазоне справочника AVM1.
- FlashVM предоставляет XML и XMLNode с SWF 5. Оба плеера разбирают и редактируют дерево локально. Для внешней загрузки нужен провайдер данных хоста.

## Пример

```actionscript
var document = new XML();
document.ignoreWhite = true;
document.parseXML("<list> <item>Tea</item> </list>");
trace(document.status); // 0
```

## См. также

[XML](XML.md) · [XML.createElement](XML.createElement.md) · [XML.load](XML.load.md) · [Руководство по реализации FlashVM](../../../flashVM/doc/AVM1_XML_DATA.ru.md) · [Классический справочник ActionScript](https://open-flash.github.io/mirrors/as2-language-reference/XML.html#parseXML%28%29)
