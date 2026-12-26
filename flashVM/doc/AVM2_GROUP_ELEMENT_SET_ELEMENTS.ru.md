# GroupElement.setElements

[English](AVM2_GROUP_ELEMENT_SET_ELEMENTS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Заменить всех непосредственных детей снимком свободного типизированного вектора; null очищает группу.

## Синтаксис

```actionscript
public function setElements(value:Vector.<ContentElement>):void
```

## Параметры

value — Vector.<ContentElement> или null. Пустой вектор также очищает. Объекты, уже принадлежащие любой группе, сначала нужно отсоединить.

## Результат и ошибки

Не возвращает значения. Старые непосредственные дети отсоединяются; вложенные поддеревья сохраняются. Неверный ребёнок, повтор, цикл и вложенный поворот вызывают ArgumentError. Несовместимый вектор — ошибка типа.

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
g.setElements(null);
trace(g.elementCount, a.groupElement === null);
```

[Реализация](../src/avm2/content_group_edit.cpp) · [C90](../src/avm2/content_group.h).
