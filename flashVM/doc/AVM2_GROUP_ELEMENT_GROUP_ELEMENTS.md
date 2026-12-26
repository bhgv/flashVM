# GroupElement.groupElements

[Русский](AVM2_GROUP_ELEMENT_GROUP_ELEMENTS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Insert a new group in place of a half-open range, preserving child identities and order.

## Syntax

```actionscript
public function groupElements(beginIndex:int, endIndex:int):GroupElement
```

## Parameters

beginIndex and endIndex — child indices, 0 <= beginIndex <= endIndex <= elementCount. Equal indices insert an empty group.

## Result and errors

Returns the new attached group with default format/mirror/rotation. The moved children now refer to it. RangeError 2006 for invalid bounds.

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
var nested:GroupElement = g.groupElements(0, 1);
trace(nested.getElementAt(0) === a);
```

[Implementation](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
