# GroupElement.groupElements

[English](AVM2_GROUP_ELEMENT_GROUP_ELEMENTS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Вставить новую группу вместо полуинтервала, сохраняя идентичность и порядок детей.

## Синтаксис

```actionscript
public function groupElements(beginIndex:int, endIndex:int):GroupElement
```

## Параметры

beginIndex и endIndex — индексы детей, 0 <= beginIndex <= endIndex <= elementCount. Равные индексы вставляют пустую группу.

## Результат и ошибки

Возвращает новую присоединённую группу с исходными форматом, диспетчером и поворотом. Перемещённые дети ссылаются на неё. RangeError 2006 при неверных границах.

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
var nested:GroupElement = g.groupElements(0, 1);
trace(nested.getElementAt(0) === a);
```

[Реализация](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
