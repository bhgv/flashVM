# GroupElement.getElementAt

[English](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Получить непосредственного ребёнка в порядке вставки.

## Синтаксис

```actionscript
public function getElementAt(index:int):ContentElement
```

## Параметры

index — индекс ребёнка от нуля до elementCount - 1.

## Результат и ошибки

Возвращает тот же управляемый объект, не копию. Отрицательный или выходящий за границы индекс вызывает RangeError 2006.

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
trace(g.getElementAt(0) === a);
```

[Реализация](../src/avm2/content_group_members.cpp) · [C90](../src/avm2/content_group.h).
