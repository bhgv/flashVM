# MovieClip.getTextScalarAtPoint

[Русский](../ru/MovieClip.getTextScalarAtPoint.md)

Map a world point to a proposed text insertion position in a TextField at the given child depth. This uses the field's current layout and scroll position.

## Syntax

```actionscript
parent.getTextScalarAtPoint(depth:Number, x:Number, y:Number):Number
```

## Parameters

- `depth` — Integer depth of a direct TextField child.
- `x, y` — Finite world-pixel coordinates of the pointer or point of interest.

## Result and errors

Returns a zero-based Unicode scalar offset, or −1 when the slot is not a TextField or an insertion point cannot be resolved. This query leaves the actual caret and selection unchanged.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM.

## Example

Click or query near the left edge of `Ready`; the trace shows a scalar insertion position. A font must be available to lay out the field.

```actionscript
var label = _root.createTextField("caption", 12, 8, 8, 140, 24);
label.text = "Ready";
trace(_root.getTextScalarAtPoint(12, 10, 12));
```

[MovieClip](MovieClip.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [String.scalarCount](String.scalarCount.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_HOST_INPUT.md) · [Implementation](../../../flashVM/src/standard/movieclip_text_hits.inc#L120)
