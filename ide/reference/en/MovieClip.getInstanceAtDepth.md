# MovieClip.getInstanceAtDepth

[Русский](../ru/MovieClip.getInstanceAtDepth.md)

Look up a display instance by public depth within its immediate parent.

## Syntax

```actionscript
parent.getInstanceAtDepth(depth:Number):Object
```

## Parameters

- `depth` — Integer child depth in this parent, from −16384 through 1048575 in FlashVM. Use nonnegative depths for dynamically managed artwork.

## Result and errors

Returns a script-visible clip or field, or undefined for a missing slot or anonymous static artwork. Fractional or out-of-range depths are invalid.

## Availability

Classic Flash Player 7+ · FlashVM AVM1 through SWF 8 · Standalone and DisVM-paired FlashVM.

## Example

Run on a scratch timeline. Read the result in Output. The trace shows `panel`.

```actionscript
var clip = _root.createEmptyMovieClip("panel", 10);
var found = _root.getInstanceAtDepth(10);
trace(found._name);
```

[MovieClip](MovieClip.md) · [MovieClip.getDepth](MovieClip.getDepth.md) · [MovieClip.getNextHighestDepth](MovieClip.getNextHighestDepth.md) · [MovieClip.createTextField](MovieClip.createTextField.md) · [MovieClip.getChildDepthAtPoint](MovieClip.getChildDepthAtPoint.md) · [Provider guide](../../../flashVM/doc/MOVIECLIP_DEPTHS.md) · [Implementation](../../../flashVM/src/standard/movieclip_sibling_depth.inc#L246) · [Official reference](https://open-flash.github.io/mirrors/as2-language-reference/MovieClip.html#getInstanceAtDepth%28%29)
