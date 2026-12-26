# GroupElement.replaceElements

[English](AVM2_GROUP_ELEMENT_REPLACE_ELEMENTS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Заменить полуинтервал свободными элементами содержимого, копируя входной вектор.

## Синтаксис

```actionscript
public function replaceElements(beginIndex:int, endIndex:int, newElements:Vector.<ContentElement>):Vector.<ContentElement>
```

## Параметры

beginIndex и endIndex — индексы детей, 0 <= beginIndex <= endIndex <= elementCount. newElements — типизированный Vector или null. Null удаляет; равные индексы вставляют; оба равны elementCount — добавляют в конец.

## Результат и ошибки

Возвращает независимый Vector переменной длины с удалёнными объектами в прежнем порядке. Удалённые имеют null groupElement; новые ссылаются на эту группу. Неверные границы — RangeError 2006, неверное владение, повтор, null-ребёнок, цикл или вложенный поворот — ArgumentError; несовместимый вектор — ошибка типа.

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
var removed:Vector.<ContentElement> = g.replaceElements(0, 1, null);
trace(removed[0] === a, a.groupElement === null);
```

[Реализация](../src/avm2/content_group_edit.cpp) · [C90](../src/avm2/content_group.h).
