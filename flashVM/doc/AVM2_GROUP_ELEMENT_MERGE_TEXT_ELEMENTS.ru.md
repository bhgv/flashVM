# GroupElement.mergeTextElements

[English](AVM2_GROUP_ELEMENT_MERGE_TEXT_ELEMENTS.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Урок](../examples/actionscript/swf10_group_element/README.ru.md)

Соединить текст непустого полуинтервала в его первом TextElement.

## Синтаксис

```actionscript
public function mergeTextElements(beginIndex:int, endIndex:int):TextElement
```

## Параметры

beginIndex и endIndex — индексы непосредственных детей; 0 <= beginIndex < endIndex <= elementCount. Каждый ребёнок должен быть TextElement.

## Результат и ошибки

Возвращает исходный первый объект с сохранённым стилем, диспетчером, поворотом и userData. Остальные листья отсоединяются с прежним текстом. RangeError 2006 при неверном диапазоне; ArgumentError для других типов. Сохраняются исходные единицы UTF-16; null даёт ноль единиц.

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
var b:TextElement = new TextElement("!");
var add:Vector.<ContentElement> = new Vector.<ContentElement>();
add.push(b);
g.replaceElements(1, 1, add);
trace(g.mergeTextElements(0, 2).text);
```

[Реализация](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
