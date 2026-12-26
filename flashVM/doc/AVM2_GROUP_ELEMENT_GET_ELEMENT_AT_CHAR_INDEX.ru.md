# GroupElement.getElementAtCharIndex

[English](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT_CHAR_INDEX.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Найти непосредственного ребёнка по исходной позиции UTF-16, включая маркеры графики. Вложенная группа возвращается целиком.

## Синтаксис

```actionscript
public function getElementAtCharIndex(charIndex:int):ContentElement
```

## Параметры

charIndex — индекс единицы исходного UTF-16 от нуля до rawText.length - 1. Пустые дети не занимают позиций.

## Результат и ошибки

Возвращает удерживаемого ребёнка. RangeError 2006 для неверного индекса, в том числе позиции конца. Возвращаемый объект не разворачивается.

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
trace(g.getElementAtCharIndex(1) === a);
```

[Реализация](../src/avm2/content_group_tree.cpp) · [C90](../src/avm2/content_group.h).
