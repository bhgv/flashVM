# GroupElement.splitTextElement

[English](AVM2_GROUP_ELEMENT_SPLIT_TEXT_ELEMENT.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Разделить текстовый лист на границе единиц UTF-16 и вставить новый лист сразу после него.

## Синтаксис

```actionscript
public function splitTextElement(elementIndex:int, splitIndex:int):TextElement
```

## Параметры

elementIndex — индекс непосредственного ребёнка. splitIndex — граница единиц исходного текста от 0 до длины включительно в этой реализации.

## Результат и ошибки

Возвращает новый TextElement с оставшимися единицами; первый лист сохраняет идентичность и userData. Стиль, диспетчер и поворот удерживаются обоими, новый userData равен null. RangeError 2006 при неверном индексе, ArgumentError для другого типа.

SWF 10 и выше. Вызов в потоке владельца VM; сложные нативные операции учитывают бюджет работы и памяти. При неуспехе структура содержимого не меняется. Стиль и ссылки управляются сборщиком; скрипт может удерживать возвращённые объекты после отсоединения. Раскладка TextLine и зеркальные события ещё не включены.

## Пример

```actionscript
import flash.text.engine.ContentElement;
import flash.text.engine.TextElement;
import flash.text.engine.GroupElement;
var a:TextElement = new TextElement("ab");
var v:Vector.<ContentElement> = new Vector.<ContentElement>();
v.push(a);
var g:GroupElement = new GroupElement(v);
var rest:TextElement = g.splitTextElement(0, 1);
trace(a.text, rest.text);
```

[Реализация](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
