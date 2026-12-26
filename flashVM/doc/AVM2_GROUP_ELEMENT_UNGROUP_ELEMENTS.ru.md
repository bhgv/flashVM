# GroupElement.ungroupElements

[English](AVM2_GROUP_ELEMENT_UNGROUP_ELEMENTS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Заменить вложенную группу её непосредственными детьми по порядку; старая группа становится пустой и отсоединённой.

## Синтаксис

```actionscript
public function ungroupElements(groupIndex:int):void
```

## Параметры

groupIndex — индекс непосредственного ребёнка от нуля. Ребёнок должен быть GroupElement.

## Результат и ошибки

Не возвращает значения. Неверный индекс вызывает RangeError 2006, другой тип — ArgumentError. Старая группа сохраняет стиль и данные, но не владеет переданными детьми.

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
g.ungroupElements(0);
trace(nested.elementCount);
```

[Реализация](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
