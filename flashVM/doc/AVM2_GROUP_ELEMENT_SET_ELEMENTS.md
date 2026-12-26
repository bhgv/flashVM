# GroupElement.setElements

[Русский](AVM2_GROUP_ELEMENT_SET_ELEMENTS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Replace all direct children with a snapshot of a detached typed vector; null clears the group.

## Syntax

```actionscript
public function setElements(value:Vector.<ContentElement>):void
```

## Parameters

value — Vector.<ContentElement> or null. Empty vector also clears. Objects already owned by any group must be detached first.

## Result and errors

No return value. Old direct children become detached; inner subtrees remain intact. Invalid child, duplicate, cycle and nested rotation raise ArgumentError. Incompatible vector is a type error.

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
g.setElements(null);
trace(g.elementCount, a.groupElement === null);
```

[Implementation](../src/avm2/content_group_edit.cpp) · [C90](../src/avm2/content_group.h).
