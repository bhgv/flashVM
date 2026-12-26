# GroupElement.ungroupElements

[Русский](AVM2_GROUP_ELEMENT_UNGROUP_ELEMENTS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Replace one nested group with its direct children in order; the old group becomes empty and detached.

## Syntax

```actionscript
public function ungroupElements(groupIndex:int):void
```

## Parameters

groupIndex — zero-based direct child index. The child must be GroupElement.

## Result and errors

No return value. Invalid index raises RangeError 2006, non-group raises ArgumentError. The old group retains its own style and payload; it no longer owns the transferred children.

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
g.ungroupElements(0);
trace(nested.elementCount);
```

[Implementation](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
