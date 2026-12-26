# GroupElement.getElementIndex

[English](AVM2_GROUP_ELEMENT_GET_ELEMENT_INDEX.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Найти непосредственного ребёнка по идентичности объекта, не по равенству текста.

## Синтаксис

```actionscript
public function getElementIndex(element:ContentElement):int
```

## Параметры

element — ссылка на ContentElement или null. Вложенные потомки не ищутся.

## Результат и ошибки

Возвращает индекс от нуля или -1 при отсутствии, в том числе для null. Несовместимое значение вызывает ошибку типа.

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
trace(g.getElementIndex(a));
```

[Реализация](../src/avm2/content_group_members.cpp) · [C90](../src/avm2/content_group.h).
