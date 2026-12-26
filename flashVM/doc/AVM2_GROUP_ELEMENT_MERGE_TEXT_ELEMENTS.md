# GroupElement.mergeTextElements

[Русский](AVM2_GROUP_ELEMENT_MERGE_TEXT_ELEMENTS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Concatenate text from a nonempty half-open range into its first TextElement.

## Syntax

```actionscript
public function mergeTextElements(beginIndex:int, endIndex:int):TextElement
```

## Parameters

beginIndex and endIndex — direct child indices; 0 <= beginIndex < endIndex <= elementCount. Every selected child must be TextElement.

## Result and errors

Returns the original first object with its style, mirror, rotation and userData retained. Other selected leaves become detached with their old text. RangeError 2006 for invalid range; ArgumentError for other types. Raw UTF-16 units are retained; null contributes zero units.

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
var b:TextElement = new TextElement("!");
var add:Vector.<ContentElement> = new Vector.<ContentElement>();
add.push(b);
g.replaceElements(1, 1, add);
trace(g.mergeTextElements(0, 2).text);
```

[Implementation](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
