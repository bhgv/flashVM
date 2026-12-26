# GroupElement.getElementIndex

[Русский](AVM2_GROUP_ELEMENT_GET_ELEMENT_INDEX.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Find a direct child by object identity, not text equality.

## Syntax

```actionscript
public function getElementIndex(element:ContentElement):int
```

## Parameters

element — a ContentElement reference or null. Nested descendants are not searched.

## Result and errors

Returns its zero-based index or -1 if absent, including null. Incompatible values cause a type error.

SWF 10 and later. Call on the VM owner thread; native operations account for work and memory. Failed edits leave the content graph unchanged. GC manages styles and object edges; script can retain returned objects after detachment. TextLine composition and mirrored event delivery are not yet included.

## Example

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

[Implementation](../src/avm2/content_group_members.cpp) · [C90](../src/avm2/content_group.h).
