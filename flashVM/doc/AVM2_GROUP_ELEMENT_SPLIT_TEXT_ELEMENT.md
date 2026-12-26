# GroupElement.splitTextElement

[Русский](AVM2_GROUP_ELEMENT_SPLIT_TEXT_ELEMENT.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.md) · [Tutorial](../examples/actionscript/swf10_group_element/README.md)

Split one text leaf at a UTF-16 code-unit boundary and insert the new leaf immediately after it.

## Syntax

```actionscript
public function splitTextElement(elementIndex:int, splitIndex:int):TextElement
```

## Parameters

elementIndex — direct child index. splitIndex — code-unit boundary in the raw text, 0 through raw length inclusive in this implementation.

## Result and errors

Returns the new TextElement with trailing units; the first leaf keeps its identity and userData. Style, mirror and rotation are retained in both, new userData is null. RangeError 2006 for bad indices, ArgumentError if not TextElement.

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
var rest:TextElement = g.splitTextElement(0, 1);
trace(a.text, rest.text);
```

[Implementation](../src/avm2/content_group_ranges.cpp) · [C90](../src/avm2/content_group.h).
