# MovieClip.getChildDepthAtPoint

[Русский](../ru/MovieClip.getChildDepthAtPoint.md)

Pick the frontmost direct, visible MovieClip by rectangular geometry in world space. This is used by windowed FlashVM tools to find the selectable child.

## Syntax

```actionscript
parent.getChildDepthAtPoint(x:Number, y:Number):Number
```

## Parameters

- `x, y` — Finite world-pixel coordinates. Convert a local point with `localToGlobal` when needed.

## Result and errors

Returns the public depth or undefined when no eligible child contains the point. Right and bottom edges are exclusive. Anonymous static art and TextField depth nodes are skipped. Use `getInstanceAtDepth` to fetch the chosen clip.

## Availability

FlashVM AVM1 extension · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Place the rectangle at depth 10 and pick a point inside it. Output shows `10`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
clip.beginFill(3434393);
clip.moveTo(0, 0);
clip.lineTo(40, 0);
clip.lineTo(40, 20);
clip.lineTo(0, 20);
clip.endFill();
trace(_root.getChildDepthAtPoint(12, 8));
```

[MovieClip](MovieClip.md) · [MovieClip.getInstanceAtDepth](MovieClip.getInstanceAtDepth.md) · [MovieClip.hitTest](MovieClip.hitTest.md) · [MovieClip.getTextScalarAtPoint](MovieClip.getTextScalarAtPoint.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_HOST_INPUT.md) · [Implementation](../../../flashVM/src/standard/movieclip_text_hits.inc#L53)
