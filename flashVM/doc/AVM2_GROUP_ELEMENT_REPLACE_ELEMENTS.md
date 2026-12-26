# GroupElement.replaceElements

[Русский](AVM2_GROUP_ELEMENT_REPLACE_ELEMENTS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Replace a half-open range with detached content elements, copying the input vector.

## Syntax

```actionscript
public function replaceElements(beginIndex:int, endIndex:int, newElements:Vector.<ContentElement>):Vector.<ContentElement>
```

## Parameters

beginIndex and endIndex — child indices, 0 <= beginIndex <= endIndex <= elementCount. newElements — typed Vector or null. Null deletes; equal indices insert; both equal elementCount append.

## Result and errors

Returns a variable-length independent Vector of removed objects in old order. Removed objects have null groupElement; new ones point to this group. Reject invalid bounds with RangeError 2006 and invalid membership, duplicate, null child, cycle or nested rotation with ArgumentError; incompatible vector is a type error.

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
var removed:Vector.<ContentElement> = g.replaceElements(0, 1, null);
trace(removed[0] === a, a.groupElement === null);
```

[Implementation](../src/avm2/content_group_edit.cpp) · [C90](../src/avm2/content_group.h).
