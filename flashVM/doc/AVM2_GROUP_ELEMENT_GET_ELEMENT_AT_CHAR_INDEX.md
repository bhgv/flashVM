# GroupElement.getElementAtCharIndex

[Русский](AVM2_GROUP_ELEMENT_GET_ELEMENT_AT_CHAR_INDEX.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Locate the immediate child containing the raw UTF-16 position, including inline graphic markers. A nested group is returned as a unit.

## Syntax

```actionscript
public function getElementAtCharIndex(charIndex:int):ContentElement
```

## Parameters

charIndex — zero-based raw UTF-16 code-unit index; from 0 to rawText.length - 1. Empty children occupy no positions.

## Result and errors

Returns the retained child. RangeError 2006 for an invalid index, including the end position. Does not flatten the returned object.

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
trace(g.getElementAtCharIndex(1) === a);
```

[Implementation](../src/avm2/content_group_tree.cpp) · [C90](../src/avm2/content_group.h).
