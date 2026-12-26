# GroupElement.getElementAt

[Русский](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Read a direct child in insertion order.

## Syntax

```actionscript
public function getElementAt(index:int):ContentElement
```

## Parameters

index — zero-based child index; valid from 0 to elementCount - 1.

## Result and errors

Returns the same managed child, not a clone. A negative or out-of-range index raises RangeError 2006.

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
trace(g.getElementAt(0) === a);
```

[Implementation](../src/avm2/content_group_members.cpp) · [C90](../src/avm2/content_group.h).
